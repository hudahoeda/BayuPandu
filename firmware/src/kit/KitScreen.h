#pragma once

#include <clib/u8g2.h>
#include <cstdint>

// The 128x64 OLED pages. Drawing uses u8g2's C interface so the same code can be
// rendered on a PC.
namespace kit {

enum class Page : uint8_t { Flight, Gps, Check };
constexpr int kPageCount = 3;

enum class Card : uint8_t { Missing, Ready, Recording, Failed };

struct View {
    bool baroOk = false;
    float climb = 0.0f;       // m/s
    float altitude = 0.0f;    // m, standard pressure
    float height = 0.0f;      // m above the point where ENTER was last pressed
    float celsius = 0.0f;
    bool muted = false;

    bool gpsTalking = false;
    bool gpsFix = false;
    int satellites = 0;
    double latitude = 0.0, longitude = 0.0;
    float gpsAltitude = 0.0f;
    float speedKmh = 0.0f;
    bool hasTime = false;
    int hour = 0, minute = 0, second = 0;  // UTC

    bool imuOk = false;
    float pitch = 0.0f, roll = 0.0f;
    Card card = Card::Missing;
    uint32_t recordingSeconds = 0;
};

void draw(u8g2_t* g, Page page, const View& v);

}  // namespace kit
