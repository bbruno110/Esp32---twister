#pragma once
#include "Orientation.h"
enum Page{PAIR,DASH,CAL,ROTATE,PORTAL};
Page page=PAIR;
bool redraw=true,selectedPending=true;
bool benchmarking=false;
bool testingLiquid=false;
uint32_t lastUI=0,motoStart=0;
bool motoHome=false,portalLan=false;
OrientationFilter tilt;
bool autoRotate=true;
uint32_t orientationSample=0;
void go(Page dest){
  pairing.tries=0;portalLan=false;
  page=dest;showingEffect=false;redraw=true;
}
void selectEffect(uint8_t s){
  if(s!=style){style=s;prefs.putUChar("style",style);}
  selectedPending=true;
}
void applyOrientation(uint8_t r){
  if(rotation==r)return;
  rotation=r;orient();
  if(showingEffect){
    effectLabels();
    paintEffect(frameClock.phase,true);
  }else redraw=true;
  Serial.printf("Tela %u graus | %s | pagina %d\n",rotation*90,autoRotate?"auto":"fixa",int(page));
}
// Modo 4 = automático. Somente escolhas explícitas gravam preferências.
void rotateTo(uint8_t mode){
  autoRotate=mode==4;
  prefs.putBool("autoRot",autoRotate);
  if(!autoRotate){
    prefs.putUChar("rot",mode);
    applyOrientation(mode);
  }
  tilt.reset();redraw=true;
}
bool alignTop(){
  if(!imu.addr || imu.samples>=0 || tilt.stable<0 || millis()-orientationSample>150)return false;
  mounting=(rotation+4-tilt.stable)%4;
  prefs.putUChar("mount15",mounting);
  rotateTo(4);
  return true;
}
void trackOrientation(){
  if(!imu.addr || imu.fails || imu.samples>=0){
    tilt.reset();return;
  }
  if(imu.last==orientationSample)return;
  orientationSample=imu.last;
  int step=tilt.sample(imu.last,imu.get(0),imu.get(1),imu.get(2),imu.get(5));
  if(!autoRotate || liquidLocked() || mapActive())return;
  int r=tilt.target(mounting);
  if(r>=0)applyOrientation(r);
  else if(step)applyOrientation((rotation+4+step)%4);
}
void stepStyle(int delta){
  if(!selectedPending)selectEffect((activeStyle+STYLE_COUNT+delta)%STYLE_COUNT);
  selectedPending=false;startSplash(style);
}
void pilotMode(bool active){
  mapForward=mapReverse=false;
  navMap.automatic=active;
  navMap.blocked=navMap.brake=false;
  navMap.settle=0;
  if(!active){navMap.speed=navMap.kph=0;}
}
void press(int b,bool hold=false){
  benchmarking=testingLiquid=false;
  Serial.printf("B%d %s\n",b+1,hold?"longo":"curto");
  if(mapActive()){
    if(b==0){
      if(hold)navMap.angled=!navMap.angled;
      else if(navMap.automatic)go(PAIR);
      else pilotMode(true);
    }else if(navMap.automatic){
      if(hold||b==2)stepStyle(b==1?1:-1);
      else pilotMode(false);
    }
    return;
  }
  if(showingEffect){
    if(b==0){go(PAIR);return;}
    if(liquidLocked()){
      if(b==2){selectedPending=false;stepStyle(hold?1:-1);}
      else if(hold)startSplash(LIQUID_STYLE);
      else if(!liquid.burst){liquid.add();effectName();}
      return;
    }
    stepStyle(b==1?1:-1);
    return;
  }
  if(page==PAIR){
    if(b==0){selectedPending=false;startSplash(style);}
    else if(b==1)go(hold?DASH:CAL);
    else go(hold?PORTAL:PAIR);
    return;
  }
  if(page==PORTAL){
    if(b==0)go(PAIR);
    else if(b==1){
      portalLan=false;
      pairing.open(esp_random(),millis(),hold);redraw=true;
    }else{
      pairing.tries=0;portalLan=!portalLan && WiFi.status()==WL_CONNECTED;redraw=true;
    }
    return;
  }
  if(page==CAL){
    if(b==2 && imu.samples<0)imu.calibrate();
    if(b!=2)go(PAIR);
    return;
  }
  if(b!=1){go(PAIR);return;}
  if(page==DASH)go(ROTATE);
  else if(page==ROTATE)rotateTo(autoRotate?0:rotation+1);
  else go(PAIR);
}
struct Key{
  int pin;
  bool raw=false,stable=false,held=false,pedal=false;
  uint32_t flip=0,down=0;
  bool lit(uint32_t now)const{return stable || (down!=0 && now-down<200);}
  uint32_t threshold(int b)const{
    if(mapActive())return b==0?2000:navMap.automatic&&b==1?800:0;
    if(liquidLocked()&&b!=0)return b==1?2000:800;
    if(!showingEffect && page==PORTAL && b==1)return 5000;
    if(!showingEffect && page==PAIR && b!=0)return 800;
    return 0;
  }
  void tick(int b){
    uint32_t now=millis();bool state=!digitalRead(pin);
    if(state!=raw){raw=state;flip=now;}
    if(stable!=state && now-flip>=30){
      stable=state;
      if(state){
        down=now;held=false;
        pedal=mapActive()&&!navMap.automatic&&b!=0;
        if(pedal){
          if(b==1)mapForward=true;else mapReverse=true;
          benchmarking=false;
        }
      }else if(pedal){
        if(b==1)mapForward=false;else mapReverse=false;
        pedal=false;
      }else if(!held){
        uint32_t limit=threshold(b);
        press(b,limit&&now-down>=limit);
      }
    }
    if(stable && state && !held && !pedal){
      uint32_t limit=threshold(b);
      if(limit&&now-down>=limit){held=true;press(b,true);}
    }
  }
} keys[]={{42},{41},{40}};

void showPortal(){
  if(!pairing.active(millis())){showQR(portalLan && WiFi.status()==WL_CONNECTED);return;}
  clearPanel();
  line(18,pairing.recovery?"TROCAR ADMINS":"ADMINISTRADOR",2,orange);
  line(h/2-58,"Codigo de uso unico",1);
  line(h/2-30,String(pairing.pin),3,mint);
  line(h/2+8,"192.168.4.1",2);
  line(h/2+37,pairing.recovery?"Substitui todos ao confirmar":"Valido por 90 segundos",1,orange);
}
void drawUI(){
  if(showingEffect){
    animate();
    if(testingLiquid){
      int64_t elapsed=frameClock.previous-frameClock.start;
      if(elapsed>=13*FrameClock::second){
        testingLiquid=false;go(page);Serial.println("Fim do teste de liquido");
      }else if(!liquid.burst){
        int fills=(liquid.count-Liquid::initial)/Liquid::batch;
        int due=liquid.count==Liquid::capacity?10:3+fills;
        if(elapsed>=due*FrameClock::second){liquid.add();effectName();}
      }
    }
    // Ensaio solicitado pela USB. Não muda o efeito salvo nem grava na flash.
    if(benchmarking && frameClock.previous-frameClock.start>=7*FrameClock::second){
      if(activeStyle+1<STYLE_COUNT){
        startSplash(activeStyle+1);
        if(mapActive())navMap.automatic=true;
      }
      else{benchmarking=false;go(page);Serial.println("Fim do teste de FPS");}
    }
    return;
  }
  if(page==PAIR){
    static uint32_t checked=0;
    static bool connected=false;
    if(redraw || millis()-checked>=250){
      checked=millis();connected=WiFi.softAPgetStationNum()>0;
    }
    if(motoHome!=connected){motoHome=connected;redraw=true;}
    if(motoHome){
      uint32_t now=millis();
      if(!redraw&&now-lastUI<40)return;
      if(redraw)motoStart=now;
      lastUI=now;drawMoto(now-motoStart,redraw);redraw=false;
      return;
    }
  }
  if(page==PORTAL && pairing.pin && !pairing.active(millis())){
    pairing.pin=0;redraw=true;
  }
  bool full=redraw;
  if(!full && (millis()-lastUI<240 || (page!=DASH && page!=CAL)))return;
  lastUI=millis();redraw=false;
  if(page==PAIR){showQR(false);return;}
  if(page==PORTAL){showPortal();return;}
  if(full){
    clearPanel();
    line(14,page==DASH?"TWISTER / 08":page==CAL?"CALIBRAR IMU":"ORIENTACAO",2,mint);
    lcd.drawFastHLine(20,42,w-40,0x21A6);
    line(h-45,page==CAL?"B3 CONFIRMA  /  B1 SAI":"B1 VOLTA AO INICIO",1,dim);
  }
  if(page==ROTATE){
    line(h/2-55,String(rotation*90)+" graus",3,orange);
    line(h/2-8,autoRotate?"AUTOMATICO":"FIXO",2,mint);
    line(h/2+28,"AUTO   0   90   180   270",1,dim);return;
  }
  if(!canvas.getBuffer())return;
  auto &c=canvas;c.fillScreen(ink);
  if(page==DASH){
    for(int b=0;b<2;b++){
      int x=b?150:42,dir=b?1:-1;
      auto color=inputs.value[b?13:1]?mint:0x42CB;
      c.fillTriangle(x+dir*24,18,x,1,x,35,color);
      c.fillRect(b?128:42,12,22,13,color);
    }
    center(c,43,String(inputs.flashes[0])+"   /   "+String(inputs.flashes[1]),2,paper);
    center(c,69,imu.addr?"Z  "+String(imu.get(2),2)+" g":"SEM MPU6050",2,imu.addr?mint:orange);
    center(c,95,WiFi.status()==WL_CONNECTED?WiFi.localIP().toString():"AP  192.168.4.1",1,dim);
  }else{
    center(c,1,"Deite a base e nao mova",1,dim);
    for(int i=0;i<3;i++)center(c,17+i*21,String("XYZ"[i])+"  "+(imu.addr?String(imu.get(i),3):"--")+" g",2,paper);
    center(c,88,!imu.addr?String("Sem sensor"):imu.samples>=0?String(imu.samples/2)+" %":imu.result,2,mint);
  }
  blit((h-AH)/2-5);
}
