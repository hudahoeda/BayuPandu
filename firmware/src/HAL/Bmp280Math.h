#pragma once

#include <cstdint>

// BMP280 compensation, kept free of I/O so it can be tested on the host against
// the worked example in Bosch's datasheet. The BME280 uses the same registers.
namespace bmp280 {

struct Calibration {
    uint16_t t1 = 0;
    int16_t t2 = 0, t3 = 0;
    uint16_t p1 = 0;
    int16_t p2 = 0, p3 = 0, p4 = 0, p5 = 0, p6 = 0, p7 = 0, p8 = 0, p9 = 0;
};

// The 24 calibration bytes from register 0x88, low byte first.
inline Calibration parseCalibration(const uint8_t* b) {
    auto u = [b](int i) { return static_cast<uint16_t>(b[i] | (b[i + 1] << 8)); };
    auto s = [u](int i) { return static_cast<int16_t>(u(i)); };
    Calibration c;
    c.t1 = u(0);
    c.t2 = s(2);
    c.t3 = s(4);
    c.p1 = u(6);
    c.p2 = s(8);
    c.p3 = s(10);
    c.p4 = s(12);
    c.p5 = s(14);
    c.p6 = s(16);
    c.p7 = s(18);
    c.p8 = s(20);
    c.p9 = s(22);
    return c;
}

// A chip that is absent or half connected reads as all zeros or all ones.
inline bool plausible(const Calibration& c) {
    return c.t1 != 0 && c.t1 != 0xFFFF && c.p1 != 0 && c.p1 != 0xFFFF;
}

struct Reading {
    float celsius = 0.0f;
    float hPa = 0.0f;
    bool ok = false;
};

// Raw 20-bit readings to degrees and hPa, after the datasheet's double formula.
inline Reading compensate(const Calibration& c, int32_t rawT, int32_t rawP) {
    Reading out;
    double a = (rawT / 16384.0 - c.t1 / 1024.0) * c.t2;
    double b = rawT / 131072.0 - c.t1 / 8192.0;
    double fine = a + b * b * c.t3;
    out.celsius = static_cast<float>(fine / 5120.0);

    double v1 = fine / 2.0 - 64000.0;
    double v2 = v1 * v1 * c.p6 / 32768.0;
    v2 += v1 * c.p5 * 2.0;
    v2 = v2 / 4.0 + c.p4 * 65536.0;
    v1 = (c.p3 * v1 * v1 / 524288.0 + c.p2 * v1) / 524288.0;
    v1 = (1.0 + v1 / 32768.0) * c.p1;
    if (v1 == 0.0) return out;
    double p = 1048576.0 - rawP;
    p = (p - v2 / 4096.0) * 6250.0 / v1;
    v1 = c.p9 * p * p / 2147483648.0;
    v2 = p * c.p8 / 32768.0;
    p += (v1 + v2 + c.p7) / 16.0;
    out.hPa = static_cast<float>(p / 100.0);
    // The sensor's own range; anything else is a wiring fault, not weather.
    out.ok = out.hPa >= 300.0f && out.hPa <= 1100.0f;
    return out;
}

}  // namespace bmp280
