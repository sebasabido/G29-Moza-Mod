# G29 Moza Mod (Arduino + SimHub)

<p align="center">
  <img src="thumbnail.png" alt="Logitech DIY G29 Moza Mod" width="280">
</p>

Conversión de un aro **Logitech G29** para utilizarlo de forma independiente por USB (por ejemplo, adaptado a una base **Moza** u otra base Direct Drive), manteniendo operativos sus **24 botones/levas** como gamepad HID en Windows y sus **10 LEDs** integrados controlados directamente desde **SimHub** como dispositivo nativo.

## Archivos incluidos

| Archivo | Descripción |
| :--- | :--- |
| `G29MOZA.ino` | Sketch para Arduino Leonardo / Pro Micro (24 botones HID + protocolo serie `SIMHUB_1.4` a `115200` baud y barrido inicial al conectar). |
| `G29_Moza_Mod.shdp` | Paquete de dispositivo instalable para **SimHub** (`>= 9.13.15`) con miniatura integrada y perfil por defecto (`Default Profile`) ya configurado para 10 LEDs. |
| `thumbnail.png` | Imagen transparente del volante utilizada como miniatura del dispositivo. |

## Cómo funcionan los 10 LEDs del G29

Físicamente, la placa del aro G29 conecta los **10 LEDs** en **5 parejas simétricas** cableadas al 3.er byte SPI (`MOSI`):

- `Bit 0` (`0x01`): LEDs `1` y `10` (verdes exteriores)
- `Bit 1` (`0x02`): LEDs `2` y `9` (verdes interiores)
- `Bit 2` (`0x04`): LEDs `3` y `8` (ámbar exteriores)
- `Bit 3` (`0x08`): LEDs `4` y `7` (naranjas interiores)
- `Bit 4` (`0x10`): LEDs `5` y `6` (rojos centrales)

Tanto el sketch como el dispositivo en SimHub trabajan con **10 LEDs lógicos**: el Arduino mapea simétricamente los LEDs `1..10` sobre las 5 parejas físicas y el perfil por defecto en SimHub incluye:
- **RPMs simétricos (`70%` – `100%`)** de verde a rojo desde los extremos hacia el centro, con parpadeo de redline a `200 ms` (estable incluso a 10 FPS en SimHub Free).
- **Bandera amarilla** parpadeante sobre los LEDs ámbar (`3..4` y `7..8`).
- **Limitador de pit lane** parpadeante en los 10 LEDs.

## Cableado y soldadura *(pendiente de completar)*

> ⚠️ **Nota:** Esta sección está pendiente de completar con la foto/esquema exacto de los puntos de soldadura en la placa del G29 y el código de colores completo de los cables antes de hacer público el repositorio.

Pines configurados actualmente en `G29MOZA.ino`:

| Señal | Arduino Leonardo | Arduino Pro Micro | Cable en este montaje | Punto en PCB G29 |
| :--- | :--- | :--- | :--- | :--- |
| **CS** (Latch LEDs) | Pin `4` | Pin `4` | Azul | *Por documentar* |
| **PL** (Parallel Load botones) | Pin `10` | Pin `10` | Blanco | *Por documentar* |
| **MISO** (Datos botones) | ICSP Pin `1` | Pin `14` | *Por documentar* | *Por documentar* |
| **SCK** (Reloj SPI) | ICSP Pin `3` | Pin `15` | *Por documentar* | *Por documentar* |
| **MOSI** (Datos LEDs) | ICSP Pin `4` | Pin `16` | *Por documentar* | *Por documentar* |
| **+5V** | `5V` | `VCC` | *Por documentar* | *Por documentar* |
| **GND** | `GND` | `GND` | *Por documentar* | *Por documentar* |

## Instalación

1. **Instalar la librería `Joystick` en Arduino IDE:**
   - Necesitas [`ArduinoJoystickLibrary`](https://github.com/MHeironimus/ArduinoJoystickLibrary) (también viene incluida en SimHub dentro de `SimHub\_Addons\Arduino\Libraries\Joystick`).
2. **Subir el firmware al Arduino:**
   - Abre `G29MOZA.ino` en Arduino IDE.
   - Selecciona tu placa (**Arduino Leonardo** o Pro Micro) y el puerto COM, y súbelo.
   - Al terminar, el volante hará un barrido de comprobación en las 5 parejas de LEDs.
3. **Instalar el dispositivo en SimHub:**
   - Abre `G29_Moza_Mod.shdp` con **SimHub** (`9.13.15` o superior) o añádelo desde **Devices → Add new device**.
   - El dispositivo aparece como **Logitech DIY G29 Moza Mod** con detección automática por USB para **Arduino Leonardo** (`VID 0x2341`, `PID 0x8036`). *(Si usas Arduino Pro Micro u otro clon con distinto PID, ajusta el VID/PID en "Device definition authoring tools" o añade el dispositivo manualmente y selecciona el puerto COM).*
