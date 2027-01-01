# Task: draw my breadboard wiring in 3D

Make an interactive 3D scene of the breadboard below that I can rotate and zoom on a
phone, so I can copy the wiring by eye. I am a beginner. Follow the hole numbers exactly.
If something is unclear, ask me; do not invent pins or wires.

## What I want to see

- Every part, with its name and its pin names readable.
- Every wire as a curved, coloured tube that visibly ends in the right hole.
- A **step selector**: Step 1 shows only Step 1. Each later step adds its parts and dims
  the earlier wires.
- Tap a wire to highlight it and show its text, for example "SDA: a11 to a26".
- Buttons for a top view and for hiding the module bodies, because they cover holes.
- A checklist of the current step's wires that I can tick off.

## Breadboard

- One 830-point breadboard, about 165 x 55 x 9 mm, hole spacing 2.54 mm.
- Columns 1 to 63 run left to right. Rows a to j run from the **bottom (near me)** to the top.
- In one column, a-b-c-d-e are joined, and f-g-h-i-j are joined. The two groups are not.
- The gap between e and f is 7.62 mm; all other rows are 2.54 mm apart.
- Bottom rails: red (+) carries **3.3 V**, blue (-) carries **GND**. The top rails are not used.
- Some breadboards split the rails in the middle, near column 31. Step 2 bridges that.

Position of a hole in mm: x = (column - 1) x 2.54. Height up the board: a 0, b 2.54, c 5.08,
d 7.62, e 10.16, f 17.78, g 20.32, h 22.86, i 25.40, j 27.94. The bottom rails are below row a.

## ESP32 board (30 pins, "ESP32 DevKit V1" type)

- About 51.5 x 28 mm, black, metal Wi-Fi module, Micro-USB socket. Two rows of 15 pins,
  25.4 mm apart.
- It lies flat with the **USB socket pointing left**, hanging over the breadboard's left
  end. The antenna points right.
- The body covers rows b to j from column 1 to about 18. **Only row a stays free**, so every
  ESP32 wire starts in row a.

| Column | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
| :-- | :-- | :-- | :-- | :-- | :-- | :-- | :-- | :-- | :-- | :-- | :-- | :-- | :-- | :-- | :-- |
| Pin in row b | 3V3 | GND | D15 | D2 | D4 | RX2 | TX2 | D5 | D18 | D19 | D21 | RX0 | TX0 | D22 | D23 |
| Pin in row j | VIN | GND | D13 | D12 | D14 | D27 | D26 | D25 | D33 | D32 | D35 | D34 | VN | VP | EN |

RX2 is GPIO 16 and TX2 is GPIO 17.

## Modules

Each module has its pins in **row e** and its body lying over rows f to j, away from me.
Rows a to d in front of it stay free for wires.

| Module | Body, about | Columns, left to right |
| :-- | :-- | :-- |
| OLED 0.96", blue board, black glass | 27 x 27 mm | 23 GND, 24 VCC, 25 SCL, 26 SDA |
| BMP280, small purple board | 12 x 15 mm | 32 VCC, 33 GND, 34 SCL, 35 SDA |
| MPU6050 (GY-521), blue board | 21 x 16 mm | 38 VCC, 39 GND, 40 SCL, 41 SDA, 42 XDA, 43 XCL, 44 AD0, 45 INT |
| GPS NEO-6M, blue board, square antenna on a cable | 26 x 36 mm | 50 VCC, 51 RX, 52 TX, 53 GND |
| microSD module, small, blue | 18 x 24 mm | 58 3V3, 59 CS, 60 MOSI, 61 CLK, 62 MISO, 63 GND |

**The module pin orders are typical, not confirmed.** Sellers differ, and the OLED often has
GND and VCC the other way round. Show this on screen: "Match the NAMES printed on your
module, not the position." Let me swap the pin order of a module, and move its wires with it.

## Wires

"red rail" and "blue rail" mean the bottom rails.

### Step 1: OLED and barometer (10 wires)

| # | Net | From | To | Colour |
| --: | :-- | :-- | :-- | :-- |
| 1 | 3V3 | a1 | red rail | red |
| 2 | GND | a2 | blue rail | black |
| 3 | GND | c23 | blue rail | black |
| 4 | 3V3 | c24 | red rail | red |
| 5 | 3V3 | c32 | red rail | red |
| 6 | GND | c33 | blue rail | black |
| 7 | SDA | a11 | a26 | blue |
| 8 | SCL | a14 | a25 | yellow |
| 9 | SDA | b26 | a35 | blue |
| 10 | SCL | b25 | a34 | yellow |

Wires 5 and 6 enter the rails left of column 30, in case the rails are split.

### Step 2: motion sensor (6 wires)

| # | Net | From | To | Colour |
| --: | :-- | :-- | :-- | :-- |
| 11 | 3V3 | red rail, column 29 | red rail, column 34 | red |
| 12 | GND | blue rail, column 29 | blue rail, column 34 | black |
| 13 | 3V3 | c38 | red rail | red |
| 14 | GND | c39 | blue rail | black |
| 15 | SDA | b35 | a41 | blue |
| 16 | SCL | b34 | a40 | yellow |

### Step 3: GPS (4 wires)

| # | Net | From | To | Colour |
| --: | :-- | :-- | :-- | :-- |
| 17 | 3V3 | c50 | red rail | red |
| 18 | GND | c53 | blue rail | black |
| 19 | GPS_TX | a6 | a52 | green |
| 20 | GPS_RX | a7 | a51 | white |

They cross on purpose: the GPS's TX goes to the ESP32's RX2.

### Step 4: microSD (6 wires)

Only after the module is confirmed to be the 3.3 V type.

| # | Net | From | To | Colour |
| --: | :-- | :-- | :-- | :-- |
| 21 | 3V3 | c58 | red rail | red |
| 22 | GND | c63 | blue rail | black |
| 23 | SD_CS | a8 | a59 | orange |
| 24 | SD_MOSI | a15 | a60 | purple |
| 25 | SD_CLK | a9 | a61 | grey |
| 26 | SD_MISO | a10 | a62 | brown |

### Step 5: buttons and buzzer (draw as a separate scene)

These use the ESP32's row j pins, which have no free holes on one breadboard. They need a
**second breadboard**, with the ESP32 bridging both: row j pins in the upper breadboard, row
b pins in the lower one. Remove the power rail strip between the boards so they sit close
enough. Show the connections; the exact holes depend on the breadboards.

| Part | One side | Other side |
| :-- | :-- | :-- |
| Button UP | D32 | GND |
| Button DOWN | D33 | GND |
| Button ENTER | D25 | GND |
| Button CANCEL | D26 | GND |
| Passive buzzer | D27 through a **220 ohm resistor** | GND |

Each button has four legs in two joined pairs: use two diagonal legs.

## Safety notes to show on screen

- Unplug USB before changing any wire.
- Nothing connects to VIN. Everything runs from 3V3.
- Check VCC and GND twice before plugging in: swapping them kills modules.
- The GPS and MPU6050 pins must be soldered first. Loose pins do not work.

## Check your drawing before you show me

1. No wire touches VIN, EN, VP, VN, RX0 or TX0.
2. Every 3V3 wire ends at a red rail, a1, or a module's VCC or 3V3 pin. Every GND wire ends
   at a blue rail, a2, or a module's GND pin.
3. D21 reaches SDA on the OLED, BMP280 and MPU6050. D22 reaches SCL on the same three.
4. No two wire ends share a hole.
5. Steps 1 to 4 have 26 wires.
