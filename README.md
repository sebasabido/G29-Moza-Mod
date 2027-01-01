# G29 Moza Mod (Arduino + SimHub)

<p align="center">
  <img src="thumbnail.png" alt="Logitech DIY G29 Moza Mod" width="280">
</p>

Convert a **Logitech G29** steering wheel rim into a **universal standalone USB wheel** compatible with **any Direct Drive wheelbase** using a standard Quick Release (**MOZA, Simagic, Simucube, VRS, Asetek, VNM, Conspit, PXN**, etc.), keeping all **24 buttons/shifters** working as a native Windows USB HID gamepad and driving the **10 integrated RPM LEDs** directly from **SimHub** as a native device.

## Wheelbase Compatibility & Mechanical Mounting

- **Compatible with Almost Any Direct Drive Base:** Almost every Direct Drive ecosystem (**MOZA, Simagic, Simucube, VRS, Asetek, VNM, Conspit, PXN**, etc.) delivers Force Feedback natively regardless of what wheel is attached mechanically, while the G29 buttons and LEDs run independently over USB.
- **Only Exception — Fanatec:** Fanatec wheelbases disable Force Feedback unless they detect official Fanatec shaft-pin electronics, so on Fanatec bases this mod will **not** enable FFB unless mounted through a **Fanatec Podium Hub** (or a compatible FFB-enabled hub/emulator such as **Simube** or **SRM**).
- **Rear Metal / Weight Plate (Recommended):** Because the G29 rim is light and relies on a plastic rear shell, mount a **steel/iron backing plate** behind the rim. This adds weight/solidity under Direct Drive torque, prevents the rear plastic from flexing or cracking, and provides a rigid mount for a **MOZA Quick Release**, **Simube Quick Release**, or other compatible QR.
- **External Microcontroller Routing (No Crushed USB Inside QR):** Rather than trying to squeeze the Arduino inside the Quick Release hub or route a USB plug through the QR shaft, the **7-wire G29 harness exits externally** from the back of the rim (clear of the QR flange) into a **protected external enclosure** housing the Arduino, which then plugs into your PC via USB.

## Included Files

| File | Description |
| :--- | :--- |
| `G29MOZA.ino` | Sketch for Arduino Leonardo / Pro Micro (24 HID buttons + `SIMHUB_1.4` serial protocol at `115200` baud + startup LED sweep). |
| `G29_Moza_Mod.shdp` | Installable **SimHub** (`>= 9.13.15`) device definition package with embedded wheel thumbnail and pre-configured `Default Profile` for 10 LEDs. |
| `wiring-diagram.svg` | Electrical wiring schematic (`G29 7-pin harness → External Arduino Pro Micro / Leonardo`). |
| `thumbnail.png` | Transparent wheel render used as the device thumbnail. |

## Electrical Wiring Diagram

<p align="center">
  <img src="wiring-diagram.svg" alt="Logitech G29 7-pin harness to Arduino Pro Micro and Leonardo wiring diagram" width="100%">
</p>

The Logitech G29 steering wheel PCB uses a **7-pin harness** (`Pin 1` to `Pin 7`, starting from `Pin 1 = Black / GND`) routed out from the rear of the wheel into the protected external Arduino enclosure.

> **Note:** Wire colors below match this specific G29 harness. If you use an aftermarket 7-pin replacement cable, verify the pin order (`Pin 1`–`Pin 7`) with a multimeter, as third-party cable colors can vary. Also note that **Arduino Pro Micro** boards (flashed as *Arduino Leonardo* in Arduino IDE) expose SPI on pins `14 / 16 / 15`, whereas a **full-size Arduino Leonardo** exposes the same SPI lines on the 6-pin **ICSP header**.

| G29 Connector | Wire Color | Signal | Arduino Pro Micro *(Leonardo bootloader)* | Full-Size Arduino Leonardo |
| :--- | :--- | :--- | :--- | :--- |
| **Pin 1** | Black | **GND** | `GND` | `GND` |
| **Pin 2** | Yellow | **MISO** (Buttons Data) | Pin `14` | `ICSP Pin 1` |
| **Pin 3** | White | **MOSI** (LEDs Data) | Pin `16` | `ICSP Pin 4` |
| **Pin 4** | Orange | **SCK** (SPI Clock) | Pin `15` | `ICSP Pin 3` |
| **Pin 5** | Grey | **CS** (LEDs Latch) | Pin `4` | Pin `4` |
| **Pin 6** | Green | **PL** (Buttons Parallel Load) | Pin `10` | Pin `10` |
| **Pin 7** | Red | **VCC (+5V)** | `VCC` (`5V`) | `5V` |

## How the 10 G29 LEDs Work

On the stock G29 wheel PCB, the **10 physical LEDs** are wired as **5 symmetrical pairs** driven by the 3rd SPI output byte (`MOSI`):

- `Bit 0` (`0x01`): LEDs `1` & `10` (outer greens)
- `Bit 1` (`0x02`): LEDs `2` & `9` (inner greens)
- `Bit 2` (`0x04`): LEDs `3` & `8` (outer ambers)
- `Bit 3` (`0x08`): LEDs `4` & `7` (inner oranges)
- `Bit 4` (`0x10`): LEDs `5` & `6` (center reds)

Both the sketch and the SimHub device expose **10 logical LEDs**: the Arduino mirrors LEDs `1..10` symmetrically onto the 5 hardware pairs, and the included `Default Profile` provides:
- **Symmetrical RPMs (`70%` – `100%`)** sweeping green-to-red from the outside inward, with a clean `200 ms` redline blink (smooth even at SimHub Free's 10 FPS cap).
- **Yellow Flag** blinking on the amber LEDs (`3..4` and `7..8`).
- **Pit Limiter** blinking across all 10 LEDs.

## Installation

1. **Install the `Joystick` library in Arduino IDE:**
   - Requires [`ArduinoJoystickLibrary`](https://github.com/MHeironimus/ArduinoJoystickLibrary) (also bundled with SimHub under `SimHub\_Addons\Arduino\Libraries\Joystick`).
2. **Upload the firmware to your Arduino:**
   - Open `G29MOZA.ino` in Arduino IDE.
   - Select your board (**Arduino Leonardo** — also used for ATmega32U4 Pro Micro) and COM port, then click **Upload**.
   - Once powered on via USB, the wheel performs a quick startup sweep across all 5 LED pairs.
3. **Install the SimHub device:**
   - Double-click `G29_Moza_Mod.shdp` (requires **SimHub** `9.13.15` or newer) or add it from **Devices → Add new device**.
   - It will appear as **Logitech DIY G29 Moza Mod** with automatic USB detection for **Arduino Leonardo** (`VID 0x2341`, `PID 0x8036`). *(If you use a board with a different USB PID/VID, update the VID/PID under "Device definition authoring tools" or add the device manually and pick its COM port).*
