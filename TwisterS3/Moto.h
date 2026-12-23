#pragma once

// Ciclo fictício. Não lê o chicote nem altera os valores dos instrumentos reais.
struct MotoFrame {
  int speed,gear,rpm,fuel,signal;
  static MotoFrame sample(uint32_t ms){
    float t=(ms%26000)/1000.f;
    float phase=fminf(1,fmaxf(0,t<16?(t-2)/14:(24-t)/8));
    float kmh=126*phase*phase*(3-2*phase);
    int v=lroundf(kmh);
    int g=v==0?0:v<25?1:v<48?2:v<71?3:v<100?4:5;
    constexpr int ratios[]={0,235,153,114,87,72};
    int revs=g?1450+v*ratios[g]:1250+int(85*sinf(7*t));
    return {v,g,revs,6-int(kmh/42),ms%800<400?(t<4?-1:t>20?1:0):0};
  }
};

void drawMoto(uint32_t elapsed,bool full){
  if(!canvas.getBuffer())return;
  auto d=MotoFrame::sample(elapsed);
  auto &c=canvas;
  if(full){
    clearPanel();
    line(12,"TWISTER",3,paper);
    line(41,"PAINEL  /  SIMULACAO",1,mint);
    line(h-43,"B3 LONGO  /  QR E PORTAL",1,dim);
  }
  c.fillScreen(ink);c.setTextWrap(false);
  for(int i=0;i<36;i++){
    int top=25-i/3;
    uint16_t color=i>=30?0xFA28:i>=24?orange:mint;
    c.fillRect(6+i*5,top,4,35-top,i*11000<d.rpm*36?color:0x21A6);
    if(i%6==0){
      c.setTextSize(1);c.setTextColor(dim);c.setCursor(6+i*5,top-10);
      c.print(i/3);
    }
  }
  for(int side:{-1,1}){
    int x=side<0?13:179;
    uint16_t color=d.signal==side?0x4FE4:0x21A6;
    c.fillTriangle(x+10*side,5,x,0,x,10,color);
    c.fillRect(x-(side>0?10:0),3,10,5,color);
  }
  c.fillRoundRect(5,46,34,40,6,d.gear?0x1949:0x12C7);
  c.setTextSize(3);c.setTextColor(d.gear?paper:mint);
  c.setCursor(14,55);
  if(d.gear)c.print(d.gear);else c.print('N');
  c.setTextColor(paper);c.setTextSize(6);
  c.setCursor(150-(d.speed>=100?108:d.speed>=10?72:36),45);c.print(d.speed);
  c.setTextSize(1);c.setTextColor(mint);c.setCursor(158,78);c.print("km/h");
  c.setTextColor(dim);c.setCursor(6,99);c.print(d.rpm);c.print(" RPM");
  c.setCursor(114,99);c.print("E");c.setCursor(182,99);c.print("F");
  for(int i=0;i<6;i++)c.fillRect(124+i*9,99,7,7,i<d.fuel?blue:0x21A6);
  blit((h-AH)/2-2);
}
