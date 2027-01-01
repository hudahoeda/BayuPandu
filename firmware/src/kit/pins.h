#pragma once

// PINS: the starter kit's ESP32 board (ESP-32S / ESP32 DevKit, 30 or 38 pins).
// Included by config.h for the esp32kit build; wiring is in
// documentation/kit-wiring.md. Every pin is on both board sizes. Never used:
// 0, 12 (boot straps), 1/3 (USB serial), 6-11 (flash), 34-39 (input only, no
// pull-up).

// BUTTONS (to GND, internal pull-up)
#define PIN_UP 32
#define PIN_DOWN 33
#define PIN_ENTER 25
#define PIN_CANCEL 26

// I2C: OLED, BMP280, MPU-6050
#define PIN_SDA 21
#define PIN_SCL 22

// GPS on UART2, marked RX2 and TX2 on the board
// (ESP TX -> GPS RX, GPS TX -> ESP RX)
#define PIN_GPS_TX 17
#define PIN_GPS_RX 16

// BUZZER: passive, driven by LEDC, through a 220 ohm resistor
#define PIN_BUZZER 27

// LED: the blue one on most boards; lit while climbing
#define PIN_LED_BUILTIN 2

// SD CARD: alone on the VSPI bus. The names are the display's because the card
// driver shares its bus on the main board; the kit has no TFT.
#define TFT_MISO 19
#define TFT_MOSI 23
#define TFT_SCLK 18
#define PIN_SD_CS 5
// Breadboard wires are long and loose; a flight log needs very little speed.
#define SD_CLOCK_HZ 4000000

#if defined(CONFIG_IDF_TARGET_ESP32)
namespace KitPinCheck {
constexpr bool reserved(int pin) {
    return pin == 0 || pin == 1 || pin == 3 || (pin >= 6 && pin <= 12) || pin >= 34;
}
constexpr int kPins[] = {PIN_UP, PIN_DOWN, PIN_ENTER, PIN_CANCEL, PIN_SDA, PIN_SCL,
                         PIN_GPS_TX, PIN_GPS_RX, PIN_BUZZER, PIN_LED_BUILTIN, TFT_MISO,
                         TFT_MOSI, TFT_SCLK, PIN_SD_CS};
constexpr int kCount = sizeof(kPins) / sizeof(kPins[0]);
constexpr bool allFree(int i = 0) {
    return i == kCount || (!reserved(kPins[i]) && allFree(i + 1));
}
constexpr bool unique(int i, int j) {
    return j == kCount || (kPins[i] != kPins[j] && unique(i, j + 1));
}
constexpr bool allDistinct(int i = 0) {
    return i == kCount || (unique(i, i + 1) && allDistinct(i + 1));
}
static_assert(allFree(), "a pin in kit/pins.h is a strap, flash, console or input-only pin on the ESP32");
static_assert(allDistinct(), "two functions in kit/pins.h share a GPIO");
}  // namespace KitPinCheck
#elif defined(ARDUINO)
#error "The esp32kit build is for the original ESP32. Use esp32s3 for an ESP32-S3."
#endif
