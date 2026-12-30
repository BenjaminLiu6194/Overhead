#pragma once
#include <M5Dial.h>
#include <initializer_list>
#include "Routes.h"
#include "Profiles.h"

namespace scope {
constexpr uint16_t C_INK=0x0000, C_MINT=0x77f8, C_SNOW=0xefff, C_GOLD=0xff26,
                   C_TEAL=0x034b, C_DIM=0x01a6, C_ICE=0x6dfd;
inline M5Canvas canvas;
inline void label(const char* text, int y, uint16_t color, int size=1) {
  canvas.setTextColor(color);
  canvas.setTextSize(size);
  canvas.drawCenterString(text,120,y);
}
inline void hand(float a, int r1, int r2, uint16_t color) {
  float sn=sinf(a), cs=cosf(a);
  canvas.drawLine(X0+lroundf(sn*r1),Y0-lroundf(cs*r1),
                  X0+lroundf(sn*r2),Y0-lroundf(cs*r2), color);
}
inline void symbol(const Plane &p, int nm, bool selected) {
  int x=p.x(nm), y=p.y(nm);
  uint16_t color = selected ? C_GOLD : C_MINT;
  // In the outer 8 pixels show a small contact instead of clipping a wing.
  if (p.distance*RADIUS >= nm*(RADIUS-8)) {
    float k = (RADIUS-3)/p.distance;
    if (k > float(RADIUS)/nm) k = float(RADIUS)/nm;
    canvas.fillCircle(X0+lroundf(p.east*k),Y0-lroundf(p.north*k),2,color);
    return;
  }
  if (p.track<0 || p.track>360) { canvas.fillCircle(x,y,3,color); return; }
  // Local coordinates along and across the fuselage. True north is up.
  float u=sinf(p.track*RAD), v=-cosf(p.track*RAD);
  auto stroke = [&](int a,int b,int c,int d) {
    canvas.drawLine(x+lroundf(a*u-b*v),y+lroundf(a*v+b*u),
                    x+lroundf(c*u-d*v),y+lroundf(c*v+d*u),color);
  };
  stroke(-6,0,7,0); stroke(-4,1,5,1);
  for (int side : {-1,1}) {
    stroke(2,0,-1,side*6); stroke(1,0,-2,side*6);
    stroke(-4,0,-6,side*2);
  }
}
// A black backing keeps the labels readable as the sweep moves. Try another
// position if a plane is underneath. The compass and range keep priority.
struct Overlay {
  const Sky &sky;
  int nm, n;
  bool place(const char* text, int y, uint16_t color, bool required=true, int step=0) {
    int w = int(strlen(text))*3 + 2;
    int chosen = 0, least = 10000;
    for (int dx : {0, -step, step, -2*step, 2*step}) {
      int farX = abs(dx)+w, farY = abs(y+4-Y0)+5;
      if (farX*farX+farY*farY > (RADIUS-2)*(RADIUS-2)) continue;
      int score=0;
      for (int i=0; i<n; ++i) {
        const Plane &p=sky.rows[i];
        if (abs(p.x(nm)-X0-dx)<=w+7 && abs(p.y(nm)-y-4)<=12) score+=i?1:4;
      }
      if (score<least) { chosen=dx; least=score; }
      if (!least || !step) break;
    }
    if (least==10000 || (least && !required)) return false;
    canvas.fillRect(X0+chosen-w,y-1,w*2+1,10,C_INK);
    canvas.setTextSize(1);
    canvas.setTextColor(color);
    canvas.drawCenterString(text,X0+chosen,y);
    return true;
  }
};
inline void radar(const Sky &sky,int nm,const char* status,uint32_t tick) {
  char b[42];
  int n=sky.visible(nm);
  const int top=Y0-RADIUS, bottom=Y0+RADIUS;
  if (SHOW_SWEEP) {
    float angle=(tick%6000)*6.2831853f/6000;
    for (int j=1; j<12; ++j) hand(angle-j*0.013f,3,RADIUS-1,C_DIM);
    hand(angle,3,RADIUS-1,C_TEAL);
  }
  for (int r : {RADIUS/3, (2*RADIUS)/3, RADIUS})
    canvas.drawCircle(X0,Y0,r,r==RADIUS?C_TEAL:C_DIM);
  for (int i=0;i<60;++i) {
    bool axis=(i%15==0);
    if (axis) hand(i*6*RAD,5,RADIUS-9,C_DIM);
    hand(i*6*RAD,RADIUS-(axis?8:(i%5==0?6:2)),RADIUS,C_TEAL);
  }
  canvas.drawCircle(X0,Y0,3,C_SNOW);
  canvas.fillCircle(X0,Y0,1,C_SNOW);
  const bool ready=!strcmp(status,"adsb.fi") || !strcmp(status,"DEMO");
  Overlay hud{sky,nm,n};
  if (SHOW_NORTH) {
    canvas.fillTriangle(X0,top+2,X0-3,top+7,X0+3,top+7,C_SNOW);
    hud.place("N",top+10,C_SNOW,true,12);
  }
  // Only the selected radius is shown in the header. Demo/live source is on
  // the aircraft card. Live connection errors remain visible on the map.
  snprintf(b,sizeof b,"%d NM",nm);
  hud.place(b,top+(SHOW_NORTH?23:13),C_ICE,true,27);
  if (!ready) {
    hud.place(status,Y0-21,C_GOLD);
    hud.place("WAITING FOR DATA",bottom-37,C_ICE);
    hud.place("adsb.fi",bottom-24,C_SNOW);
  } else if (n) {
    if (SHOW_NEAREST) {
      snprintf(b,sizeof b,"%.8s  %.1f NM",sky.rows[0].label,sky.rows[0].distance);
      if (!hud.place(b,bottom-34,C_GOLD,false,18) &&
          !hud.place(b,bottom-47,C_GOLD,false,21))
        hud.place(b,bottom-60,C_GOLD,false,24);
    }
    if (SHOW_COUNT) {
      snprintf(b,sizeof b,"%d IN VIEW",n);
      if (!hud.place(b,bottom-21,C_SNOW,false,18) &&
          !hud.place(b,bottom-18,C_SNOW,false,12))
        hud.place(b,bottom-15,C_SNOW,false,8);
    }
  } else {
    hud.place("NO TARGETS",bottom-37,C_MINT);
    hud.place("ZOOM OUT",bottom-24,C_SNOW);
  }
  // Traffic always draws last so no label can erase an aircraft.
  for (int i=n-1;i>=0;--i) symbol(sky.rows[i],nm,i==0);
}
inline const airframes::Profile& profile(const char* code) {
  for(const auto &p:airframes::list) if(!strcmp(p.code,code)) return p;
  return airframes::list[sizeof(airframes::list)/sizeof(airframes::list[0])-1];
}
inline void drawProfile(const airframes::Profile& art,int y) {
  static constexpr uint16_t ink[]={0,0x0082,0x0103,0x0185,0x0227,0x02c8,0x034b,0x03ed,
    0x048e,0x0d10,0x1591,0x2613,0x36b5,0x4f37,0x67b8,0x87fc};
  auto span=art.spans;
  for(unsigned i=0;i<art.count;i++,span+=4)
    canvas.fillRect(34+span[0],y+span[1],span[2],1,ink[span[3]]);
}
inline const char* operatorName(const Plane& p,const Route* r){
  if(r && r->valid && *r->airline) return r->airline;
  if(!eligible(p))return "";
  static const char* names[]={"UAL UNITED AIRLINES","SWA SOUTHWEST","AAL AMERICAN AIRLINES",
    "ASA ALASKA AIRLINES","DAL DELTA AIR LINES","SKW SKYWEST","JBU JETBLUE",
    "ACA AIR CANADA","FFT FRONTIER","FDX FEDEX","UPS UPS","ANA ALL NIPPON AIRWAYS",
    "JAL JAPAN AIRLINES","CPA CATHAY PACIFIC","SIA SINGAPORE AIRLINES","BAW BRITISH AIRWAYS",
    "DLH LUFTHANSA","EVA EVA AIR","KAL KOREAN AIR","UAE EMIRATES","QFA QANTAS",
    "QXE HORIZON AIR","VOI VOLARIS","JSX JSX","ANZ AIR NEW ZEALAND","HAL HAWAIIAN AIRLINES",
    "AFR AIR FRANCE","VIR VIRGIN ATLANTIC","WJA WESTJET","SCX SUN COUNTRY","AMX AEROMEXICO",
    "CFG CONDOR","CAL CHINA AIRLINES","FBU FRENCH BEE","KLM KLM","QTR QATAR AIRWAYS","SWR SWISS",
    "JZA AIR CANADA JAZZ","AIC AIR INDIA","CKS KALITTA AIR","MXY BREEZE AIRWAYS",
    "TAI AVIANCA EL SALVADOR","AAR ASIANA AIRLINES","ATN AIR TRANSPORT INTL","IBE IBERIA",
    "TAP TAP PORTUGAL","FLE FLAIR AIRLINES","PAL PHILIPPINE AIRLINES","THY TURKISH AIRLINES",
    "CES CHINA EASTERN","CSN CHINA SOUTHERN","POE PORTER AIRLINES","ABX ABX AIR","GTI ATLAS AIR",
    "NCA NIPPON CARGO","LOT LOT POLISH AIRLINES","TZP ZIPAIR TOKYO","AAY ALLEGIANT AIR",
    "CCA AIR CHINA","CMP COPA AIRLINES","VIV VIVA","ITY ITA AIRWAYS","ELY EL AL",
    "CHH HAINAN AIRLINES","SAS SAS","SJX STARLUX AIRLINES","ICE ICELANDAIR","EIN AER LINGUS",
    "TSC AIR TRANSAT"};
  for(auto s:names) if(!strncmp(p.label,s,3)) return s+4;
  return "";
}
inline void metric(int x,int y,const char* heading,const char* value) {
  canvas.setTextSize(1);canvas.setTextColor(C_ICE);
  canvas.drawCenterString(heading,x,y);
  canvas.setTextColor(C_SNOW);canvas.drawCenterString(value,x,y+12);
}
inline void card(const Plane &p,bool history,int index,int total) {
  const Route* r=routeFor(p,millis());
  char b[60], alt[20]="-- FT", speed[16]="-- KT", track[18]="--", distance[20];
  const auto& art=profile(p.type);
  snprintf(b,sizeof b,"%s %s%d/%d",DEMO?"DEMO":"adsb.fi",history?"PASS ":"",index+1,total);
  label(b,14,C_ICE);
  const char* airline=operatorName(p,r);
  label(*airline?airline:(p.hasCall?"CALLSIGN":"AIRCRAFT ID"),28,C_SNOW);
  if(r && r->valid) snprintf(b,sizeof b,"%.11s   %s -> %s",p.label,r->from.code,r->to.code);
  else snprintf(b,sizeof b,"%.11s%s",p.label,
                !r?"":r->loading?"   searching":"   route unknown");
  label(b,41,C_GOLD);
  if (art.code[0]=='?') {
    // Keep the feed's raw type separate from the model and the route.
    const bool hasCode=*p.type && strcmp(p.type,"?") && strcmp(p.type,"P");
    int cy=hasCode?66:72;
    canvas.drawCircle(120,cy,10,C_TEAL);
    canvas.drawCircle(120,cy,6,C_TEAL);
    canvas.fillCircle(120,cy,2,C_MINT);
    label("No aircraft model found",cy+18,C_MINT);
    if (hasCode) {
      snprintf(b,sizeof b,"ICAO  %.7s",p.type);
      label(b,101,C_ICE);
    }
  } else {
    drawProfile(art,51);
    snprintf(b,sizeof b,"%s  /  %s",art.name,p.type);
    label(b,104,C_MINT);
  }
  canvas.drawLine(38,117,202,117,C_TEAL);
  if(p.feet!=UNKNOWN_ALT)snprintf(alt,sizeof alt,"%d FT",p.feet);
  if(p.speed>=0 && p.speed<2000)snprintf(speed,sizeof speed,"%.0f KT",p.speed);
  snprintf(distance,sizeof distance,"%.2f NM",p.distance);
  if(p.track>=0 && p.track<=360){
    static const char* dirs[]={"N","NNE","NE","ENE","E","ESE","SE","SSE","S","SSW","SW","WSW","W","WNW","NW","NNW"};
    int deg=int(lroundf(p.track))%360;
    snprintf(track,sizeof track,"%03d %s",deg,dirs[int((deg+11.25f)/22.5f)%16]);
  }
  metric(69,124,"ALTITUDE",alt);metric(171,124,"GROUND SPEED",speed);
  metric(69,151,"TRACK (DEG)",track);metric(171,151,"DISTANCE",distance);
  canvas.drawLine(120,124,120,170,C_TEAL);
  if(p.rate==UNKNOWN_ALT)strcpy(b,"VERTICAL RATE  --");
  else if(!p.rate)strcpy(b,"LEVEL  0 FT/MIN");
  else snprintf(b,sizeof b,"%s %d FT/MIN",p.rate>0?"CLIMBING":"DESCENDING",abs(p.rate));
  label(b,181,C_MINT);
  if(history) {
    struct tm local={};
    localtime_r(&p.when,&local);
    strftime(b,sizeof b,"%Y-%m-%d  %H:%M:%S",&local);
    label("CLOSEST PASS / LOCAL",195,C_ICE);
    label(b,207,C_SNOW);
  } else label("TAP TO RETURN",205,C_ICE);
}
inline void emptyLog() {
  char b[32];
  label("NEARBY PASSES",64,C_ICE);
  label("NO PASSES",100,C_GOLD,2);
  snprintf(b,sizeof b,"WITHIN %.1f NM",NEAR_NM);
  label(b,132,C_SNOW); label("TAP TO RETURN",185,C_ICE);
}
} // namespace scope
