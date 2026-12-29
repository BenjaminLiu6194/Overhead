#pragma once
#include <stdint.h>

// HOME  |  Edit only on your computer. Upload again after changing this file.
// true = simulated flights, no Wi-Fi. false = live positions from https://adsb.fi/
constexpr bool DEMO = true;
constexpr char WIFI_NAME[] = "YOUR_2.4_GHZ_NETWORK";
constexpr char WIFI_PASS[] = "YOUR_WIFI_PASSWORD";
// Example near San Jose airport. Latitude first. West longitudes are negative.
constexpr double CENTER_LAT = 37.36;
constexpr double CENTER_LON = -121.93;
constexpr char LOCAL_TZ[] = "PST8PDT,M3.2.0,M11.1.0"; // Pacific, automatic DST
// US Eastern time: "EST5EDT,M3.2.0,M11.1.0"
// Round the network query to a 0.1-degree grid. Distances on the Dial always
// use the exact center above. Set false to send the center to 4 decimal places.
constexpr bool COARSE_QUERY = true;

// FLIGHT CARDS  |  Look up only the selected airline callsign on ADSBDB.
// The returned airports describe a likely route. Actual diversions may differ.
constexpr bool LOOK_UP_ROUTES = true;
constexpr uint32_t ROUTE_CACHE_MINUTES = 60; // in RAM, last 12 selections
constexpr uint32_t ROUTE_DELAY_MS = 450;    // skip flights while spinning the ring

// POWER  |  Change to 15 for a quick test, then restore 60 * 60 for one hour.
constexpr uint32_t IDLE_SECONDS = 60 * 60; // 0 disables automatic standby
constexpr uint32_t HOLD_MS = 2000;        // hold physical button, 0 disables
constexpr bool TAP_TO_WAKE = true;       // a physical click always wakes
constexpr bool TURN_EXTENDS_TIME = true; // ring only counts while already awake
constexpr bool LIGHT_SLEEP = true;       // save CPU power after Wi-Fi stops
constexpr bool KEEP_USB_ONLINE = true;   // poll touch while connected to a USB host
constexpr uint8_t SCREEN_LEVEL = 185;    // 1 to 255

// RADAR  |  The range is the distance from home to the outer ring.
constexpr int RADAR_RADIUS_PX = 116;   // 100 to 117 on the 240 px display
constexpr int START_RANGE_NM = 10;     // 2, 5, 10, 15 or 25 nautical miles
constexpr bool SHOW_NORTH = true;
constexpr bool SHOW_NEAREST = true;
constexpr bool SHOW_COUNT = true;
constexpr bool SHOW_SWEEP = true;
constexpr float NEAR_NM = 1.0f;        // pass history threshold
constexpr int DIAL_SIGN = 1;           // -1 reverses the zoom direction
constexpr int CLICKS = 4;              // encoder pulses per notch
constexpr int ROTATION = 0;            // 2 for upside down mounting
// Optional M5Stack RGB Unit U003 on PORT.B requires Adafruit NeoPixel.
#define USE_BEACON 0

static_assert(CENTER_LAT >= -90 && CENTER_LAT <= 90, "Check latitude");
static_assert(CENTER_LON >= -180 && CENTER_LON <= 180, "Check longitude");
static_assert(RADAR_RADIUS_PX >= 100 && RADAR_RADIUS_PX <= 117, "Use a 100 to 117 px radius");
static_assert(IDLE_SECONDS <= 2147483, "Use an idle interval shorter than 25 days");
static_assert(CLICKS > 0 && (DIAL_SIGN == 1 || DIAL_SIGN == -1), "Check encoder settings");
static_assert(SCREEN_LEVEL > 0, "Set a visible screen brightness");
