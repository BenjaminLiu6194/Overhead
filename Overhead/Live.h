#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <atomic>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include "Routes.h"
#if !defined(CONFIG_MBEDTLS_CERTIFICATE_BUNDLE_DEFAULT_FULL) && !defined(CONFIG_MBEDTLS_CERTIFICATE_BUNDLE_DEFAULT_CMN)
#include "Roots.h"
#endif

namespace scope {
// The network runs in a separate task so a slow request won't freeze the knob.
// One queue slot holds the latest complete update.
struct Update {
  Sky sky;
  char status[24] = {};
  bool ok = false;
  uint32_t session = 0;
};
inline QueueHandle_t inbox = nullptr;
inline Decoder parser;
// Only the network task touches Wi-Fi. Odd sessions request shutdown. A reply
// from an earlier session must never repopulate the map after a quick wake.
inline std::atomic<uint32_t> networkSession{0}, parkedSession{0};
inline bool networkRunning=false;
inline bool networkParked() {
  return !networkRunning || parkedSession.load() == networkSession.load();
}

inline esp_err_t receive(esp_http_client_event_t *e) {
  if (e->event_id == HTTP_EVENT_ON_DATA && esp_http_client_get_status_code(e->client)==200) {
    auto* data = static_cast<const char*>(e->data);
    for (int i=0; i<e->data_len && !parser.done && !parser.bad; ++i) parser.push(data[i]);
  }
  return ESP_OK;
}

inline int getJson(const char* url,esp_err_t (*callback)(esp_http_client_event_t*),int timeout) {
  esp_http_client_config_t cfg = {};
  cfg.url = url;
  cfg.event_handler = callback;
  cfg.timeout_ms = timeout;
  cfg.buffer_size = 2048;
  cfg.user_agent = "Overhead-M5Dial/4.0";
  cfg.disable_auto_redirect = true;
#if defined(CONFIG_MBEDTLS_CERTIFICATE_BUNDLE_DEFAULT_FULL) || defined(CONFIG_MBEDTLS_CERTIFICATE_BUNDLE_DEFAULT_CMN)
  cfg.crt_bundle_attach = esp_crt_bundle_attach;
#else
  cfg.cert_pem = CA_ROOTS;
#endif
  auto h = esp_http_client_init(&cfg);
  if (!h) return -1;
  esp_http_client_set_header(h,"Accept","application/json");
  esp_http_client_set_header(h,"Accept-Encoding","identity");
  esp_err_t err = esp_http_client_perform(h);
  int status = esp_http_client_get_status_code(h);
  esp_http_client_cleanup(h);
  if (err != ESP_OK) {
    Serial.printf("Network: %s\n",esp_err_to_name(err));
    return -1;
  }
  return status;
}

inline int fetchSky() {
  char url[160];
  snprintf(url,sizeof url,"https://opendata.adsb.fi/api/v3/lat/%.4f/lon/%.4f/dist/%d",
           queryCenter(CENTER_LAT),queryCenter(CENTER_LON),QUERY_NM);
  parser.reset(time(nullptr));
  int status=getJson(url,receive,7500);
  if (status==200 && (!parser.done || parser.bad)) return -2;
  return status;
}

// The traffic worker serializes the two TLS connections to limit peak RAM.
inline char routeBuf[4096];
inline size_t routeSize=0;
inline esp_err_t receiveRoute(esp_http_client_event_t* e){
  if(e->event_id==HTTP_EVENT_ON_DATA && e->data_len>0){
    if(size_t(e->data_len)>=sizeof(routeBuf)-routeSize){routeSize=sizeof(routeBuf);return ESP_OK;}
    memcpy(routeBuf+routeSize,e->data,e->data_len);
    routeSize+=e->data_len;
  }
  return ESP_OK;
}
// One lookup. Each provider has its own back-off, so a rate limit at one never
// silences the other.
struct RouteSource { const char* name; bool (*parse)(Route&,const char*); uint32_t since=0, hold=0; };
inline bool askRoute(RouteSource& src,Route& r,const char* url){
  if(src.hold && uint32_t(millis()-src.since)<src.hold) return false;
  routeSize=0;
  const int status=getJson(url,receiveRoute,3500);
  src.since=millis();
  src.hold=status==429 || status==403 ? 300000 : 0;
  bool ok=false;
  if(status==200 && routeSize && routeSize<sizeof(routeBuf)){
    routeBuf[routeSize]=0; ok=src.parse(r,routeBuf);
  }
  if(ok) Serial.printf("Route %s: %s -> %s (%s)\n",r.key.call,r.from.code,r.to.code,src.name);
  else Serial.printf("Route %s: no match (%s, HTTP %d)\n",r.key.call,src.name,status);
  return ok;
}
inline void serviceRoute(){
  static RouteSource standing{"VRS",parseStandingData}, adsbdb{"ADSBDB",parseRoute};
  static uint32_t last=0;
  static bool asked=false;
  if(asked && uint32_t(millis()-last)<1500) return;
  Route r;
  if(!routeJobs || !routeReplies || xQueueReceive(routeJobs,&r.key,0)!=pdTRUE ||
     r.key.generation!=selection.load())return;
  // VRS standing data first (CC0, updated by spotters). ADSBDB fills the gaps.
  char url[100];
  snprintf(url,sizeof url,"https://vrs-standing-data.adsb.lol/routes/%.2s/%s.json",r.key.call,r.key.call);
  r.valid=askRoute(standing,r,url);
  if(!r.valid && r.key.generation==selection.load()){
    snprintf(url,sizeof url,"https://api.adsbdb.com/v0/callsign/%s",r.key.call);
    r.valid=askRoute(adsbdb,r,url);
  }
  last=millis(); asked=true;
  r.received=millis();
  if(r.key.generation==selection.load())xQueueOverwrite(routeReplies,&r);
}

inline void worker(void*) {
  static Update msg;
  WiFi.persistent(false);
  bool active=false, startedClock=false;
  uint32_t lastTry=0, retryFrom=0, retryMs=0;
  char retryStatus[24]={};
  for (;;) {
    const uint32_t gen=networkSession.load();
    if (gen & 1U) {
      if (active) {
        WiFi.setAutoReconnect(false);
        if (!WiFi.mode(WIFI_OFF)) { vTaskDelay(pdMS_TO_TICKS(250)); continue; }
        active=false;
      }
      parkedSession.store(gen);
      while (networkSession.load()==gen) vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }
    if (!active) {
      WiFi.mode(WIFI_STA);
      WiFi.setAutoReconnect(true);
      WiFi.begin(WIFI_NAME,WIFI_PASS);
      lastTry=millis();
      active=true;
    }
    msg.ok=false; msg.sky.count=0; msg.session=gen;
    uint32_t waitMs=2000;
    if (WiFi.status()!=WL_CONNECTED) {
      strcpy(msg.status,"Checking for WiFi");
      if (millis()-lastTry>30000) { WiFi.reconnect(); lastTry=millis(); }
    } else if (!startedClock || time(nullptr)<1700000000) {
      if (!startedClock) {
        configTzTime(LOCAL_TZ,"time.cloudflare.com","pool.ntp.org","time.google.com");
        startedClock=true;
      }
      strcpy(msg.status,"Syncing clock");
    } else if (uint32_t(millis()-retryFrom)<retryMs) {
      // Even a rapid off/on cycle respects the provider's rate limits.
      strcpy(msg.status,retryStatus);
      waitMs=250;
    } else if (networkSession.load()==gen) {
      int status=fetchSky();
      if (status==200) {
        msg.ok=true;
        msg.sky=parser.result;
        strcpy(msg.status,"adsb.fi");
        strcpy(retryStatus,"REFRESHING");
        retryMs=1500;
        waitMs=10000;
      } else {
        if (status==-1) strcpy(msg.status,"NETWORK / TLS");
        else if (status==-2) strcpy(msg.status,"CHECK DATA");
        else snprintf(msg.status,sizeof msg.status,"HTTP %d",status);
        strcpy(retryStatus,msg.status);
        retryMs=waitMs=(status==429 || status==403 || status==401) ? 300000 : 60000;
      }
      retryFrom=millis();
    }
    if (networkSession.load()==gen) xQueueOverwrite(inbox,&msg);
    const uint32_t start=millis();
    while (networkSession.load()==gen && uint32_t(millis()-start)<waitMs) {
      if (msg.ok && WiFi.status()==WL_CONNECTED && waitMs-uint32_t(millis()-start)>4000)
        serviceRoute();
      vTaskDelay(pdMS_TO_TICKS(100));
    }
  }
}
} // namespace scope
