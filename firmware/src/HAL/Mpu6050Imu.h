#pragma once

#include "I2cRegisters.h"
#include "IIMU.h"
#include <cmath>

// MPU-6050 (GY-521) on I2C at 0x68 or 0x69. Gives acceleration, turn rate, and
// pitch and roll from both together. It has no compass, so yaw stays 0.
// Nothing in the vario depends on it yet.
class Mpu6050Imu : public IIMU {
public:
    explicit Mpu6050Imu(TwoWire& bus) : bus(bus) {}

    bool initialize() override {
        found = false;
        lastTryMs = millis();
        for (uint8_t candidate : {0x68, 0x69}) {
            address = candidate;
            if (!i2c::read(bus, address, 0x75, &chipId, 1)) continue;
            bool ok = i2c::write(bus, address, 0x6B, 0x01)      // wake up, gyro clock
                      && i2c::write(bus, address, 0x1A, 0x03)   // 44 Hz low-pass
                      && i2c::write(bus, address, 0x1B, 0x08)   // +-500 deg/s
                      && i2c::write(bus, address, 0x1C, 0x08);  // +-4 g
            if (!ok) continue;
            found = true;
            settled = false;
            return true;
        }
        return false;
    }

    // Finds the gyro's zero; the device must lie still for about 0.3 s. Returns
    // false, and changes nothing, if it was moving.
    bool calibrate() override {
        constexpr int kCount = 100;
        Vector3 sum, low, high;
        for (int i = 0; i < kCount; i++) {
            Vector3 a, g;
            if (!sample(a, g)) return false;
            if (i == 0) low = high = g;
            low = {std::fmin(low.x, g.x), std::fmin(low.y, g.y), std::fmin(low.z, g.z)};
            high = {std::fmax(high.x, g.x), std::fmax(high.y, g.y), std::fmax(high.z, g.z)};
            sum = {sum.x + g.x, sum.y + g.y, sum.z + g.z};
            delay(3);
        }
        constexpr float kStill = 0.09f;  // rad/s peak to peak, about 5 deg/s
        if (high.x - low.x > kStill || high.y - low.y > kStill || high.z - low.z > kStill) return false;
        zero = {sum.x / kCount, sum.y / kCount, sum.z / kCount};
        calibrated = true;
        return true;
    }

    bool readAcceleration(Vector3& accel) override {
        accel = attitude.acceleration;
        return found;
    }
    bool readGyroscope(Vector3& gyro) override {
        gyro = attitude.angularVelocity;
        return found;
    }
    bool readMagnetometer(Vector3&) override { return false; }

    AttitudeData getAttitude() override {
        uint32_t now = millis();
        if (!found) {
            if (now - lastTryMs >= kRetryMs) initialize();
            return AttitudeData{};
        }
        if (settled && now - lastSampleMs < kPeriodMs) return attitude;

        Vector3 a, g;
        if (!sample(a, g)) {
            found = false;
            lastTryMs = now;
            return AttitudeData{};
        }
        g = {g.x - zero.x, g.y - zero.y, g.z - zero.z};
        constexpr float kDeg = 57.29578f;
        float roll = std::atan2(a.y, a.z) * kDeg;
        float pitch = std::atan2(-a.x, std::sqrt(a.y * a.y + a.z * a.z)) * kDeg;
        float dt = (now - lastSampleMs) / 1000.0f;
        if (!settled || dt > 0.5f) {
            attitude.roll = roll;
            attitude.pitch = pitch;
        } else {
            // Trust the gyro over moments and gravity over seconds.
            constexpr float kGyro = 0.98f;
            attitude.roll = blend(attitude.roll + g.x * kDeg * dt, roll, kGyro);
            attitude.pitch = kGyro * (attitude.pitch + g.y * kDeg * dt) + (1 - kGyro) * pitch;
        }
        attitude.acceleration = a;
        attitude.angularVelocity = g;
        attitude.isCalibrated = calibrated;
        settled = true;
        lastSampleMs = now;
        return attitude;
    }

    bool isCalibrated() override { return calibrated; }
    bool isFound() const { return found; }
    uint8_t getAddress() const { return address; }
    // 0x68 for a real MPU-6050; other values are clones or relatives.
    uint8_t getChipId() const { return chipId; }

private:
    static constexpr uint32_t kPeriodMs = 10;
    static constexpr uint32_t kRetryMs = 2000;

    // Roll wraps at +-180, so blend along the short way round.
    static float blend(float gyroAngle, float gravityAngle, float weight) {
        float diff = std::remainder(gravityAngle - gyroAngle, 360.0f);
        return std::remainder(gyroAngle + (1 - weight) * diff, 360.0f);
    }

    bool sample(Vector3& accel, Vector3& gyro) {
        uint8_t d[14];
        if (!i2c::read(bus, address, 0x3B, d, sizeof(d))) return false;
        auto v = [&d](int i) { return static_cast<float>(static_cast<int16_t>((d[i] << 8) | d[i + 1])); };
        constexpr float kAccel = 9.80665f / 8192.0f;       // m/s^2 per count
        constexpr float kGyro = 0.017453293f / 65.5f;      // rad/s per count
        accel = {v(0) * kAccel, v(2) * kAccel, v(4) * kAccel};
        gyro = {v(8) * kGyro, v(10) * kGyro, v(12) * kGyro};
        return true;
    }

    TwoWire& bus;
    uint8_t address = 0x68;
    uint8_t chipId = 0;
    bool found = false;
    bool calibrated = false;
    bool settled = false;
    Vector3 zero;
    AttitudeData attitude;
    uint32_t lastSampleMs = 0;
    uint32_t lastTryMs = 0;
};
