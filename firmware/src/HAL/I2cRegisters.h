#pragma once

#include <Arduino.h>
#include <Wire.h>

// Register reads and writes shared by the I2C sensor drivers. Each returns false
// when the chip does not answer.
namespace i2c {

inline bool present(TwoWire& bus, uint8_t address) {
    bus.beginTransmission(address);
    return bus.endTransmission() == 0;
}

inline bool write(TwoWire& bus, uint8_t address, uint8_t reg, uint8_t value) {
    bus.beginTransmission(address);
    bus.write(reg);
    bus.write(value);
    return bus.endTransmission() == 0;
}

inline bool read(TwoWire& bus, uint8_t address, uint8_t reg, uint8_t* out, uint8_t count) {
    bus.beginTransmission(address);
    bus.write(reg);
    if (bus.endTransmission(false) != 0) return false;
    if (bus.requestFrom(address, count) != count) return false;
    for (uint8_t i = 0; i < count; i++) out[i] = bus.read();
    return true;
}

}  // namespace i2c
