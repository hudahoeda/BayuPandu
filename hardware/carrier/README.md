# BayuPandu carrier board (rev A, draft)

A prototyping board that ready-made modules plug into. It is for learning and for
writing the sensor drivers; the small integrated device comes after it.

**Status: draft layout, do not order yet.** The board is 120 x 100 mm with two copper
layers. It passes the design rule check and matches the schematic, but nothing has been
built or tested. Measure the real modules against it first (see below).

- `bayupandu-carrier.kicad_pro`: the project (KiCad 10 / Kelvin)
- `schematic.pdf`: the schematic to read
- `board.pdf`, `board-top.png`: the board (page 1 front, page 2 back seen from behind)
- `libs/`: symbols and footprints for the modules

The wiring follows `documentation/pinout.md` and `firmware/src/config.h`, except
that the display's SDO pin is not connected (see Design choices).

## Shopping list

| Ref | Part | Check before buying |
| :-- | :-- | :-- |
| U1 | ESP32-S3-DevKitC-1, N8 or N16R8, 2 x 22 pins | same pin order as Espressif's v1.1 |
| U2 | TP4056 USB-C charger **with protection** | six pads: IN+/-, B+/-, OUT+/- |
| U3 | MT3608 adjustable boost module | VIN+/- and VOUT+/- |
| U4 | GY-63 (MS5611) barometer | VCC GND SCL SDA CSB SDO PS |
| U5 | GY-521 (MPU-6050) motion sensor | VCC GND SCL SDA XDA XCL AD0 INT |
| U6 | GY-NEO6MV2 GPS with antenna | VCC RX TX GND; some boards differ |
| U7 | 2.8" ILI9341 **SPI** 240x320 (MSP2806, or MSP2807 with touch) | 14-pin header; its own SD slot is not used |
| U8 | microSD card module, 42 x 25 mm, **5 V** type with an AMS1117 regulator | CS SCK MOSI MISO VCC GND, bent pins already fitted |
| | Right-angle female header, 1 x 6, 2.54 mm | for U8 |
| J1 | 18650 cell, holder, and a JST-XH 2-pin lead | check polarity before plugging in |
| J2 | Panel on/off switch, 2 A or more, and a 5.08 mm screw terminal | |
| D1 | 1N5819 | |
| D2 | 3 mm LED | |
| BZ1 | **Passive** piezo buzzer | an active buzzer can't play tones |
| SW1-4 | 12 mm push buttons | |
| C2, C3 | 100 uF and 47 uF, 16 V electrolytic | |
| C1, C4-C7 | 100 nF ceramic, 5 pcs | |
| R1, R2 | 100k, 2 pcs | |
| R5, R6, R8 | 10k, 3 pcs (there is no R7) | |
| R3, R4 | 1k, 100 ohm | |
| | Female and male 2.54 mm headers, 2-pin jumper cap | |
| | Multimeter | needed to set U3 |

R9 and R10 (4k7) are not fitted; they are there in case the modules have no I2C pull-ups.

## Check before ordering

Print `board.pdf` at 100% and lay the real modules on it.

| Module | Where the footprint comes from | Check |
| :-- | :-- | :-- |
| U1 DevKit | Espressif's drawing; a second right-hand row fits clones 2.54 mm wider | row spacing, pin names |
| U7 display | LCDwiki's MSP2806 drawing | the 14-pin header and the four holes |
| U8 microSD | pin order from photos, size from a listing | pin names, and that it fits under the display |
| U4, U5, U6 | pin order from listings, outline approximate | pin names, and that neighbours don't touch |
| U2, U3 | a marked space and wire holes, no exact fit needed | the module fits its box |

U2 and U3 are joined with short wires. Go by the names printed on the module, not by
which hole is nearest.

Fit U1 and U4 to U7 on female sockets. The parts under the display must stay below about
8 mm. Use nylon screws or washers: tracks run close to the screw holes.

## First power-up

1. Leave the JP1 jumper **off** and the DevKit out of its socket.
2. Check the battery polarity at J1 with a multimeter, plug it in, and switch on.
3. Measure TP1 to TP2 and turn the screw on U3 until it reads 5.0 V. These modules
   can arrive set much higher, which would destroy the DevKit.
4. Switch off, fit the DevKit and JP1, and switch on again.

## Design choices

- **Power:** cell > TP4056 > switch > 5 V boost > D1 > DevKit 5V pin. The DevKit's own
  regulator makes 3.3 V for everything else. Boosting first keeps 3.3 V steady as the
  cell drains; it costs some battery life, which is fine for a prototype.
- **USB and battery together:** D1 stops USB from feeding back into the boost. The
  official DevKit has a matching diode on its USB side; check that a clone has it too.
- **BAT- is not GND.** The protection circuit on U2 sits between them.
- **microSD card:** a separate 5 V module lies **face down** under the display, in a
  right-angle socket, with the slot at the top edge. Face down is what lines its bent pins
  up with the socket. Don't use the small 3.3 V modules here: this socket carries 5 V.
- **Display SDO is not connected.** The microSD module drives MISO all the time, so nothing
  else may share that line. The firmware never reads the display, so nothing is lost.
- **If the card won't start:** the module has 3.3k resistors in its signal lines, which may
  be too slow for the 20 MHz set in `firmware/src/HAL/SdStorage.h` (`kClockHz`). Try 4 MHz.
