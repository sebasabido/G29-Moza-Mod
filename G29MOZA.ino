#include <EEPROM.h>
#include <Joystick.h>
#include <SPI.h>

// --- G29 WHEEL PIN CONFIGURATION ---
constexpr uint8_t PIN_CS = 4;   // Chip Select / LED Latch (G29 Pin 5 - Grey wire)
constexpr uint8_t PIN_PL = 10;  // Buttons Parallel Load (G29 Pin 6 - Green wire)

/* G29 7-PIN HARNESS -> ARDUINO CONNECTIONS:
   Pin 1 (Black)  -> GND
   Pin 2 (Yellow) -> MISO (Pro Micro: 14 | Full-size Leonardo: ICSP Pin 1)
   Pin 3 (White)  -> MOSI (Pro Micro: 16 | Full-size Leonardo: ICSP Pin 4)
   Pin 4 (Orange) -> SCK  (Pro Micro: 15 | Full-size Leonardo: ICSP Pin 3)
   Pin 5 (Grey)   -> CS   (Pin 4)
   Pin 6 (Green)  -> PL   (Pin 10)
   Pin 7 (Red)    -> VCC  (+5V)
*/

// --- SIMHUB DEVICE DESCRIPTOR (SIMHUB_1.4) ---
#define PROTOCOL_VERSION "SIMHUB_1.4"
#define DEVICE_NAME "G29 Moza Mod"
#define DEVICE_BRAND "Logitech DIY"
#define DEVICE_PICTURE_URL "https://simhubdash.com/devices/nopicture.png"
constexpr uint8_t DEVICE_AUTODETECT_ALLOWED = 1;
constexpr uint8_t SCREEN_AND_LEDS_RELATION = 0;
constexpr uint8_t DEVICE_TYPE_LEDS = 1;  // DEVICETYPE_LEDS
constexpr uint8_t LED_COUNT = 10;        // 10 logical LEDs in SimHub (5 physical symmetric pairs)

// --- TIMING PARAMETERS ---
constexpr unsigned long SERIAL_BAUD = 115200;
constexpr unsigned long POLL_INTERVAL_US = 4000;       // ~250 Hz button poll and LED refresh
constexpr unsigned long SERIAL_BYTE_TIMEOUT_MS = 20;   // Prevents blocking buttons on incomplete frames
constexpr unsigned long STARTUP_STEP_MS = 140;         // Startup LED sweep speed

const SPISettings WHEEL_SPI_SETTINGS(500000, MSBFIRST, SPI_MODE0);

// AutoSend disabled (false) to send all 24 buttons in a single USB HID report
Joystick_ Joystick(
  JOYSTICK_DEFAULT_REPORT_ID,
  JOYSTICK_TYPE_GAMEPAD,
  32, 0,                  // 32 buttons
  false, false, false,    // No analog axes
  false, false, false,
  false, false,
  false, false, false
);

// --- WHEEL STATE ---
uint8_t prevButtons[3] = {0, 0, 0};
bool firstButtonRead = true;
uint8_t currentLedMask = 0x00;

unsigned long lastPollUs = 0;

bool startupSweepActive = true;
uint8_t startupStep = 0;
unsigned long lastStartupStepMs = 0;

// --- SIMHUB_1.4 PROTOCOL PARSER ---
uint8_t headerFfCount = 0;

// --- PERSISTENT UNIQUE ID IN EEPROM (matches SimHub uniqueidprovider.h) ---
constexpr uint8_t UID_SIG1 = 0x55;
constexpr uint8_t UID_SIG2 = 0x58;
constexpr uint8_t UID_LEN = 20;

int getUidStorageStart() {
  return EEPROM.length() - UID_LEN - 3;
}

void printUniqueId() {
  int base = getUidStorageStart();
  if (EEPROM.read(base) != UID_SIG1 || EEPROM.read(base + 1) != UID_SIG2) {
    EEPROM.write(base, UID_SIG1);
    EEPROM.write(base + 1, UID_SIG2);
    randomSeed(analogRead(A1) ^ micros());
    for (uint8_t i = 0; i < UID_LEN; i++) {
      EEPROM.write(base + 2 + i, static_cast<uint8_t>(random('A', 'Z' + 1)));
    }
  }

  char uid[UID_LEN + 1];
  for (uint8_t i = 0; i < UID_LEN; i++) {
    uid[i] = static_cast<char>(EEPROM.read(base + 2 + i));
  }
  uid[UID_LEN] = '\0';
  Serial.println(uid);
}

void resetUniqueId() {
  EEPROM.write(getUidStorageStart(), UID_SIG1 + 1);
}

bool readByteTimeout(uint8_t &out) {
  unsigned long startMs = millis();
  while (Serial.available() == 0) {
    if (millis() - startMs >= SERIAL_BYTE_TIMEOUT_MS) {
      return false;
    }
  }
  out = static_cast<uint8_t>(Serial.read());
  return true;
}

void handleSledsCommand() {
  uint8_t newMask = 0;
  for (uint8_t i = 0; i < LED_COUNT; i++) {
    uint8_t r = 0, g = 0, b = 0;
    if (!readByteTimeout(r) || !readByteTimeout(g) || !readByteTimeout(b)) {
      return;
    }
    if ((r | g | b) > 0) {
      // Map SimHub LEDs (0..9) symmetrically onto G29 physical pairs (bits 0..4)
      uint8_t pairIdx = (i < 5) ? i : static_cast<uint8_t>(9 - i);
      newMask |= static_cast<uint8_t>(1U << pairIdx);
    }
  }

  // SimHub trailing frame validation: 0xFF, 0xFE, 0xFD
  for (uint8_t i = 0; i < 3; i++) {
    uint8_t tail = 0;
    if (!readByteTimeout(tail) || tail != static_cast<uint8_t>(0xFF - i)) {
      return;
    }
  }

  currentLedMask = newMask;
  startupSweepActive = false;
}

void dispatchSimHubCommand(const char *cmd) {
  if (strcmp_P(cmd, PSTR("proto")) == 0) {
    Serial.println(F(PROTOCOL_VERSION));
  } else if (strcmp_P(cmd, PSTR("dname")) == 0) {
    Serial.println(F(DEVICE_NAME));
  } else if (strcmp_P(cmd, PSTR("bname")) == 0) {
    Serial.println(F(DEVICE_BRAND));
  } else if (strcmp_P(cmd, PSTR("dpict")) == 0) {
    Serial.println(F(DEVICE_PICTURE_URL));
  } else if (strcmp_P(cmd, PSTR("ddete")) == 0) {
    Serial.println(DEVICE_AUTODETECT_ALLOWED);
  } else if (strcmp_P(cmd, PSTR("sdete")) == 0) {
    Serial.println(SCREEN_AND_LEDS_RELATION);
  } else if (strcmp_P(cmd, PSTR("dtype")) == 0) {
    Serial.println(DEVICE_TYPE_LEDS);
  } else if (strcmp_P(cmd, PSTR("ulock")) == 0) {
    Serial.println(F("0,15000"));
  } else if (strcmp_P(cmd, PSTR("snumb")) == 0) {
    printUniqueId();
  } else if (strcmp_P(cmd, PSTR("rnumb")) == 0) {
    resetUniqueId();
    printUniqueId();
  } else if (strcmp_P(cmd, PSTR("ledsc")) == 0) {
    Serial.println(LED_COUNT);
  } else if (strcmp_P(cmd, PSTR("ledsl")) == 0 || strcmp_P(cmd, PSTR("butdc")) == 0) {
    Serial.println();
  } else if (strcmp_P(cmd, PSTR("sleds")) == 0) {
    handleSledsCommand();
  } else if (strcmp_P(cmd, PSTR("matxc")) == 0 ||
             strcmp_P(cmd, PSTR("fansc")) == 0 ||
             strcmp_P(cmd, PSTR("motoc")) == 0) {
    Serial.println(0);
  } else if (strcmp_P(cmd, PSTR("vendo")) == 0) {
    uint8_t hi = 0, lo = 0;
    if (readByteTimeout(hi) && readByteTimeout(lo)) {
      uint16_t len = (static_cast<uint16_t>(hi) << 8) | lo;
      uint8_t dump = 0;
      for (uint16_t i = 0; i < len; i++) {
        if (!readByteTimeout(dump)) {
          break;
        }
      }
    }
  } else if (strcmp_P(cmd, PSTR("unloc")) == 0) {
    Serial.println(F("Upload unlocked"));
  }
}

void pollSimHubSerial() {
  while (Serial.available() > 0) {
    uint8_t b = static_cast<uint8_t>(Serial.read());

    if (b == 0xFF) {
      if (headerFfCount < 6) {
        headerFfCount++;
      }
      continue;
    }

    if (headerFfCount >= 3) {
      char cmd[6];
      cmd[0] = static_cast<char>(b);
      bool ok = true;
      for (uint8_t i = 1; i < 5; i++) {
        uint8_t nextByte = 0;
        if (!readByteTimeout(nextByte)) {
          ok = false;
          break;
        }
        cmd[i] = static_cast<char>(nextByte);
      }
      headerFfCount = 0;

      if (ok) {
        cmd[5] = '\0';
        dispatchSimHubCommand(cmd);
      }
    } else {
      headerFfCount = 0;
    }
  }
}

void updateStartupSweep(unsigned long nowMs) {
  if (startupSweepActive) {
    if (nowMs - lastStartupStepMs >= STARTUP_STEP_MS) {
      lastStartupStepMs = nowMs;
      if (startupStep < 5) {
        currentLedMask = static_cast<uint8_t>((1U << (startupStep + 1)) - 1U);
        startupStep++;
      } else {
        currentLedMask = 0x00;
        startupSweepActive = false;
      }
    }
    return;
  }

  // Only turn LEDs off when USB CDC is closed (!Serial),
  // never timeout while SimHub holds steady RPM values.
  if (currentLedMask != 0x00 && !Serial) {
    currentLedMask = 0x00;
  }
}

void pollWheel() {
  // 1. Latch current button states (PL pulse)
  digitalWrite(PIN_PL, LOW);
  delayMicroseconds(5);
  digitalWrite(PIN_PL, HIGH);

  // 2. Read 3 button bytes (MISO) and shift out 5-bit LED mask in the 3rd byte (MOSI)
  SPI.beginTransaction(WHEEL_SPI_SETTINGS);
  digitalWrite(PIN_CS, LOW);

  uint8_t b1 = SPI.transfer(0x00);
  uint8_t b2 = SPI.transfer(0x00);
  uint8_t b3 = SPI.transfer(currentLedMask);

  digitalWrite(PIN_CS, HIGH);
  SPI.endTransaction();

  // 3. Send HID state to Windows only when any button changed
  if (firstButtonRead || b1 != prevButtons[0] || b2 != prevButtons[1] || b3 != prevButtons[2]) {
    firstButtonRead = false;
    prevButtons[0] = b1;
    prevButtons[1] = b2;
    prevButtons[2] = b3;

    for (uint8_t i = 0; i < 8; i++) {
      Joystick.setButton(i,      bitRead(b1, i));
      Joystick.setButton(i + 8,  bitRead(b2, i));
      Joystick.setButton(i + 16, bitRead(b3, i));
    }
    Joystick.sendState();
  }
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  Joystick.begin(false);

  pinMode(PIN_CS, OUTPUT);
  pinMode(PIN_PL, OUTPUT);
  digitalWrite(PIN_CS, HIGH);
  digitalWrite(PIN_PL, HIGH);

  SPI.begin();
  lastStartupStepMs = millis() - STARTUP_STEP_MS;
}

void loop() {
  pollSimHubSerial();
  updateStartupSweep(millis());

  unsigned long nowUs = micros();
  if (nowUs - lastPollUs >= POLL_INTERVAL_US) {
    lastPollUs = nowUs;
    pollWheel();
  }
}
