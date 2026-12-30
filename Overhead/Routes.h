#pragma once
#include "Feed.h"
#include <atomic>

namespace scope {
// The callsign to look up, plus where that aircraft was when we asked.
struct RouteKey {
  char call[12]={}; uint32_t generation=0;
  double lat=0, lon=0; float track=-1; int feet=UNKNOWN_ALT, rate=UNKNOWN_ALT;
};
struct Stop { char code[5]={}; double lat=0, lon=0; };
struct Route {
  RouteKey key;
  Stop from, to;
  char airline[23]={};
  uint32_t received=0;
  bool valid=false, loading=false;
};
inline QueueHandle_t routeJobs=nullptr, routeReplies=nullptr;
inline std::atomic<uint32_t> selection{0};
inline Route cache[12];
inline RouteKey wanted;
inline uint32_t since=0;
inline bool pending=false;

// Airline ICAO prefix plus flight number and optional letters. Never submit
// the fallback label (registration or transponder address) as a callsign.
inline bool eligible(const Plane& p) {
  if (!p.hasCall || !strcmp(p.label,p.registration) || !strcmp(p.label,p.id)) return false;
  size_t n=strlen(p.label);
  if(n<4 || n>8) return false;
  for(size_t i=0;i<n;i++) {
    char c=p.label[i];
    if(c>='A' && c<='Z' && i!=3) continue;
    if(i>=3 && c>='0' && c<='9') continue;
    return false;
  }
  return true;
}
inline const char* routeText(const cJSON* o,const char* key){
  const auto* v=o?field(o,key):nullptr;
  return cJSON_IsString(v) && v->valuestring ? v->valuestring : "";
}
// Reads either provider's airport object. A stop without coordinates can't be
// checked against the aircraft, so it is treated as missing.
inline bool airport(Stop& out,const cJSON* o){
  if(!o) return false;
  out.lat=number(o,"lat",number(o,"latitude",999));
  out.lon=number(o,"lon",number(o,"longitude",999));
  if(fabs(out.lat)>90 || fabs(out.lon)>180) return false;
  for(auto k:{"iata","iata_code","icao","icao_code"}) {
    const char* v=routeText(o,k);
    if(strlen(v)==(k[1]=='a'?3u:4u) && strspn(v,"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")==strlen(v)){
      strcpy(out.code,v);return true;
    }
  }
  return false;
}
inline double milesNM(double lat1,double lon1,double lat2,double lon2){
  const double k=RAD, a=sin((lat2-lat1)*k/2), b=sin((lon2-lon1)*k/2);
  const double h=a*a+cos(lat1*k)*cos(lat2*k)*b*b;
  return 6880.13*asin(sqrt(h<1?h:1));
}
// Degrees between the aircraft's track and the direct course to a stop.
inline double offCourse(const RouteKey& p,const Stop& to){
  const double k=RAD, d=(to.lon-p.lon)*k;
  const double course=atan2(sin(d)*cos(to.lat*k),
    cos(p.lat*k)*sin(to.lat*k)-sin(p.lat*k)*cos(to.lat*k)*cos(d))/k;
  return fabs(remainder(course-p.track,360.0));
}
// Could this aircraft, where it is right now, be flying from -> to? Callsign
// databases go stale and airlines reuse numbers, so never trust them blindly.
inline bool fits(const RouteKey& p,const Stop& from,const Stop& to){
  if(!strcmp(from.code,to.code)) return false;
  const double leg=milesNM(from.lat,from.lon,to.lat,to.lon);
  const double gone=milesNM(from.lat,from.lon,p.lat,p.lon);
  const double left=milesNM(p.lat,p.lon,to.lat,to.lon);
  double slack=leg*0.10;                     // winds and airways bend a route
  if(slack<60) slack=60;
  if(slack>400) slack=400;
  if(gone+left-leg>slack) return false;
  if(p.feet==UNKNOWN_ALT) return true;
  if(p.rate!=UNKNOWN_ALT) {
    const int steady=p.feet<5000?250:500;    // final approach can be a gentle descent
    const bool up=p.rate>steady, down=p.rate<-steady;
    // Climbing out means the origin is near. Coming in means the destination is.
    if(p.feet<18000 && ((up && gone>100) || (down && left>100))) return false;
    // At any height: not climbing into an arrival, nor descending out of a departure.
    if(leg>200 && ((up && left<100) || (down && gone<60))) return false;
  }
  // Low aircraft are vectored in every direction. Only judge heading up high.
  return !(p.feet>=18000 && p.track>=0 && p.track<=360 && left>60 && offCourse(p,to)>100);
}
// Pick the one leg being flown. Two equally good legs (a round trip under one
// flight number, seen level near the turnaround) is not an answer.
inline bool chooseLeg(Route& r,const Stop* stops,int n){
  int best=-1; double least=999, second=999;
  const bool high=r.key.feet!=UNKNOWN_ALT && r.key.feet>=18000 && r.key.track>=0 && r.key.track<=360;
  for(int i=0;i+1<n;i++) {
    if(!fits(r.key,stops[i],stops[i+1])) continue;
    const double off=high?offCourse(r.key,stops[i+1]):0;
    if(off<least){second=least;least=off;best=i;}
    else if(off<second) second=off;
  }
  if(best<0 || second-least<45) return false;
  r.from=stops[best]; r.to=stops[best+1];
  return true;
}
// VRS standing data via adsb.lol:  {"callsign":..,"_airports":[{..},{..},..]}
inline bool parseStandingData(Route& r,const char* json){
  cJSON* root=cJSON_Parse(json);
  if(!root) return false;
  Stop stops[12]; int n=0;
  const auto* list=field(root,"_airports");
  bool ok=!strcmp(routeText(root,"callsign"),r.key.call) && cJSON_IsArray(list);
  if(ok) for(const cJSON* a=list->child;a && ok;a=a->next)
    ok=n<12 && airport(stops[n++],a);        // never bridge over an unknown stop
  ok=ok && chooseLeg(r,stops,n);
  cJSON_Delete(root);
  return ok;
}
// ADSBDB:  {"response":{"flightroute":{"origin":..,"midpoint":..,"destination":..}}}
inline bool parseRoute(Route& r,const char* json){
  cJSON* root=cJSON_Parse(json);
  if(!root) return false;
  const auto* resp=field(root,"response");
  const auto* f=resp?field(resp,"flightroute"):nullptr;
  Stop stops[3]; int n=0;
  bool ok=f && (!strcmp(routeText(f,"callsign_icao"),r.key.call) ||
                 !strcmp(routeText(f,"callsign"),r.key.call)) &&
          airport(stops[n++],field(f,"origin"));
  if(ok && cJSON_IsObject(field(f,"midpoint"))) ok=airport(stops[n++],field(f,"midpoint"));
  ok=ok && airport(stops[n++],field(f,"destination")) && chooseLeg(r,stops,n);
  if(ok){
    const char* name=routeText(field(f,"airline"),"name");
    if(strlen(name)<sizeof r.airline) {
      for(int i=0;name[i];i++) {
        if(name[i]<32 || name[i]>126){r.airline[0]=0;break;}
        r.airline[i]=toupper((unsigned char)name[i]);
      }
    }
  }
  cJSON_Delete(root);
  return ok;
}
// Attach the aircraft's current state so the answer can be checked against it.
inline void observe(RouteKey& k,const Plane& p){
  k.lat=CENTER_LAT+p.north/60.0;
  k.lon=CENTER_LON+p.east/(60.0*cos((k.lat+CENTER_LAT)*0.5*RAD));
  k.track=p.track; k.feet=p.feet; k.rate=p.rate;
}
inline void cancelSelection(){
  if (wanted.call[0]) {selection.fetch_add(1);wanted={};pending=false;}
}
inline const Route* routeFor(const Plane& p,uint32_t now){
  static Route demo;
  if(!LOOK_UP_ROUTES) return nullptr;
  if(DEMO) {
    if(strcmp(p.label,"UAL857")) return nullptr;
    strcpy(demo.from.code,"SFO");strcpy(demo.to.code,"PVG");demo.valid=true;return &demo;
  }
  if(!routeJobs || !routeReplies || !eligible(p)){ cancelSelection();return nullptr; }
  if(strcmp(wanted.call,p.label)){
    wanted.generation=selection.fetch_add(1)+1;
    strcpy(wanted.call,p.label);since=now;pending=false;
  }
  Route result;
  static int next=0;
  if(xQueueReceive(routeReplies,&result,0)==pdTRUE && result.key.generation==wanted.generation){
    cache[next]=result;next=(next+1)%12;pending=false;
  }
  for(auto &r:cache) {
    if(strcmp(r.key.call,wanted.call))continue;
    // Drop a route the aircraft has since contradicted, such as the return leg.
    RouteKey seen; observe(seen,p);
    if(uint32_t(now-r.received)<(r.valid?ROUTE_CACHE_MINUTES*60000UL:60000UL) &&
       (!r.valid || fits(seen,r.from,r.to))) return &r;
    r.key.call[0]=0;
  }
  if(pending && uint32_t(now-since)>18000) { static const Route missed{};return &missed; }
  if(!pending && uint32_t(now-since)>=ROUTE_DELAY_MS){
    observe(wanted,p);
    xQueueOverwrite(routeJobs,&wanted);pending=true;since=now;
  }
  static Route loading{}; loading.loading=true;
  return &loading;
}
} // namespace scope
