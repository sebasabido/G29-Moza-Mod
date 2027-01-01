# G29 Moza Mod (Arduino + SimHub)

<p align="center">
  <img src="thumbnail.png" alt="Logitech DIY G29 Moza Mod" width="280">
</p>

Convert a **Logitech G29** steering wheel rim into a standalone USB wheel (for example, to mount on a **Moza** wheelbase or any other Direct Drive base), keeping all **24 buttons/shifters** working as a native Windows USB HID gamepad and driving the **10 integrated RPM LEDs** directly from **SimHub** as a native device.

## Included Files

| File | Description |
| :--- | :--- |
| `G29MOZA.ino` | Sketch for Arduino Leonardo / Pro Micro (24 HID buttons + `SIMHUB_1.4` serial protocol at `115200` baud + startup LED sweep). |
| `G29_Moza_Mod.shdp` | Installable **SimHub** (`>= 9.13.15`) device definition package with embedded wheel thumbnail and pre-configured `Default Profile` for 10 LEDs. |
| `thumbnail.png` | Transparent wheel render used as the device thumbnail. |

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

## Wiring & Soldering *(Work in Progress)*

> ⚠️ **Note:** This section still needs photos/diagrams of the exact solder pads on the G29 wheel PCB and the full wire color mapping before making this repository public.

Pins currently configured in `G29MOZA.ino`:

| Signal | Arduino Leonardo | Arduino Pro Micro | Wire Color (This Build) | G29 PCB Solder Pad / Pin |
| :--- | :--- | :--- | :--- | :--- |
| **CS** (LEDs Latch) | Pin `4` | Pin `4` | Blue | *TBD* |
| **PL** (Buttons Parallel Load) | Pin `10` | Pin `10` | White | *TBD* |
| **MISO** (Buttons Data) | ICSP Pin `1` | Pin `14` | *TBD* | *TBD* |
| **SCK** (SPI Clock) | ICSP Pin `3` | Pin `15` | *TBD* | *TBD* |
| **MOSI** (LEDs Data) | ICSP Pin `4` | Pin `16` | *TBD* | *TBD* |
| **+5V** | `5V` | `VCC` | *TBD* | *TBD* |
| **GND** | `GND` | `GND` | *TBD* | *TBD* |

## Installation

1. **Install the `Joystick` library in Arduino IDE:**
   - Requires [`ArduinoJoystickLibrary`](https://github.com/MHeironimus/ArduinoJoystickLibrary) (also bundled with SimHub under `SimHub\_Addons\Arduino\Libraries\Joystick`).
2. **Upload the firmware to your Arduino:**
   - Open `G29MOZA.ino` in Arduino IDE.
   - Select your board (**Arduino Leonardo** or Pro Micro) and COM port, then click **Upload**.
   - Once powered on via USB, the wheel performs a quick startup sweep across all 5 LED pairs.
3. **Install the SimHub device:**
   - Double-click `G29_Moza_Mod.shdp` (requires **SimHub** `9.13.15` or newer) or add it from **Devices → Add new device**.
   - It will appear as **Logitech DIY G29 Moza Mod** with automatic USB detection for **Arduino Leonardo** (`VID 0x2341`, `PID 0x8036`). *(If you are using an Arduino Pro Micro or another clone with a different PID, update the VID/PID under "Device definition authoring tools" or add the device manually and pick its COM port).*
