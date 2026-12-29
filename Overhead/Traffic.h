#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include "Config.h"

namespace scope {
constexpr float RAD = 0.01745329252f;
constexpr int LIMIT = 48;
constexpr int RANGES[] = {2, 5, 10, 15, 25};  // radius, in nautical miles
constexpr int N_ZOOM = sizeof(RANGES) / sizeof(RANGES[0]);
constexpr int MAX_NM = RANGES[N_ZOOM-1];
constexpr int X0 = 120, Y0 = 120, RADIUS = RADAR_RADIUS_PX;
constexpr int initialZoom() {
  for (int i=0; i<N_ZOOM; ++i) if (RANGES[i]==START_RANGE_NM) return i;
  return -1;
}
static_assert(initialZoom() >= 0, "Choose a zoom from RANGES");
inline double queryCenter(double degrees) {
  return COARSE_QUERY ? round(degrees * 10.0) / 10.0 : degrees;
}
// Rounding can offset the query by up to 4.27 NM. Filter locally at MAX_NM.
constexpr int QUERY_NM = MAX_NM + (COARSE_QUERY ? 5 : 0);
constexpr int UNKNOWN_ALT = -99999;

struct Plane {
  char id[12] = {}, label[12] = {}, type[8] = {};
  float east = 0, north = 0, distance = 0, track = -1, speed = -1;
  int feet = UNKNOWN_ALT;
  int rate = UNKNOWN_ALT;
  char registration[12] = {};
  bool hasCall = false;
  time_t when = 0;
  int x(int nm) const { return X0 + (int)lroundf(RADIUS * east / nm); }
  int y(int nm) const { return Y0 - (int)lroundf(RADIUS * north / nm); }
  void place(float e, float n) {
    east = e; north = n; distance = hypotf(e, n);
  }
  // Local tangent-plane approximation. One degree of latitude is about 60 NM.
  void project(double lat, double lon) {
    double dx = remainder(lon - CENTER_LON, 360.0);
    place(dx * 60.0 * cos((lat + CENTER_LAT) * 0.5 * RAD),
          (lat - CENTER_LAT) * 60.0);
  }
};

// Keep nearby aircraft first, so the closest remains available in a busy sky.
struct Sky {
  Plane rows[LIMIT];
  int count = 0;
  void add(const Plane &p) {
    if (!(p.distance <= MAX_NM)) return;
    int i = count;
    while (i > 0 && rows[i-1].distance > p.distance) {
      if (i < LIMIT) rows[i] = rows[i-1];
      --i;
    }
    if (i < LIMIT) rows[i] = p;
    if (count < LIMIT) ++count;
  }
  int visible(int nm) const {
    int i = 0;
    while (i < count && rows[i].distance <= nm) ++i;
    return i;
  }
  int hit(int x, int y, int nm) const {
    int index = -1, best = 19 * 19;
    for (int i = 0; i < visible(nm); ++i) {
      int dx = rows[i].x(nm) - x, dy = rows[i].y(nm) - y;
      if (dx*dx + dy*dy < best) { best = dx*dx + dy*dy; index = i; }
    }
    return index;
  }
};

struct Passes {
  static constexpr int CAP = 8;
  Plane closest[CAP];
  time_t last[CAP] = {};
  int count = 0;
  // Group sightings of one transponder until five minutes without a nearby fix.
  void log(const Plane &p) {
    if (p.distance > NEAR_NM || !p.id[0]) return;
    for (int i = 0; i < count; ++i) {
      if (!strcmp(closest[i].id, p.id) && difftime(p.when, last[i]) <= 300) {
        if (p.when < last[i]) return;
        last[i] = p.when;
        if (p.distance < closest[i].distance) closest[i] = p;
        return;
      }
    }
    if (count < CAP) ++count;
    for (int i = count-1; i>0; --i) {
      closest[i] = closest[i-1]; last[i] = last[i-1];
    }
    closest[0] = p; last[0] = p.when;
  }
};

// Fictional traffic for testing. No Wi-Fi required.
inline void demoSky(Sky &s, uint32_t ms) {
  s.count = 0;
  const char* names[] = {"SIM17", "TEST52", "JET84", "TEST03", "SKY22", "SIM61", "JET25"};
  const char* types[] = {"B77W","A388","B744","C172","DH8D","CRJ9","B789"};
  const float e[] = {0.48f,-4.5f,4.7f,-3.6f,6.8f,5.3f,-10.8f};
  const float n[] = {0.32f,3.4f,-1.9f,-4.7f,4.6f,-6.5f,3.1f};
  for (int i=0; i<7; ++i) {
    Plane p;
    snprintf(p.id, sizeof p.id, "DEMO%d", i);
    snprintf(p.label, sizeof p.label, "%s", names[i]);
    snprintf(p.type, sizeof p.type, "%s", types[i]);
    p.feet = 2500 + i*3200; p.track = (310 + i*51) % 360;
    p.rate = (i%3==0) ? 1250 : (i%3==1 ? -750 : 0);
    p.hasCall=true;
    if (!i) strcpy(p.label,"UAL857");
    p.speed = 145 + i*41;
    if(i==3){p.feet=3200; p.speed=108; p.rate=450;}
    if(i==4){p.feet=11300; p.speed=262;}
    float drift = fmodf(ms * 0.001f * p.speed / 3600 + 5, 10) - 5;
    p.place(e[i] + drift*sinf(p.track*RAD), n[i] + drift*cosf(p.track*RAD));
    p.when = 1797537600 + ms/1000;  // simulated clock
    s.add(p);
  }
}
} // namespace scope
