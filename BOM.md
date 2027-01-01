# Bill of Materials for BayuPandu

The build goes in three stages. Buy only the list for the stage you are on.

1. **Breadboard**: test the parts and write the drivers.
2. **Carrier board**: a solid prototype that the modules plug into.
3. **Small device**: one board with the chips soldered on by the factory.

## Stage 1: breadboard

Shopee prices seen on 2027-01-01, some with a voucher.

| Part | Model | Price (IDR) | Notes |
| :-- | :-- | --: | :-- |
| ESP32 starter kit | with ESP-32S board, 0.96" OLED, 830-point breadboard | see shop | Also gives wires, buttons, a passive buzzer, LEDs and 220R/1k/10k resistors. The board is an older ESP32, **not an S3**: build the firmware with `esp32kit` and wire it as in [kit-wiring.md](documentation/kit-wiring.md). |
| Barometer | BMP280 module, pins already soldered | 13,523 | Power from 3V3. |
| Motion sensor | GY-521 (MPU-6050) | 16,392 | Pins probably need soldering. Power from 3V3. |
| GPS | GY-NEO6MV2 (NEO-6M) with antenna | 67,088 | Pins probably need soldering. |
| microSD module | small 6-pin module | 3,772 | Looks like the **3.3 V** type: power from 3V3, never 5V. Check for a regulator chip when it arrives. |
| Second breadboard, 830 points | | | For the buttons and buzzer: the ESP32 is too wide to leave holes free on both sides of one. |
| Male-to-male wires, pack of 40 | | | The kit has 10; the full wiring takes more than 26. |
| microSD card | 32 GB or smaller, FAT32 | | |
| Soldering iron and solder | | | For the module pins. |

Not needed yet: battery, charger, booster, MS5611. Power the breadboard from USB.

**Why BMP280 and not MS5611 (GY-63, about Rp 123,000)?** The datasheets give about 11 cm
and 10 cm of altitude noise. With those figures, the firmware's vario filter shows 0.04 and
0.02 m/s of climb error in still air, both well under the 0.2 m/s beep threshold. This is a
simulation, not a measurement.

## Stage 2: carrier board

The full list is in [hardware/carrier/README.md](hardware/carrier/README.md). On top of
stage 1 it needs an ESP32-S3 DevKitC-1, a 2.8" ILI9341 display, the **5 V** microSD
module, and the battery parts.

The current layout has a socket for a GY-63. A BMP280 module has a different pin order and
does not fit it, so the layout must change if the BMP280 stays.

## Stage 3: small device

**Draft.** This is a list of candidates to design around, not a checked design. Stock and
price are from the LCSC catalogue on 2027-01-01, in USD for one piece. JLCPCB assembles from
the same catalogue, but check its own stock before ordering.

### Soldered on by the factory

| Function | Part | LCSC number | Stock | Price |
| :-- | :-- | :-- | --: | --: |
| Processor | ESP32-S3-WROOM-1-N16R8 | C2913202 | 26,959 | 5.45 |
| Barometer | BMP581 | C5362283 | 24,683 | 2.21 |
| Motion sensor | BMI270 | C2836813 | 8,084 | 2.25 |
| GPS | ATGM336H-5N31 | C90770 | 11,712 | 3.23 |
| GPS antenna connector | IPEX-1 | C47986640 | 108,909 | 0.04 |
| Charger that also runs the device | BQ24074RGTR | C54313 | 3,352 | 2.11 |
| Battery protection | DW01A + FS8205A | C351410, C2830320 | 41,199+ | 0.10 |
| 3.3 V supply (buck-boost) | TPS63802DLAR | C2845237 | 18,536 | 0.96 |
| Inductor for it | 0.47 uH, 2520 | C54431896 | 2,398 | 0.07 |
| USB-C socket | TYPE-C-31-M-12 | C165948 | 141,133 | 0.19 |
| USB surge protection | USBLC6-2SC6 | C2827654 | 176,249 | 0.04 |
| microSD socket | TF-01A | C91145 | 67,529 | 0.19 |
| Buzzer | MLT-8530, passive | C94599 | 97,018 | 0.20 |
| Battery connector | JST S2B-PH-SM4-TB | C295747 | 29,999 | 0.20 |
| Power transistor | AO3401A | C15127 | 1,370,450 | 0.08 |
| Resistors, capacitors | 0603 | basic parts | | about 0.50 |
| **Total per board** | | | | **about 18** |

- **Barometer:** MS5611, BMP280 and BMP390 all showed no stock. The BMP581 is newer and
  quieter (Bosch gives 0.08 Pa at its best setting), but needs its own driver.
- **3.3 V supply:** a buck-boost keeps 3.3 V steady from a full cell to an empty one, without
  the 5 V step of the carrier board.
- **GPS:** the MAX-M10S (C4153167, 9.73) is the u-blox alternative.

### Bought locally

| Part | Notes |
| :-- | :-- |
| Display | 2.8" ILI9341 first; a sunlight-readable panel later. Decides the connector on the board. |
| 18650 cell and holder | Buy a known brand locally; lithium cells are awkward to ship. |
| GPS antenna | Ceramic, with an IPEX plug. |
| Buttons | Chosen with the case, so they work with gloves. |
| Case | PETG or ASA filament, screws, brass inserts, Velcro strap. |
