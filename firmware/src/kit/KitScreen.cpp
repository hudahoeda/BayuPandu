#include "KitScreen.h"

#include <cstdio>

namespace kit {
namespace {

void textRight(u8g2_t* g, int right, int y, const char* s) {
    u8g2_DrawStr(g, right - u8g2_GetStrWidth(g, s), y, s);
}

void row(u8g2_t* g, int y, const char* key, const char* value) {
    u8g2_DrawStr(g, 0, y, key);
    textRight(g, 128, y, value);
}

const char* cardText(const View& v, char* buf, size_t size) {
    switch (v.card) {
        case Card::Missing: return "NO CARD";
        case Card::Ready: return "READY";
        case Card::Failed: return "WRITE FAILED";
        case Card::Recording:
            snprintf(buf, size, "REC %lu:%02lu", static_cast<unsigned long>(v.recordingSeconds / 60),
                     static_cast<unsigned long>(v.recordingSeconds % 60));
            return buf;
    }
    return "";
}

void drawFlight(u8g2_t* g, const View& v) {
    char b[32];
    u8g2_SetFont(g, u8g2_font_6x10_tf);
    if (!v.gpsTalking) snprintf(b, sizeof(b), "NO GPS");
    else if (!v.gpsFix) snprintf(b, sizeof(b), "NO FIX");
    else snprintf(b, sizeof(b), "GPS %d", v.satellites);
    u8g2_DrawStr(g, 0, 8, b);
    if (v.muted) u8g2_DrawStr(g, 104, 32, "MUTE");
    textRight(g, 128, 8, cardText(v, b, sizeof(b)));

    // Without the barometer there is no climb to show; 0.0 would look like level flight.
    if (v.baroOk) {
        float shown = v.climb > -0.05f && v.climb < 0.05f ? 0.0f : v.climb;  // no "-0.0"
        snprintf(b, sizeof(b), "%+.1f", shown);
        if (shown == 0.0f) snprintf(b, sizeof(b), "0.0");
    } else {
        snprintf(b, sizeof(b), "--.-");
    }
    u8g2_SetFont(g, u8g2_font_logisoso28_tn);
    textRight(g, 100, 44, b);
    u8g2_SetFont(g, u8g2_font_6x10_tf);
    u8g2_DrawStr(g, 106, 44, "m/s");

    if (!v.baroOk) {
        u8g2_SetFont(g, u8g2_font_7x13B_tf);
        u8g2_DrawStr(g, 0, 62, "NO BAROMETER");
        return;
    }
    u8g2_SetFont(g, u8g2_font_7x13B_tf);
    snprintf(b, sizeof(b), "%.0fm", v.altitude);
    u8g2_DrawStr(g, 0, 62, b);
    snprintf(b, sizeof(b), "%+.1fm", v.height);
    textRight(g, 128, 62, b);
}

void drawGps(u8g2_t* g, const View& v) {
    char b[32];
    u8g2_SetFont(g, u8g2_font_6x10_tf);
    if (!v.gpsTalking) {
        row(g, 8, "GPS", "NO DATA");
        u8g2_DrawStr(g, 0, 28, "Check power, and that");
        u8g2_DrawStr(g, 0, 40, "GPS TX goes to RX2");
        return;
    }
    snprintf(b, sizeof(b), "%s  %d SAT", v.gpsFix ? "FIX" : "NO FIX", v.satellites);
    row(g, 8, "GPS", b);
    if (v.hasTime) snprintf(b, sizeof(b), "%02d:%02d:%02d", v.hour, v.minute, v.second);
    else snprintf(b, sizeof(b), "--:--:--");
    row(g, 20, "UTC", b);
    if (!v.gpsFix) {
        u8g2_DrawStr(g, 0, 40, "First fix needs open");
        u8g2_DrawStr(g, 0, 52, "sky and some minutes");
        return;
    }
    snprintf(b, sizeof(b), "%.5f", v.latitude);
    row(g, 31, "LAT", b);
    snprintf(b, sizeof(b), "%.5f", v.longitude);
    row(g, 42, "LON", b);
    snprintf(b, sizeof(b), "%.0f m", v.gpsAltitude);
    row(g, 53, "ALT", b);
    snprintf(b, sizeof(b), "%.0f km/h", v.speedKmh);
    row(g, 64, "SPEED", b);
}

void drawCheck(u8g2_t* g, const View& v) {
    char b[32];
    u8g2_SetFont(g, u8g2_font_6x10_tf);
    if (v.baroOk) snprintf(b, sizeof(b), "OK %.1f C", v.celsius);
    else snprintf(b, sizeof(b), "MISSING");
    row(g, 10, "BAROMETER", b);
    row(g, 23, "GPS", !v.gpsTalking ? "NO DATA" : v.gpsFix ? "FIX" : "NO FIX");
    row(g, 36, "MOTION", v.imuOk ? "OK" : "MISSING");
    row(g, 49, "CARD", cardText(v, b, sizeof(b)));
    if (v.imuOk) {
        snprintf(b, sizeof(b), "PITCH %.0f", v.pitch);
        u8g2_DrawStr(g, 0, 62, b);
        snprintf(b, sizeof(b), "ROLL %.0f", v.roll);
        textRight(g, 128, 62, b);
    }
}

}  // namespace

void draw(u8g2_t* g, Page page, const View& v) {
    u8g2_ClearBuffer(g);
    switch (page) {
        case Page::Flight: drawFlight(g, v); break;
        case Page::Gps: drawGps(g, v); break;
        case Page::Check: drawCheck(g, v); break;
    }
}

}  // namespace kit
