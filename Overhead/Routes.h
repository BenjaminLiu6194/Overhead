#pragma once
#include "Feed.h"
#include <atomic>

namespace scope {
struct RouteKey { char call[12]={}; uint32_t generation=0; };
struct Route {
  RouteKey key;
  char from[5]={}, to[5]={}, airline[23]={};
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
inline bool airport(char* out,const cJSON* o){
  for(auto k:{"iata_code","icao_code"}) {
    const char* v=routeText(o,k);
    if(strlen(v)==(k[1]=='a'?3u:4u) && strspn(v,"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")==strlen(v)){
      strcpy(out,v);return true;
    }
  }
  return false;
}
inline bool parseRoute(Route& r,const char* json){
  cJSON* root=cJSON_Parse(json);
  if(!root) return false;
  const auto* resp=field(root,"response");
  const auto* f=resp?field(resp,"flightroute"):nullptr;
  bool ok=f && (!strcmp(routeText(f,"callsign_icao"),r.key.call) ||
                 !strcmp(routeText(f,"callsign"),r.key.call)) &&
          !cJSON_IsObject(field(f,"midpoint")) &&
          airport(r.from,field(f,"origin")) && airport(r.to,field(f,"destination"));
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
inline void cancelSelection(){
  if (wanted.call[0]) {selection.fetch_add(1);wanted={};pending=false;}
}
inline const Route* routeFor(const Plane& p,uint32_t now){
  static Route demo;
  if(!LOOK_UP_ROUTES) return nullptr;
  if(DEMO) {
    if(strcmp(p.label,"UAL857")) return nullptr;
    strcpy(demo.from,"SFO");strcpy(demo.to,"PVG");demo.valid=true;return &demo;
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
    if(uint32_t(now-r.received)<(r.valid?ROUTE_CACHE_MINUTES*60000UL:60000UL)) return &r;
    r.key.call[0]=0;
  }
  if(pending && uint32_t(now-since)>18000) { static const Route missed{};return &missed; }
  if(!pending && uint32_t(now-since)>=ROUTE_DELAY_MS){
    xQueueOverwrite(routeJobs,&wanted);pending=true;since=now;
  }
  static Route loading{}; loading.loading=true;
  return &loading;
}
} // namespace scope
