#pragma once

#include "IGPS.h"
#include "NmeaFix.h"
#include <Arduino.h>

// Any GPS module that sends NMEA sentences over a serial port, such as the NEO-6M.
class NmeaGps : public IGPS {
public:
    NmeaGps(HardwareSerial& port, int rxPin, int txPin, uint32_t baud)
        : port(port), rxPin(rxPin), txPin(txPin), baud(baud) {}

    bool initialize() override {
        // Room for a second of sentences, so a slow card write loses none.
        port.setRxBufferSize(1024);
        port.begin(baud, SERIAL_8N1, rxPin, txPin);
        return true;
    }

    // True while the module is talking, with or without a fix.
    bool update() override {
        while (port.available() > 0) nmea.encode(static_cast<char>(port.read()));
        // Count whole, correct sentences: a loose wire also delivers bytes.
        if (nmea.passedChecksum() != sentences) {
            sentences = nmea.passedChecksum();
            lastSentenceMs = millis();
        }
        return sentences > 0 && millis() - lastSentenceMs < kSilentMs;
    }

    bool hasValidFix() override { return getCurrentPosition().hasValidFix; }
    GPSData getCurrentPosition() override { return gpsDataFrom(nmea); }
    uint8_t getSatelliteCount() override { return getCurrentPosition().satellites; }
    float getHDOP() override { return getCurrentPosition().hdop; }

    // Bytes seen at all: some bytes but no sentences means the wrong baud rate.
    uint32_t bytesReceived() const { return nmea.charsProcessed(); }

private:
    static constexpr uint32_t kSilentMs = 3000;

    HardwareSerial& port;
    int rxPin, txPin;
    uint32_t baud;
    TinyGPSPlus nmea;
    uint32_t sentences = 0;
    uint32_t lastSentenceMs = 0;
};
