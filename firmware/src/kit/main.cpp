// BayuPandu on the breadboard starter kit: an original ESP32, a 0.96" OLED and a
// BMP280. It shares the vario, flight log and GPS code with the main firmware and
// leaves out the colour display. Parts can be added one at a time: whatever is
// missing is shown as missing and the rest keeps working.

#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>

#include "config.h"  // pins; the HAL headers below need them

#include "HAL/ArduinoImpl.h"
#include "HAL/AudioImpl.h"
#include "HAL/Bmp280Barometer.h"
#include "HAL/Mpu6050Imu.h"
#include "HAL/NmeaGps.h"
#include "HAL/SdStorage.h"
#include "KitScreen.h"
#include "Services/DataFusionManager.h"
#include "Services/FlightLogger.h"
#include "Services/GPSService.h"
#include "Services/IMUService.h"
#include "Services/VariometerService.h"
#include "UI/InputManager.h"
#include "version.h"

namespace {

constexpr uint32_t kScreenPeriodMs = 250;
constexpr uint32_t kReportPeriodMs = 1000;
constexpr uint8_t kOledAddress = 0x3C;

ArduinoImpl board;
AudioImpl audio;
Bmp280Barometer barometer(Wire);
Mpu6050Imu imu(Wire);
NmeaGps gps(Serial2, PIN_GPS_RX, PIN_GPS_TX, GPS_BAUD_RATE);
SdStorage storage;

VariometerService vario(barometer, audio, board);
GPSService gpsService(gps);
IMUService imuService(imu);
DataFusionManager fusion(vario, gpsService, imuService, board);
FlightLogger logger(storage);
InputManager buttons(board);

// For a 1.3" OLED, which has an SH1106 chip and shows a shifted picture with this
// line, use U8G2_SH1106_128X64_NONAME_F_HW_I2C instead.
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);

kit::Page page = kit::Page::Flight;
bool muted = false;
bool screenFound = false;
bool heightSet = false;
float zeroAltitude = 0.0f;
bool wasPressed[InputManager::MAX_BUTTONS] = {};
uint32_t lastScreenMs = 0;
uint32_t lastReportMs = 0;

// Three characters from the chip's MAC address, for the flight log's file name.
const char* deviceId() {
    static char id[4] = "000";
    static const char digits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    uint32_t v = static_cast<uint32_t>(ESP.getEfuseMac() >> 24) & 0xFFFFFF;
    for (int i = 2; i >= 0; i--) {
        id[i] = digits[v % 36];
        v /= 36;
    }
    return id;
}

void scanI2c() {
    Serial.println("I2C scan (SDA 21, SCL 22):");
    int count = 0;
    for (uint8_t a = 0x08; a < 0x78; a++) {
        if (!i2c::present(Wire, a)) continue;
        const char* name = a == 0x3C || a == 0x3D ? "OLED"
                           : a == 0x76 || a == 0x77 ? "barometer"
                           : a == 0x68 || a == 0x69 ? "motion sensor"
                                                    : "unknown";
        Serial.printf("  0x%02X  %s\n", a, name);
        count++;
    }
    if (count == 0) Serial.println("  nothing found: check 3V3, GND, SDA and SCL");
}

kit::Card cardState() {
    switch (logger.getStatus()) {
        case FlightLogger::Status::NoCard: return kit::Card::Missing;
        case FlightLogger::Status::Ready: return kit::Card::Ready;
        case FlightLogger::Status::Recording: return kit::Card::Recording;
        case FlightLogger::Status::WriteFailed: return kit::Card::Failed;
    }
    return kit::Card::Missing;
}

kit::View makeView() {
    FlightData d = fusion.getFusedFlightData();
    kit::View v;
    v.baroOk = vario.hasData();
    v.climb = vario.getVerticalSpeed();
    v.altitude = vario.getAltitude();
    v.height = heightSet ? v.altitude - zeroAltitude : 0.0f;
    barometer.readTemperature(v.celsius);
    v.muted = muted;
    v.gpsTalking = gpsService.isResponding();
    v.gpsFix = v.gpsTalking && d.gpsData.hasValidFix;
    v.satellites = d.gpsData.satellites;
    v.latitude = d.gpsData.latitude;
    v.longitude = d.gpsData.longitude;
    v.gpsAltitude = d.gpsData.altitude;
    v.speedKmh = d.gpsData.speed * 3.6f;
    v.hasTime = v.gpsTalking && d.gpsData.timestamp > 0;
    uint32_t s = d.gpsData.timestamp / 1000;
    v.hour = s / 3600;
    v.minute = s / 60 % 60;
    v.second = s % 60;
    v.imuOk = imu.isFound();
    v.pitch = d.attitude.pitch;
    v.roll = d.attitude.roll;
    v.card = cardState();
    v.recordingSeconds = logger.getRecordingSeconds(millis());
    return v;
}

void onPress(int button) {
    int p = static_cast<int>(page);
    switch (button) {
        case 0: page = static_cast<kit::Page>((p + kit::kPageCount - 1) % kit::kPageCount); break;  // UP
        case 1: page = static_cast<kit::Page>((p + 1) % kit::kPageCount); break;                    // DOWN
        case 2: heightSet = false; break;  // ENTER: height counts from here
        case 3:                            // CANCEL: sound off and on
            muted = !muted;
            vario.setMuted(muted);
            break;
    }
    lastScreenMs = millis() - kScreenPeriodMs;  // answer at once
}

void handleButtons() {
    buttons.update();
    for (int i = 0; i < InputManager::MAX_BUTTONS; i++) {
        bool pressed = buttons.getButtonState(i);
        if (pressed && !wasPressed[i]) onPress(i);
        wasPressed[i] = pressed;
    }
}

void report(const kit::View& v) {
    if (v.baroOk) Serial.printf("climb %+.2f m/s  alt %.1f m  height %+.2f m  %.1f C", v.climb, v.altitude, v.height, v.celsius);
    else Serial.print("barometer MISSING");
    if (!v.gpsTalking) Serial.printf("  |  gps no data (%lu bytes)", static_cast<unsigned long>(gps.bytesReceived()));
    else Serial.printf("  |  gps %s %d sat", v.gpsFix ? "fix" : "no fix", v.satellites);
    if (v.imuOk) Serial.printf("  |  pitch %.0f roll %.0f", v.pitch, v.roll);
    else Serial.print("  |  motion sensor MISSING");
    static const char* const cards[] = {"no card", "ready", "recording", "WRITE FAILED"};
    Serial.printf("  |  card %s\n", cards[static_cast<int>(v.card)]);
}

}  // namespace

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);
    Serial.printf("\nBayuPandu %s, starter kit build\n", BAYUPANDU_VERSION);

    pinMode(PIN_LED_BUILTIN, OUTPUT);
    buttons.initPins();
    audio.initialize();
    audio.tone(1000, 120);  // proves the buzzer works

    Wire.begin(PIN_SDA, PIN_SCL);
    Wire.setClock(400000);
    scanI2c();
    screenFound = i2c::present(Wire, kOledAddress);
    if (screenFound) {
        oled.setBusClock(400000);
        oled.begin();
        oled.setFont(u8g2_font_7x13B_tf);
        oled.drawStr(32, 28, "BAYUPANDU");
        oled.setFont(u8g2_font_6x10_tf);
        oled.drawStr(28, 46, "keep it still");
        oled.sendBuffer();
    }

    barometer.initialize();
    if (barometer.isFound()) {
        Serial.printf("Barometer: %s at 0x%02X\n", barometer.isBme280() ? "BME280" : "BMP280", barometer.getAddress());
    }
    if (imu.initialize()) {
        Serial.printf("Motion sensor: id 0x%02X at 0x%02X, %s\n", imu.getChipId(), imu.getAddress(),
                      imu.calibrate() ? "calibrated" : "moved, so not calibrated");
    }
    gps.initialize();
    storage.initialize();
    logger.setDevice(deviceId(), "ESP32");
    logger.setBarometer(barometer.isBme280() ? "Bosch,BME280,9000" : "Bosch,BMP280,9000");
    logger.initialize();
    Serial.println("UP/DOWN: page   ENTER: height to zero   CANCEL: sound on/off\n");
}

void loop() {
    // Once per fresh sample, never twice for the same one (see Bmp280Barometer).
    if (barometer.poll()) {
        vario.update();
        digitalWrite(PIN_LED_BUILTIN,
                     vario.hasData() && vario.getVerticalSpeed() >= VariometerService::kClimbToneThreshold);
    }
    gpsService.update();
    imuService.update();
    fusion.fuseData();

    uint32_t now = millis();
    logger.update(fusion.getFusedFlightData(), now);
    handleButtons();

    // The first seconds are the filter settling, so the height starts after them.
    if (!heightSet && vario.hasData() && now > 3000) {
        zeroAltitude = vario.getAltitude();
        heightSet = true;
    }

    if (screenFound && now - lastScreenMs >= kScreenPeriodMs) {
        lastScreenMs = now;
        kit::draw(oled.getU8g2(), page, makeView());
        oled.sendBuffer();
    }
    if (now - lastReportMs >= kReportPeriodMs) {
        lastReportMs = now;
        report(makeView());
    }
}
