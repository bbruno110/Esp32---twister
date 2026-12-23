#pragma once
#include <Adafruit_ST7789.h>
#include <Adafruit_GFX.h>
#include "qrcodegen.h"
#include "FrameClock.h"
#include "Liquid.h"
#include "Minimap.h"
#include "Orientation.h"

Adafruit_ST7789 lcd(&SPI,10,9,8);
constexpr uint16_t ink=0x0862, paper=0xFFFF, mint=0x4FD7, dim=0x9D15, orange=0xFC67, blue=0x4DBF;
constexpr int AW=192, AH=108;
GFXcanvas16 canvas(AW,AH);
const char *const styles[]={"REDLINE","ORBITA","HORIZONTE","LIQUIDO","TUNEL","RADAR","MINIMAPA"};
constexpr uint8_t STYLE_COUNT=sizeof(styles)/sizeof(styles[0]);
constexpr uint8_t LIQUID_STYLE=3,MAP_STYLE=6;
Minimap navMap;
static_assert(Minimap::width==AW && Minimap::height/2<=AH);
static_assert(Liquid::size*Liquid::size<=AW*AH);
uint8_t mounting=TWISTER_MOUNT;
uint8_t rotation=0, style=0;
String apName,apKey,lanKey;
int w,h;
bool footerDirty=true;
void clearPanel(){
  lcd.fillScreen(ink);
  footerDirty=true;
}

void center(Adafruit_GFX &g,int y,String msg,int size,uint16_t color){
  g.setTextSize(size); g.setTextColor(color); g.setTextWrap(false);
  g.setCursor((g.width()-int(msg.length())*6*size)/2,y); g.print(msg);
}
void line(int y,String msg,int size=2,uint16_t color=paper){
  center(lcd,y,msg,size,color);
}
void orient(){
  lcd.setRotation(rotation); w=lcd.width(); h=lcd.height();
  lcd.setTextWrap(false);
}
void initDisplay(){
  SPI.begin(12,-1,11,10);
  lcd.init(240,280,SPI_MODE0); lcd.setSPISpeed(40000000);
  orient();lcd.fillScreen(ink);
  Serial.printf("TFT ST7789 %dx%d SPI 40MHz | buffer %s\n",w,h,canvas.getBuffer()?"OK":"ERRO");
}
void showQR(bool lan){
  String host=lan?WiFi.localIP().toString():WiFi.softAPIP().toString();
  String payload=lan?"http://"+host+"/#"+lanKey:"WIFI:T:WPA;S:"+apName+";P:"+apKey+";;";
  static uint8_t work[qrcodegen_BUFFER_LEN_FOR_VERSION(6)],code[sizeof(work)];
  bool ok=qrcodegen_encodeText(payload.c_str(),work,code,qrcodegen_Ecc_MEDIUM,1,6,qrcodegen_Mask_AUTO,true);
  clearPanel();
  line(8,lan?"PORTAL  /  LAN":apName,2,mint);
  if(ok){
    int n=qrcodegen_getSize(code), scale=(h-84)/(n+8), sz=(n+8)*scale;
    int x=(w-sz)/2, y=26+(h-84-sz)/2;
    lcd.fillRect(x,y,sz,sz,paper);
    for(int row=0;row<n;row++)
      for(int col=0;col<n;col++) if(qrcodegen_getModule(code,col,row))
        lcd.fillRect(x+(col+4)*scale,y+(row+4)*scale,scale,scale,0);
    Serial.printf("QR %s %d modulos x %d px | http://%s/\n",lan?"LAN":"WiFi",n,scale,host.c_str());
  }
  line(h-57,host,2);
  line(h-36,lan?"PORTAL LOCAL":"SENHA  "+apKey,1,dim);
}
// Only send the changing part of the frame. The canvas is rebuilt on each pass.
void blit(int y,int left=0,int top=0,int width=AW,int height=AH){
  uint16_t *pixels=canvas.getBuffer()+top*AW;
  if(width!=AW){
    for(int i=0;i<height;i++)
      memmove(pixels+i*width,pixels+i*AW+left,width*sizeof(uint16_t));
  }
  lcd.startWrite(); lcd.setAddrWindow((w-AW)/2+left,y+top,width,height);
  lcd.writePixels(pixels,width*height); lcd.endWrite();
}
bool showingEffect=false;
uint8_t activeStyle=0;
FrameClock frameClock;
Liquid liquid;
LiquidUpdates liquidUpdates;
bool liquidSensor=false,ruptured=false;
bool mapActive(){return showingEffect && activeStyle==MAP_STYLE;}
bool mapForward=false,mapReverse=false;
bool liquidLocked(){return showingEffect && activeStyle==LIQUID_STYLE;}
int effectHeight(){return activeStyle==LIQUID_STYLE ? Liquid::size : AH;}
void effectHeader(bool full=true){
  if(activeStyle==MAP_STYLE)return;
  auto &c=canvas;
  c.fillRect(full?0:96,0,full?AW:48,16,ink);
  c.setTextWrap(false);c.setTextSize(2);
  if(full){c.setCursor(0,0);c.setTextColor(paper);c.print("TWISTER");}
  c.setCursor(96,0);c.setTextColor(mint);
  if(frameClock.fps>0)c.print(frameClock.fps,1);
  else c.print("--.-");
  int y=(h-effectHeight())/2-31;
  if(full){
    c.setCursor(144,0);c.print(" FPS");
    blit(y,0,0,AW,16);
  }else blit(y,96,0,48,16);
}
void effectName(){
  int y=(h+effectHeight())/2+8;
  liquidSensor=imu.addr!=0;
  lcd.fillRect(0,y,w,16,ink);
  if(liquidLocked()){
    String level=String(liquid.count*100/Liquid::capacity)+"%";
    ruptured=liquid.burst && liquid.age>=Liquid::rupture;
    String label=liquid.burst?(ruptured?"ROMPEU!":"SOB PRESSAO"):String(liquidSensor?"LIQUIDO  ":"SEM IMU  ")+level;
    line(y,label,2,liquid.burst||liquid.count==Liquid::capacity?orange:mint);
  }
  else line(y,styles[activeStyle],2,mint);
}
void effectLabels(){
  clearPanel();
  if(activeStyle==MAP_STYLE){
    line((h-Minimap::height)/2-19,"SIM  /  B1 2s VISTA  /  B2 0.8s PROX",1,mint);
    return;
  }
  effectHeader();effectName();
  if(liquidLocked())line((h-Liquid::size)/2-12,"B3 0.8s PROX  /  B2 2s RESET",1,dim);
}
void startSplash(uint8_t index){
  if(!canvas.getBuffer())return;
  activeStyle=index;showingEffect=true;
  if(liquidLocked())liquid.reset();
  if(index==MAP_STYLE){
    auto *memory=navMap.city;
    if(!memory)memory=static_cast<uint8_t*>(ps_malloc(Minimap::side*Minimap::side));
    navMap.build(memory,esp_random());
    mapForward=mapReverse=false;navMap.automatic=true;
  }
  frameClock=FrameClock{};
  effectLabels();
  frameClock.reset(esp_timer_get_time());
}
void paintEffect(float t,bool full){
  if(activeStyle==MAP_STYLE){
    if(!navMap.city){if(full)line(h/2-8,"SEM PSRAM",2,orange);return;}
    constexpr int half=Minimap::height/2;
    for(int top:{0,half}){
      navMap.draw(canvas.getBuffer(),top);
      blit((h-Minimap::height)/2+top,0,0,AW,half);
    }
    return;
  }
  if(activeStyle==LIQUID_STYLE){
    if(liquidSensor!=(imu.addr!=0) || (liquid.burst && !ruptured && liquid.age>=Liquid::rupture))effectName();
    liquid.render(canvas.getBuffer(),t);
    lcd.startWrite();
    liquidUpdates.update(canvas.getBuffer(),full,[](int x,int y,int width,int height,uint16_t *pixels){
      lcd.setAddrWindow((w-Liquid::size)/2+x,(h-Liquid::size)/2+y,width,height);
      lcd.writePixels(pixels,width*height);
    });
    lcd.endWrite();
    return;
  }
  auto &c=canvas; c.fillScreen(ink);
  float sweep=0.5f-0.5f*cosf(6.2831853f*t);
  if(activeStyle==0){
    for(int i=0;i<=40;i++){
      float a=(i-20)*0.065f, x=sinf(a),y=cosf(a);
      int r=i%5==0?58:65;
      uint16_t color=i<=40*sweep?(i>32?orange:mint):0x21A6;
      for(int j=0;j<3;j++)c.drawLine(95+j+r*x,94-r*y,95+j+76*x,94-76*y,color);
    }
    float a=(sweep-.5f)*2.6f;
    c.fillTriangle(92,92,100,92,96+58*sinf(a),92-58*cosf(a),orange);
    c.fillCircle(96,92,6,paper);
  }else if(activeStyle==1){
    for(int i=0;i<3;i++){
      int r=26+i*12;
      c.drawCircle(96,54,r,0x21A6);
      for(int j=0;j<18;j++){
        float a=(i+2)*6.2831853f*t+i*2-j*.085f;
        c.fillCircle(96+r*cosf(a),54+r*sinf(a),j<4?3:1,i==0?paper:i==1?blue:mint);
      }
    }
    c.fillCircle(96,54,6+sweep*7,mint);
  }else if(activeStyle==2){
    c.fillCircle(96,37,19,orange);
    for(int i=26;i<57;i+=5)c.drawFastHLine(74,i,44,ink);
    for(int i=-6;i<=6;i++)c.drawLine(96,56,96+i*40,107,i==-1||i==1?mint:0x1A71);
    for(int i=0;i<11;i++){
      float z=fmodf(i*.1f+t*2,1.f);
      c.drawFastHLine(0,56+51*z*z,AW,0x2372);
    }
    for(int s:{-1,1}) for(int i=0;i<7;i++){
      int x=96+s*(25+i*11),b=8+((i*37)%29);
      c.fillRect(x-4,56-b,9,b,0x19AB);
      c.drawFastVLine(x,59-b,4,blue);
    }
  }else if(activeStyle==4){
    // Túnel de hexágonos. Anéis distantes são menores e menos luminosos.
    constexpr uint16_t glow[]={0x1167,0x1A71,0x2B78,blue,mint,paper};
    for(int i=0;i<12;i++){
      float z=fmodf((i+1.f)/12+2*t,1.f);
      float r=4+114*z*z;
      float a=t*6.2831853f+z*1.5f;
      float x=96+(1-z)*23*sinf(6.2831853f*t),y=54+(1-z)*14*cosf(6.2831853f*t);
      int px=x+r*cosf(a),py=y+r*sinf(a);
      for(int j=1;j<=6;j++){
        float b=a+j*1.04719755f;
        int nx=x+r*cosf(b),ny=y+r*sinf(b);
        c.drawLine(px,py,nx,ny,glow[int(z*6)]);
        if(z>.55f)c.fillCircle(nx,ny,1,orange);
        px=nx;py=ny;
      }
    }
  }else{
    constexpr uint16_t trail[]={0x0904,0x0966,0x09C7,0x0A29,0x0ACA,0x0B6D,0x14B0,0x2D93};
    float a=t*12.566371f;
    for(int j=63;j>=0;j--){
      float b=a-j*.018f;
      c.drawLine(96,54,96+50*cosf(b),54+50*sinf(b),trail[7-j/8]);
    }
    for(int i=1;i<=3;i++)c.drawCircle(96,54,i*17,0x24AF);
    c.drawFastHLine(45,54,103,0x24AF);c.drawFastVLine(96,3,103,0x24AF);
    for(int i=0;i<8;i++){
      float b=i*2.4f,r=12+(i*17)%35;
      float age=fmodf(a-b+18.849556f,6.2831853f);
      int x=96+r*cosf(b),y=54+r*sinf(b);
      c.fillCircle(x,y,age<1?2:1,age<1?orange:0x2592);
      if(age<1)c.drawCircle(x,y,3+age*6,age<.5f?paper:mint);
    }
    c.drawLine(96,54,96+51*cosf(a),54+51*sinf(a),mint);
    c.fillCircle(96,54,3,paper);
  }
  int y=(h-AH)/2;
  if(activeStyle==0)blit(y,18,15,156,86);
  else if(activeStyle==1 || activeStyle==5)blit(y,40,0,112,108);
  else if(activeStyle==4)blit(y,24,0,144,AH);
  else if(activeStyle==2 && !full)blit(y,0,56,AW,52);
  else blit(y);
}
void animate(){
  if(!frameClock.due(esp_timer_get_time()))return;
  if(activeStyle==LIQUID_STYLE){
    liquid.step(frameClock.dt,imu.get(0),imu.get(1),imu.get(5),mounting,rotation,imu.addr && !imu.fails,imu.get(2));
  }
  if(activeStyle==MAP_STYLE){
    float lateral=imu.fails?0:Minimap::lateral(imu.get(0),imu.get(1),mounting,rotation);
    if(navMap.city)navMap.drive(frameClock.dt,mapForward,mapReverse,lateral,imu.addr!=0);
  }
  paintEffect(frameClock.phase,!frameClock.report);
  if(frameClock.sent(esp_timer_get_time())){
    effectHeader(false);
    Serial.printf("Loop %s | %.1f fps\n",styles[activeStyle],frameClock.fps);
  }
}
