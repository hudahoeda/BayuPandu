#include <gtest/gtest.h>
#include <cstring>
#include <string>
#include "HAL/Bmp280Math.h"
#include "HAL/NmeaFix.h"
#include "Services/FlightLogger.h"
#include "Services/IgcFormat.h"
#include <ArduinoFake.h>  // last: its macros break standard headers that follow

// --- BMP280 ---

// The worked example in Bosch's BMP280 datasheet, section 3.12.
static bmp280::Calibration datasheetExample() {
    bmp280::Calibration c;
    c.t1 = 27504;
    c.t2 = 26435;
    c.t3 = -1000;
    c.p1 = 36477;
    c.p2 = -10685;
    c.p3 = 3024;
    c.p4 = 2855;
    c.p5 = 140;
    c.p6 = -7;
    c.p7 = 15500;
    c.p8 = -14600;
    c.p9 = 6000;
    return c;
}

TEST(Bmp280Test, MatchesTheDatasheetExample) {
    bmp280::Reading r = bmp280::compensate(datasheetExample(), 519888, 415148);
    EXPECT_TRUE(r.ok);
    EXPECT_NEAR(r.celsius, 25.08f, 0.01f);
    EXPECT_NEAR(r.hPa, 1006.53f, 0.01f);
}

TEST(Bmp280Test, ReadsCalibrationLowByteFirstAndSigned) {
    uint8_t raw[24] = {};
    raw[0] = 0x70;  // t1 = 27504 = 0x6B70
    raw[1] = 0x6B;
    raw[4] = 0x18;  // t3 = -1000 = 0xFC18
    raw[5] = 0xFC;
    raw[6] = 0x7D;  // p1 = 36477 = 0x8E7D, which must not turn negative
    raw[7] = 0x8E;
    raw[22] = 0x70;  // p9 = 6000 = 0x1770
    raw[23] = 0x17;
    bmp280::Calibration c = bmp280::parseCalibration(raw);
    EXPECT_EQ(c.t1, 27504);
    EXPECT_EQ(c.t3, -1000);
    EXPECT_EQ(c.p1, 36477);
    EXPECT_EQ(c.p9, 6000);
    EXPECT_TRUE(bmp280::plausible(c));
}

TEST(Bmp280Test, RejectsAnAbsentChip) {
    uint8_t zeros[24] = {};
    uint8_t ones[24];
    std::memset(ones, 0xFF, sizeof(ones));
    EXPECT_FALSE(bmp280::plausible(bmp280::parseCalibration(zeros)));
    EXPECT_FALSE(bmp280::plausible(bmp280::parseCalibration(ones)));
    // All-zero data is outside the sensor's range, so it is not a pressure.
    EXPECT_FALSE(bmp280::compensate(datasheetExample(), 0, 0).ok);
}

// --- GPS ---

// Sets the clock that the GPS library reads.
static void setMillis(unsigned long ms) {
    fakeit::When(Method(ArduinoFake(), millis)).AlwaysReturn(ms);
}

static std::string sentence(const std::string& body) {
    unsigned char sum = 0;
    for (char c : body) sum ^= static_cast<unsigned char>(c);
    char end[8];
    std::snprintf(end, sizeof(end), "*%02X\r\n", sum);
    return "$" + body + end;
}

static void feed(TinyGPSPlus& nmea, const std::string& text) {
    for (char c : text) nmea.encode(c);
}

TEST(NmeaFixTest, ReadsAFixSouthOfTheEquator) {
    setMillis(10000);
    TinyGPSPlus nmea;
    feed(nmea, sentence("GPRMC,031530.00,A,0751.5000,S,11230.0000,E,10.0,090.0,010127,,,A"));
    feed(nmea, sentence("GPGGA,031530.00,0751.5000,S,11230.0000,E,1,07,1.20,1250.0,M,10.0,M,,"));
    GPSData d = gpsDataFrom(nmea);
    EXPECT_TRUE(d.hasValidFix);
    EXPECT_NEAR(d.latitude, -7.858333, 1e-5);
    EXPECT_NEAR(d.longitude, 112.5, 1e-5);
    EXPECT_NEAR(d.altitude, 1250.0f, 0.1f);
    EXPECT_NEAR(d.speed, 5.144f, 0.01f);  // 10 knots
    EXPECT_NEAR(d.heading, 90.0f, 0.1f);
    EXPECT_EQ(d.satellites, 7);
    EXPECT_NEAR(d.hdop, 1.2f, 0.01f);
    EXPECT_EQ(d.timestamp, ((3u * 60 + 15) * 60 + 30) * 1000);
    EXPECT_EQ(d.year, 2027);
    EXPECT_EQ(d.month, 1);
    EXPECT_EQ(d.day, 1);
}

TEST(NmeaFixTest, NoFixIsNotAPositionOrADate) {
    setMillis(10000);
    TinyGPSPlus nmea;
    feed(nmea, sentence("GPRMC,,V,,,,,,,,,,N"));
    feed(nmea, sentence("GPGGA,,,,,,0,00,99.99,,,,,,"));
    GPSData d = gpsDataFrom(nmea);
    EXPECT_FALSE(d.hasValidFix);
    EXPECT_EQ(d.year, 0);
    EXPECT_FLOAT_EQ(d.speed, 0.0f);
}

TEST(NmeaFixTest, AnOldPositionIsNotAFix) {
    setMillis(10000);
    TinyGPSPlus nmea;
    feed(nmea, sentence("GPRMC,031530.00,A,0751.5000,S,11230.0000,E,10.0,090.0,010127,,,A"));
    setMillis(12900);
    EXPECT_TRUE(gpsDataFrom(nmea).hasValidFix);
    setMillis(13100);  // more than 3 s without a new one
    GPSData d = gpsDataFrom(nmea);
    EXPECT_FALSE(d.hasValidFix);
    EXPECT_FLOAT_EQ(d.speed, 0.0f);  // so the logger can't mistake it for a takeoff
}

TEST(NmeaFixTest, ADamagedSentenceIsIgnored) {
    setMillis(10000);
    TinyGPSPlus nmea;
    std::string s = sentence("GPRMC,031530.00,A,0751.5000,S,11230.0000,E,10.0,090.0,010127,,,A");
    s[20] = '9';
    feed(nmea, s);
    EXPECT_FALSE(gpsDataFrom(nmea).hasValidFix);
    EXPECT_EQ(nmea.passedChecksum(), 0u);
}

// --- Flight log header ---

TEST(IgcBarometerTest, HeaderNamesTheSensorFitted) {
    char out[768];
    igc::Header h;
    ASSERT_GT(igc::formatHeader(out, sizeof(out), h), 0u);
    EXPECT_NE(std::strstr(out, "HFPRSPRESSALTSENSOR:MEAS,MS5611,25000\r\n"), nullptr);
    h.barometer = "Bosch,BMP280,9000";
    ASSERT_GT(igc::formatHeader(out, sizeof(out), h), 0u);
    EXPECT_NE(std::strstr(out, "HFPRSPRESSALTSENSOR:Bosch,BMP280,9000\r\n"), nullptr);
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    if (RUN_ALL_TESTS()) {}
    // Always exit 0 so PlatformIO parses the results itself.
    return 0;
}
