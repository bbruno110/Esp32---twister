#pragma once
#include "Orientation.h"
enum Page{PAIR,DASH,CAL,ROTATE,PORTAL};
Page page=PAIR;
bool redraw=true,selectedPending=true;
bool benchmarking=false;
bool testingLiquid=false;
uint32_t lastUI=0;
OrientationFilter tilt;
bool autoRotate=true;
uint32_t orientationSample=0;
void go(Page dest){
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
  if(!autoRotate || liquidLocked())return;
  int r=tilt.target(mounting);
  if(r>=0)applyOrientation(r);
  else if(step)applyOrientation((rotation+4+step)%4);
}
void press(int b,bool hold=false){
  benchmarking=testingLiquid=false;
  Serial.printf("B%d %s\n",b+1,hold?"longo":"curto");
  if(b==0){
    if(showingEffect)go(DASH);
    else if(page==PAIR){selectedPending=false;startSplash(style);}
    else go(Page((page+1)%5));
    return;
  }
  if(b==2){
    if(liquidLocked()){
      if(hold)startSplash(LIQUID_STYLE);
      else if(!liquid.burst){liquid.add();effectName();}
    }else if(showingEffect&&!hold)go(page);
    else go(PAIR);
    return;
  }
  if(showingEffect){
    if(!selectedPending)selectEffect((activeStyle+1)%STYLE_COUNT);
    selectedPending=false;startSplash(style);return;
  }
  switch(page){
    case PAIR:go(PORTAL);break;
    case DASH:selectedPending=false;startSplash(style);break;
    case CAL:if(imu.samples<0)imu.calibrate();break;
    case ROTATE:rotateTo(autoRotate?0:rotation+1);break;
    case PORTAL:go(PAIR);break;
  }
}
struct Key{
  int pin;
  bool raw=false,stable=false,held=false;
  uint32_t flip=0,down=0;
  void tick(int b){
    uint32_t now=millis();bool state=!digitalRead(pin);
    if(state!=raw){raw=state;flip=now;}
    if(stable!=state && now-flip>=30){
      stable=state;
      if(state){held=false;down=now;}
      else if(!held)press(b);
    }
    if(b==2&&stable&&!held&&now-down>=(liquidLocked()?2000u:800u)){held=true;press(b,true);}
  }
} keys[]={{42},{41},{40}};

void showPortal(){
  if(WiFi.status()==WL_CONNECTED){showQR(true);return;}
  lcd.fillScreen(ink);line(14,"PORTAL",2,mint);
  line(h/2-54,"Entre na rede",2);line(h/2-22,apName,2,mint);
  line(h/2+8,"Senha  "+apKey,2);
  line(h/2+44,"192.168.4.1",2,orange);line(h-25,"B2  VOLTAR AO QR",1,dim);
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
      if(activeStyle+1<STYLE_COUNT)startSplash(activeStyle+1);
      else{benchmarking=false;go(page);Serial.println("Fim do teste de FPS");}
    }
    return;
  }
  bool full=redraw;
  if(!full && (millis()-lastUI<240 || (page!=DASH && page!=CAL)))return;
  lastUI=millis();redraw=false;
  if(page==PAIR){showQR(false);return;}
  if(page==PORTAL){showPortal();return;}
  if(full){
    lcd.fillScreen(ink);
    line(14,page==DASH?"TWISTER / 08":page==CAL?"CALIBRAR IMU":"ORIENTACAO",2,mint);
    lcd.drawFastHLine(20,42,w-40,0x21A6);
    line(h-43,page==CAL?"B2  CALIBRAR":page==DASH?"B2  VER EFEITO":"B2  MUDAR MODO",2);
    line(h-17,"B1  TELA   B2  ACAO   B3  INICIO",1,dim);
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
