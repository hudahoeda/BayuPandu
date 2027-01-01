#pragma once

#include "Bmp280Math.h"
#include "I2cRegisters.h"
#include "IBarometer.h"
#include <cmath>

// BMP280 (or BME280) on I2C at 0x76 or 0x77, at its finest setting: 16 pressure
// readings averaged, about 11 cm of noise, a new sample about every 40 ms.
//
// Call poll() every loop and update the vario only when it returns true. The
// vario filter counts every reading as new evidence, so feeding it the same
// sample twice would make it trust the sensor too much.
//
// The chip's own smoothing filter stays off: the vario filter does that job, and
// two in a row would only add delay. A sensor that is unplugged is looked for
// again every 2 seconds.
class Bmp280Barometer : public IBarometer {
public:
    explicit Bmp280Barometer(TwoWire& bus) : bus(bus) {}

    bool initialize() override {
        found = false;
        haveReading = false;
        lastTryMs = millis();
        for (uint8_t candidate : {0x76, 0x77}) {
            uint8_t id = 0;
            if (!i2c::read(bus, candidate, kRegId, &id, 1) || !knownId(id)) continue;
            address = candidate;
            chipId = id;
            if (!i2c::write(bus, address, kRegReset, 0xB6)) continue;
            delay(5);  // 2 ms start-up, plus the copy of the calibration
            uint8_t raw[24];
            if (!i2c::read(bus, address, kRegCalibration, raw, sizeof(raw))) continue;
            calibration = bmp280::parseCalibration(raw);
            if (!bmp280::plausible(calibration)) continue;
            if (!i2c::write(bus, address, kRegConfig, 0x00) || !start()) continue;
            found = true;
            return true;
        }
        return false;
    }

    // True when there is news for the vario: a fresh sample, or the sensor lost.
    bool poll() {
        uint32_t now = millis();
        if (!found) {
            if (now - lastTryMs >= kRetryMs) initialize();
            return false;
        }
        if (now - startedMs < kMinSampleMs) return false;

        uint8_t status = 0;
        if (!i2c::read(bus, address, kRegStatus, &status, 1)) return lose();
        if (status & 0x08) {  // still measuring
            return now - startedMs > kMaxSampleMs ? lose() : false;
        }
        uint8_t d[6];
        if (!i2c::read(bus, address, kRegData, d, sizeof(d))) return lose();
        int32_t rawP = (int32_t(d[0]) << 12) | (int32_t(d[1]) << 4) | (d[2] >> 4);
        int32_t rawT = (int32_t(d[3]) << 12) | (int32_t(d[4]) << 4) | (d[5] >> 4);
        reading = bmp280::compensate(calibration, rawT, rawP);
        if (!reading.ok || !start()) return lose();
        haveReading = true;
        return true;
    }

    bool readPressure(float& pressure) override {
        if (!isHealthy()) return false;
        pressure = reading.hPa;
        return true;
    }
    bool readTemperature(float& temperature) override {
        if (!isHealthy()) return false;
        temperature = reading.celsius;
        return true;
    }
    float calculateAltitude(float pressure, float seaLevelPressure = 1013.25f) override {
        return 44330.0f * (1.0f - std::pow(pressure / seaLevelPressure, 1.0f / 5.255f));
    }
    bool isHealthy() override { return found && haveReading; }

    bool isFound() const { return found; }
    uint8_t getAddress() const { return address; }
    bool isBme280() const { return chipId == 0x60; }

private:
    static constexpr uint8_t kRegCalibration = 0x88;
    static constexpr uint8_t kRegId = 0xD0;
    static constexpr uint8_t kRegReset = 0xE0;
    static constexpr uint8_t kRegStatus = 0xF3;
    static constexpr uint8_t kRegControl = 0xF4;
    static constexpr uint8_t kRegConfig = 0xF5;
    static constexpr uint8_t kRegData = 0xF7;
    // Temperature x2, pressure x16, one measurement and then sleep.
    static constexpr uint8_t kMeasureOnce = (2 << 5) | (5 << 2) | 1;
    static constexpr uint32_t kMinSampleMs = 36;
    static constexpr uint32_t kMaxSampleMs = 200;
    static constexpr uint32_t kRetryMs = 2000;

    // 0x56 and 0x57 are early BMP280 samples, 0x60 is the BME280.
    static bool knownId(uint8_t id) { return (id >= 0x56 && id <= 0x58) || id == 0x60; }

    bool start() {
        startedMs = millis();
        return i2c::write(bus, address, kRegControl, kMeasureOnce);
    }
    bool lose() {
        found = false;
        haveReading = false;
        lastTryMs = millis();
        return true;
    }

    TwoWire& bus;
    bmp280::Calibration calibration;
    bmp280::Reading reading;
    uint8_t address = 0;
    uint8_t chipId = 0;
    bool found = false;
    bool haveReading = false;
    uint32_t startedMs = 0;
    uint32_t lastTryMs = 0;
};
