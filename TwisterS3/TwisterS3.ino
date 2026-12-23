#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <esp_system.h>

Preferences prefs;
#include "Inputs.h"
#include "Display.h"
#include "Moto.h"
#include "Phones.h"
Phones phones;
PairCode pairing;
#include "Screens.h"
#include "Navigation.h"
#include "Portal.h"
#include "TwisterNet.h"

void setup(){
  Serial.begin(115200);
  delay(300);
  Serial.println("\nTwister S3 | V26 | bancada");
  prefs.begin("twister13",false);
  rotation=prefs.getUChar("rot",0)%4;style=prefs.getUChar("style",0)%STYLE_COUNT;
  autoRotate=prefs.getBool("autoRot",true);
  uint8_t priorMount=prefs.getUChar("mount",TWISTER_MOUNT)%4;
  mounting=prefs.getUChar("mount15",priorMount?priorMount:TWISTER_MOUNT)%4;
  for(auto &k:keys)pinMode(k.pin,INPUT_PULLUP);
  inputs.begin();
  initDisplay();
  line(h/2-18,"TWISTER",3,mint);
  line(h/2+22,"INICIANDO WI-FI",1);
  imu.begin();
  startNetwork();
  Serial.printf("B1/B2/B3=%d/%d/%d LT=%d RT=%d PSRAM=%u heap=%u\n",
      !digitalRead(42),!digitalRead(41),!digitalRead(40),inputs.value[1],inputs.value[13],ESP.getPsramSize(),ESP.getFreeHeap());
  drawUI();
  drawNavigation();
}
void loop(){
  for(int i=0;i<3;i++)keys[i].tick(i);
  inputs.tick();imu.tick();trackOrientation();
  networkTick();
  drawUI();
  drawNavigation();
  if(Serial.available()){
    char c=Serial.read();
    if((c=='m'||c=='d') && (!showingEffect||mapActive()) && canvas.getBuffer()){
      benchmarking=false;
      selectedPending=false;startSplash(MAP_STYLE);navMap.automatic=c=='d';
    }
    if(c=='l' && !showingEffect && canvas.getBuffer()){
      testingLiquid=true;startSplash(LIQUID_STYLE);
    }
    if(c=='f' && !showingEffect && canvas.getBuffer()){
      benchmarking=true;startSplash(0);
    }
    if(c=='w'&&!joining&&!scanning){
      WiFi.scanDelete();scanning=WiFi.scanNetworks(true,false,false,200)!=WIFI_SCAN_FAILED;
    }
    if(c=='?'){String data;statusJson(data);Serial.println(data);}
  }
  delay(1);
}
