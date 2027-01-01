#pragma once

#include "Data/Types.h"
#include <TinyGPSPlus.h>

// Turns what TinyGPSPlus has parsed into GPSData. Kept apart from the serial
// port so it can be tested on the host with recorded sentences.
inline GPSData gpsDataFrom(TinyGPSPlus& nmea, uint32_t maxAgeMs = 3000) {
    GPSData out;
    out.satellites = static_cast<uint8_t>(nmea.satellites.value());
    if (nmea.hdop.isValid() && nmea.hdop.value() > 0) out.hdop = static_cast<float>(nmea.hdop.hdop());
    // The library keeps the last position for ever; an old one is not a fix.
    out.hasValidFix = nmea.location.isValid() && nmea.location.age() < maxAgeMs;
    if (nmea.location.isValid()) {
        out.latitude = nmea.location.lat();
        out.longitude = nmea.location.lng();
    }
    if (nmea.altitude.isValid()) out.altitude = static_cast<float>(nmea.altitude.meters());
    if (out.hasValidFix) {
        out.speed = static_cast<float>(nmea.speed.mps());
        out.heading = static_cast<float>(nmea.course.deg());
    }
    if (nmea.time.isValid()) {
        out.timestamp = ((nmea.time.hour() * 60u + nmea.time.minute()) * 60u + nmea.time.second()) * 1000u +
                        nmea.time.centisecond() * 10u;
    }
    // Before the receiver knows the date it sends an empty one, parsed as day 0.
    if (out.hasValidFix && nmea.date.isValid() && nmea.date.day() > 0 && nmea.date.month() > 0) {
        out.year = nmea.date.year();
        out.month = nmea.date.month();
        out.day = nmea.date.day();
    }
    return out;
}
