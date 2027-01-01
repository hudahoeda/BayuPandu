# Starter kit wiring: original ESP32

For the breadboard stage: the starter kit's ESP32 board (ESP-32S, **not** an S3),
its 0.96" OLED, and the sensor modules. The main board's wiring is in
[pinout.md](pinout.md); the pins differ.

**Status:** the program compiles and its sensor maths is tested, but it has not run
on real parts yet.

![The three pages: flight, GPS, check](kit-oled.png)

## Before you start

- Everything here runs from **3V3**. Nothing goes to 5V/VIN.
- Unplug USB before you change a wire.
- Swapping VCC and GND is the mistake that kills modules. Read the names printed on
  the module each time: pin order differs between sellers, and the OLED comes both ways.
- Run one wire from the ESP32's 3V3 to the breadboard's red rail and one from GND to
  the blue rail. On some breadboards the rails are split in the middle.

- **One breadboard is enough for everything except the buttons and buzzer.** The ESP32
  board is so wide that only one side keeps a free row of holes. Keep the side with 3V3,
  D21 and D22 free; the OLED, sensors, GPS and microSD all connect there. The buttons and
  buzzer are on the other side and need a second breadboard, with the ESP32 bridging both.
- The kit has 10 male-to-male wires, just enough for the OLED and BMP280. Everything on
  the first breadboard takes 26.
- Hole by hole positions are in [breadboard-3d-handoff.md](breadboard-3d-handoff.md).
  [breadboard-3d.html](breadboard-3d.html) draws them in 3D, step by step, with a checklist:
  download it and open it in a browser (it needs internet for the 3D library).

## Wiring

| Part | Pin on the part | ESP32 | Notes |
| :-- | :-- | :-- | :-- |
| **OLED** | VCC, GND | 3V3, GND | |
| | SDA | 21 | the same two pins serve all three |
| | SCL (or SCK) | 22 | |
| **BMP280** | VCC (or VIN), GND | 3V3, GND | |
| | SDA, SCL | 21, 22 | |
| **MPU6050** | VCC, GND | 3V3, GND | other pins stay free |
| | SDA, SCL | 21, 22 | |
| **Buzzer** (passive) | + | 27, **through a 220 ohm resistor** | without it the buzzer can overload the pin |
| | - | GND | |
| **Button UP** | one side / other side | 32 / GND | no resistor needed |
| **Button DOWN** | | 33 / GND | |
| **Button ENTER** | | 25 / GND | |
| **Button CANCEL** | | 26 / GND | |
| **GPS** | VCC, GND | 3V3, GND | |
| | TX | 16 (RX2) | TX goes to RX |
| | RX | 17 (TX2) | |
| **microSD** (3.3 V type) | 3V3 (or VCC), GND | 3V3, GND | read the warning below |
| | CS | 5 | |
| | MOSI (or DI) | 23 | |
| | CLK (or SCK) | 18 | |
| | MISO (or DO) | 19 | |

- **Buttons** have four legs in two joined pairs. Use two legs that are diagonal to each
  other and it works whichever way the button is turned.
- **Which buzzer is passive?** The active one usually has a sticker on top and is sealed
  underneath; the passive one usually shows a green board underneath.
- **microSD:** there are two kinds. The small one without a regulator chip takes 3.3 V
  only. The larger one with an AMS1117 chip needs 5 V and won't work from 3V3.

## Load the program

Needs [PlatformIO](https://platformio.org/install) (the VS Code extension is easiest).

```bash
cd firmware
pio run -e esp32kit -t upload
pio device monitor -e esp32kit
```

- **No port appears:** try another USB cable (some only charge), then install the driver
  for the board's USB chip, CP2102 or CH340.
- **"Connecting..." and then it fails:** hold the BOOT button until the upload starts.

## Add one part at a time

The program runs with anything missing, so check each part before adding the next. The
monitor lists what it finds at start, and prints a line every second.

1. **ESP32 alone.** The monitor says `BayuPandu ... starter kit build`.
2. **OLED.** The scan lists `0x3C OLED`, and the screen shows `NO BAROMETER`.
3. **BMP280.** The scan lists `0x76` or `0x77`. The height
   starts at zero a few seconds after start; the EN button on the ESP32 restarts it. Lift
   the sensor by a metre: it should show about `+1.0m`.
4. **Buzzer.** One beep at start, then faster, higher beeps as you lift the sensor.
5. **Buttons.** UP and DOWN change the page, ENTER sets the height to zero, CANCEL turns
   the sound off and on.
6. **MPU6050.** Keep the board still while it starts. The Check page shows pitch and roll.
7. **GPS.** Take it outside. The first fix can take several minutes.
8. **microSD**, FAT32, 32 GB or smaller, put in before power-up. The page shows `READY`.
   Flights are recorded by themselves; see [flight-log.md](flight-log.md).

The height wanders by some tens of centimetres, and more with wind, doors or a fan: it is
air pressure. Shade the sensor from sun and breath.

## If something is missing

| You see | Check |
| :-- | :-- |
| `nothing found` in the scan | 3V3, GND, and that SDA and SCL are not swapped |
| One module missing | its own four wires; loose pins that are not soldered |
| `unknown` in the scan | send the number, it tells which chip it is |
| OLED found but the picture is shifted | it has an SH1106 chip; see the note in `src/kit/main.cpp` |
| `gps no data (0 bytes)` | GPS power, and GPS TX to 16 |
| `gps no data` with bytes counting up | a speed other than 9600 baud |
| `no card` | the card's format, its wires, and the module type |
| The board restarts over and over | a short circuit, or too little power: try another USB port |
