#pragma once
#include "Traffic.h"
#include <cJSON.h>
#include <cstdlib>
#include <cctype>

namespace scope {
inline const cJSON* field(const cJSON* o, const char* key) {
  return cJSON_GetObjectItemCaseSensitive(o, key);
}
inline double number(const cJSON* o, const char* key, double missing = -1) {
  const cJSON* v = field(o,key);
  return cJSON_IsNumber(v) && std::isfinite(v->valuedouble) ? v->valuedouble : missing;
}
template<size_t N>
inline void copyField(char (&out)[N], const cJSON* o, const char* key) {
  const cJSON* v = field(o,key);
  if (!cJSON_IsString(v)) return;
  const char* s = v->valuestring;
  int len = 0;
  for (; *s && len < int(N)-1; ++s) if (*s > ' ' && *s <= '~') out[len++] = *s;
  out[len] = 0;
}

// Decode a single aircraft. Never turn a missing position into a plane at home.
inline void ingest(Sky &sky, const cJSON* obj, time_t received) {
  double lat = number(obj,"lat",999), lon = number(obj,"lon",999);
  double age = number(obj,"seen_pos",number(obj,"seen",0));
  if (fabs(lat)>90 || fabs(lon)>180 || age<0 || age>45) return;
  const cJSON* alt = field(obj,"alt_baro");
  if ((cJSON_IsString(alt) && !strcmp(alt->valuestring,"ground")) ||
      cJSON_IsTrue(field(obj,"ground"))) return;
  Plane p;
  p.project(lat,lon);
  copyField(p.id,obj,"hex"); copyField(p.label,obj,"flight"); copyField(p.type,obj,"t");
  p.hasCall = p.label[0]!=0;
  copyField(p.registration,obj,"r");
  if (!p.hasCall) strcpy(p.label,p.registration);
  double rate=number(obj,"baro_rate",number(obj,"geom_rate",UNKNOWN_ALT));
  if (fabs(rate)<=30000) p.rate=(int)lround(rate);
  if (!p.label[0]) snprintf(p.label,sizeof p.label,"%s", p.id[0] ? p.id : "UNKNOWN");
  double ft = number(obj,"alt_baro", UNKNOWN_ALT);
  if (ft >= -2000 && ft <= 120000) p.feet = (int)lround(ft);
  p.track = number(obj,"track"); p.speed = number(obj,"gs");
  p.when = received - (time_t)lround(age);
  sky.add(p);
}

// A city can return many kilobytes of JSON. Capture one balanced aircraft
// object at a time, even when the HTTP client splits a string between packets.
struct Decoder {
  Sky result;
  char prefix[1024], item[4096];
  size_t used = 0;
  int depth = 0;
  bool inArray = false, quoted = false, escaped = false, done = false, bad = false;
  time_t received = 0;
  void reset(time_t stamp) {
    result.count = 0; received = stamp; used = 0; depth = 0;
    inArray = quoted = escaped = done = bad = false;
  }
  void push(char c) {
    if (bad || done) return;
    if (!inArray) {
      if (used+1 >= sizeof prefix) {bad=true; return;}
      prefix[used++] = c; prefix[used] = 0;
      if (c!='[') return;
      char* end = prefix + used - 1;
      while (end > prefix && isspace((unsigned char)end[-1])) --end;
      if (end == prefix || *--end != ':') return;
      while (end > prefix && isspace((unsigned char)end[-1])) --end;
      if (!((end-prefix>=4 && !memcmp(end-4,"\"ac\"",4)) ||
            (end-prefix>=10 && !memcmp(end-10,"\"aircraft\"",10)))) return;
      const char* clock = strstr(prefix,"\"now\"");
      if (clock && (clock=strchr(clock,':'))) {
        double ts = strtod(clock+1, nullptr);
        if (ts > 1e11) ts /= 1000;
        if (ts > 1e9 && ts < 4e9) {
          if (fabs(ts-(double)received)>60) { bad=true; return; }
          received = (time_t)ts;
        }
      }
      inArray=true; used=0; return;
    }
    if (!depth) {
      if (isspace((unsigned char)c) || c==',') return;
      if (c==']') { done=true; return; }
      if (c!='{') { bad=true; return; }
    }
    if (used+1 >= sizeof item) { bad=true; return; }
    item[used++] = c;
    if (quoted) {
      if (escaped) escaped=false;
      else if (c=='\\') escaped=true;
      else if (c=='"') quoted=false;
    } else if (c=='"') quoted=true;
    else if (c=='{') ++depth;
    else if (c=='}' && --depth==0) {
      item[used]=0;
      cJSON* o = cJSON_Parse(item);
      if (!o) { bad=true; return; }
      ingest(result,o,received);
      cJSON_Delete(o); used=0;
    }
  }
};
} // namespace scope
