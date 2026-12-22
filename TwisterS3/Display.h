#pragma once
#include <Adafruit_ST7789.h>
#include <Adafruit_GFX.h>
#include "qrcodegen.h"

Adafruit_ST7789 lcd(&SPI,10,9,8);
constexpr uint16_t ink=0x0862, paper=0xFFFF, mint=0x4FD7, dim=0x9D15, orange=0xFC67, blue=0x4DBF;
constexpr int AW=192, AH=108;
GFXcanvas16 canvas(AW,AH);
const char *styles[]={"REDLINE","ORBITA","HORIZONTE"};
uint8_t rotation=0, style=0;
String apName,apKey,lanKey;
int w,h;

void center(Adafruit_GFX &g,int y,String msg,int size,uint16_t color){
  g.setTextSize(size); g.setTextColor(color); g.setTextWrap(false);
  g.setCursor((g.width()-int(msg.length())*6*size)/2,y); g.print(msg);
}
void line(int y,String msg,int size=2,uint16_t color=paper){
  center(lcd,y,msg,size,color);
}
void orient(){
  lcd.setRotation(rotation); w=lcd.width(); h=lcd.height();
  lcd.fillScreen(ink); lcd.setTextWrap(false);
}
void initDisplay(){
  SPI.begin(12,-1,11,10);
  lcd.init(240,280,SPI_MODE0); lcd.setSPISpeed(40000000);
  orient();
  Serial.printf("TFT ST7789 %dx%d SPI 40MHz | buffer %s\n",w,h,canvas.getBuffer()?"OK":"ERRO");
}
void showQR(bool lan){
  String host=lan?WiFi.localIP().toString():WiFi.softAPIP().toString();
  String payload=lan?"http://"+host+"/#"+lanKey:"WIFI:T:WPA;S:"+apName+";P:"+apKey+";;";
  static uint8_t work[qrcodegen_BUFFER_LEN_FOR_VERSION(6)],code[sizeof(work)];
  bool ok=qrcodegen_encodeText(payload.c_str(),work,code,qrcodegen_Ecc_MEDIUM,1,6,qrcodegen_Mask_AUTO,true);
  lcd.fillScreen(ink);
  line(8,lan?"PORTAL  /  LAN":apName,2,mint);
  if(ok){
    int n=qrcodegen_getSize(code), scale=(h-68)/(n+8), sz=(n+8)*scale;
    int x=(w-sz)/2, y=26+(h-68-sz)/2;
    lcd.fillRect(x,y,sz,sz,paper);
    for(int row=0;row<n;row++)
      for(int col=0;col<n;col++) if(qrcodegen_getModule(code,col,row))
        lcd.fillRect(x+(col+4)*scale,y+(row+4)*scale,scale,scale,0);
    Serial.printf("QR %s %d modulos x %d px | http://%s/\n",lan?"LAN":"WiFi",n,scale,host.c_str());
  }
  line(h-38,host,2);
  line(h-16,lan?"B3  VOLTAR AO WI-FI":"SENHA  "+apKey+"   B3  PORTAL",1,dim);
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
bool playing=false,showingEffect=false;
uint8_t activeStyle=0;
int64_t started,nextFrame;
unsigned frames=0;
float fps=0;
float lastPhase=0;
void effectLabels(){
  lcd.fillScreen(ink);
  line((h-AH)/2-36,"TWISTER",3,paper);
  line((h+AH)/2+14,styles[activeStyle],2,mint);
  line(h-17,"B1  PROXIMO   B2  TELA   B3  VOLTAR",1,dim);
}
void startSplash(){
  if(!canvas.getBuffer())return;
  activeStyle=style;showingEffect=true;
  effectLabels();lastPhase=0;
  playing=true; frames=0; started=nextFrame=esp_timer_get_time();
}
void paintEffect(float t,bool full){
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
  }else{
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
  }
  int y=(h-AH)/2;
  if(activeStyle==0)blit(y,18,15,156,86);
  else if(activeStyle==1)blit(y,40,0,112,108);
  else if(!full)blit(y,0,56,AW,52);
  else blit(y);
}
void animate(){
  int64_t now=esp_timer_get_time();
  if(now<nextFrame)return;
  float t=(now-started)/3000000.f;
  if(t>=1){
    playing=false; fps=frames*1000000.f/(now-started);
    Serial.printf("Splash %s | %u quadros | %.1f fps\n",styles[activeStyle],frames,fps); return;
  }
  lastPhase=t;
  paintEffect(t,frames==0);
  frames++;
  nextFrame=started+(((now-started)*60/1000000)+1)*1000000/60+1;
}
