// OVERHEAD  /  M5Stack Dial v1.1
// Start with Config.h. Personal aircraft spotting only. Data https://adsb.fi/
#include <Arduino.h>
#include <M5Dial.h>
#include "Config.h"
#include "Screen.h"
#include "Live.h"
#include "Standby.h"
#if USE_BEACON
#include <Adafruit_NeoPixel.h>
Adafruit_NeoPixel beacon(3, 2, NEO_GRB + NEO_KHZ800);  // PORT.B, yellow wire
#endif

using namespace scope;
Sky sky;
Passes passes;
int zoomIndex=initialZoom(), cursor=0;
enum Page { MAP_VIEW, PLANE_VIEW, PASS_VIEW };
Page page=MAP_VIEW;
char selectedId[12]={};
char feedStatus[24]="START";
uint32_t lastDraw=0, lastFetch=0, lastClick=0;
bool hasData=false, ignoreTouch=false;
bool displayOff=false, buttonDown=false, waitingRelease=false, relight=false;
uint32_t lastActivity=0, releaseAt=0;
int32_t encoderBase=0;

void acceptUpdate(uint32_t now) {
  hasData=true;
  lastFetch=now;
  for (int i=sky.count-1;i>=0;--i) passes.log(sky.rows[i]);
  if (page==PLANE_VIEW) {
    page=MAP_VIEW;
    for (int i=0;i<sky.visible(RANGES[zoomIndex]);++i) {
      if (selectedId[0] && !strcmp(sky.rows[i].id,selectedId)) {
        cursor=i; page=PLANE_VIEW; break;
      }
    }
  }
}

void updateFeed(uint32_t now) {
  if (DEMO) {
    if (!hasData || now-lastFetch>=500) { demoSky(sky,now); acceptUpdate(now); }
  } else {
    static Update msg;
    if (inbox && xQueueReceive(inbox,&msg,0)==pdTRUE && msg.session==networkSession.load()) {
      snprintf(feedStatus,sizeof feedStatus,"%s",msg.status);
      if (msg.ok) { sky=msg.sky; acceptUpdate(now); }
      else { hasData=false; sky.count=0; }
    }
    if (hasData && now-lastFetch>45000) {
      hasData=false; sky.count=0;
      strcpy(feedStatus,"STALE");
    }
    if (!hasData && page==PLANE_VIEW) page=MAP_VIEW;
  }
#if USE_BEACON
  static int lit=-1;
  int nearNow=!displayOff && hasData && sky.count && sky.rows[0].distance<=NEAR_NM;
  if (relight || nearNow!=lit) {
    lit=nearNow;
    beacon.fill(lit ? beacon.Color(28,10,0) : 0); beacon.show();
  }
#endif
}

void standby(uint32_t now) {
  cancelSelection();
  displayOff=true;
  waitingRelease=true;
  releaseAt=now;
  buttonDown=false;
  page=MAP_VIEW;
  cursor=0;
  if (networkRunning) networkSession.fetch_add(1);
  hasData=false;
  sky.count=0;
  M5Dial.Display.setBrightness(0);
  M5Dial.Display.fillScreen(0);
  M5Dial.Display.sleep();   // sleep the LCD only, keep the FT3267 listening
#if USE_BEACON
  beacon.clear(); beacon.show();
#endif
}

void wakeRadar() {
  displayOff=false;
  ignoreTouch=false;
  waitingRelease=true;     // consume this touch, including its release
  if (networkRunning) {
    strcpy(feedStatus,"REFRESHING");
    networkSession.fetch_add(1);
  }
  M5Dial.Display.wakeup();
  delay(125);              // LCD sleep-out settling time, backlight still off
  encoderBase=M5Dial.Encoder.read();
  releaseAt=lastActivity=millis();
  lastDraw=lastActivity-60;
  relight=true;            // light the display after the first complete frame
}

void controls(uint32_t now) {
  M5Dial.update();
  int32_t raw=M5Dial.Encoder.read();
  const bool down=M5Dial.BtnA.isPressed();
  const auto t=M5Dial.Touch.getDetail();
  const bool touching=t.isPressed() || t.wasClicked();
  if (waitingRelease) {
    // Avoid waking on the release of a long press, or opening a card from
    // the same finger that woke the screen. Also discard turns while dark.
    encoderBase=raw;
    if (touching || down) releaseAt=now;
    else if (uint32_t(now-releaseAt)>=100) waitingRelease=false;
    if (!displayOff && (touching || down)) lastActivity=now;
    return;
  }
  if (displayOff) {
    encoderBase=raw;
    if (down || (TAP_TO_WAKE && touching)) wakeRadar();
    return;
  }
  if (touching || down) lastActivity=now;
  if (down && !buttonDown) {
    buttonDown=true;
    ignoreTouch=true;
    lastClick=now;
  }
  if (down) {
    encoderBase=raw;
    if (HOLD_MS && uint32_t(now-lastClick)>=HOLD_MS) standby(now);
    return;
  }
  if (buttonDown) {
    buttonDown=false;
    lastClick=lastActivity=now;
    page=page==PASS_VIEW ? MAP_VIEW : PASS_VIEW;
    cursor=0;
  }
  int steps=(raw-encoderBase)/CLICKS;
  if (steps) {
    if (TURN_EXTENDS_TIME) lastActivity=now;
    encoderBase+=steps*CLICKS;
    steps*=DIAL_SIGN;
    if (page==MAP_VIEW) {
      zoomIndex-=steps;
      if (zoomIndex<0) zoomIndex=0;
      if (zoomIndex>=N_ZOOM) zoomIndex=N_ZOOM-1;
    } else {
      int n=page==PASS_VIEW ? passes.count : sky.visible(RANGES[zoomIndex]);
      if (n>0) cursor=((cursor+steps)%n+n)%n;
    }
  }
  if (!ignoreTouch && t.wasClicked()) {
    if (page!=MAP_VIEW) page=MAP_VIEW;
    else {
      int hit=sky.hit(t.x,t.y,RANGES[zoomIndex]);
      if (hit<0 && sky.visible(RANGES[zoomIndex])>0) hit=0;
      if (hit>=0) { cursor=hit; page=PLANE_VIEW; }
    }
  }
  if (ignoreTouch && !touching && uint32_t(now-lastClick)>300) ignoreTouch=false;
  if (page==PLANE_VIEW) strcpy(selectedId,sky.rows[cursor].id);
  if (IDLE_SECONDS && uint32_t(now-lastActivity)>=IDLE_SECONDS*1000UL)
    standby(now);
}

void setup() {
  Serial.begin(115200);
  auto cfg=M5.config();
  M5Dial.begin(cfg,true,false); // enable encoder, leave RFID off
  M5Dial.Display.setRotation(ROTATION);
  M5Dial.Display.setBrightness(SCREEN_LEVEL);
  M5Dial.Display.fillScreen(0);
  encoderBase=M5Dial.Encoder.read();
  canvas.setPsram(false);
  canvas.setColorDepth(8); // 57,600 bytes for a 240x240 frame
  if (!canvas.createSprite(240,240)) {
    M5Dial.Display.drawCenterString("LOW MEMORY",120,110);
    for (;;) delay(1000);
  }
#if USE_BEACON
  beacon.begin(); beacon.clear(); beacon.show();
#endif
  setenv("TZ",LOCAL_TZ,1); tzset();
  if (DEMO) strcpy(feedStatus,"DEMO");
  else if (!strcmp(WIFI_NAME,"YOUR_2.4_GHZ_NETWORK")) strcpy(feedStatus,"EDIT CONFIG");
  else {
    if (LOOK_UP_ROUTES) {
      routeJobs=xQueueCreate(1,sizeof(RouteKey));
      routeReplies=xQueueCreate(1,sizeof(Route));
    }
    inbox=xQueueCreate(1,sizeof(Update));
    if (!inbox || xTaskCreate(worker,"traffic",12288,nullptr,1,nullptr)!=pdPASS)
      strcpy(feedStatus,"TASK ERROR");
    else networkRunning=true;
  }
  lastActivity=millis();
}

void loop() {
  uint32_t now=millis();
  if (!displayOff) updateFeed(now);
  controls(now);
  if (displayOff) {
    if (!waitingRelease && networkParked() && sleepUntilInput()) wakeRadar();
    delay(15);
    return;
  }
  if (relight) {
    now=millis();
    updateFeed(now);
  }
  if (now-lastDraw>=60) {
    lastDraw=now;
    canvas.fillScreen(0);
    if (page==MAP_VIEW || (page==PASS_VIEW && !passes.count)) cancelSelection();
    if (page==MAP_VIEW) radar(sky,RANGES[zoomIndex],feedStatus,now);
    else if (page==PASS_VIEW && !passes.count) emptyLog();
    else if (page==PASS_VIEW) card(passes.closest[cursor],true,cursor,passes.count);
    else card(sky.rows[cursor],false,cursor,sky.visible(RANGES[zoomIndex]));
    canvas.pushSprite(&M5Dial.Display,0,0);
    if (relight) {
      M5Dial.Display.setBrightness(SCREEN_LEVEL);
      relight=false;
    }
  }
  delay(6);
}
