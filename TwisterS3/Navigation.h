#pragma once

// Cada item corresponde a um botão lógico. Na montagem, B3 fica junto ao LCD.
const char *keyAction(int b){
  if(mapActive()){
    if(b==0){
      if(keys[0].stable&&keys[0].held)return navMap.angled?"2.5D":"2D";
      return navMap.automatic?"INICIO":"AUTO";
    }
    if(navMap.automatic)return b==1?"DIRIGIR":"ANTERIOR";
    if(mapForward && mapReverse)return "FREIO";
    if(b==1)return navMap.speed<0?"FREIO/AV":"ACELERAR";
    return navMap.speed>0?"FREIO/RE":"RE";
  }
  if(showingEffect){
    if(b==0)return "INICIO";
    if(liquidLocked()){
      if(b==2)return "ANTERIOR";
      if(liquid.burst)return "2s RESET";
      return liquid.count==Liquid::capacity?"+PRESSAO":"+AGUA";
    }
    if(b==1)return selectedPending?"ABRIR":"PROXIMO";
    return "ANTERIOR";
  }
  if(page==PAIR)return b==0?"ANIMACOES":b==1?"CALIBRAR":"INICIO";
  if(page==PORTAL)return b==0?"INICIO":b==1?"COD ADM":portalLan||WiFi.status()!=WL_CONNECTED?"QR WIFI":"QR LAN";
  if(page==CAL && b==2)return imu.samples>=0?"MEDINDO":"OK";
  if(page==DASH && b==1)return "ORIENTAR";
  if(page==ROTATE && b==1)return "MODO";
  return "INICIO";
}

// O mapa deixa 24 px livres em paisagem. O rodapé ocupa os últimos 22.
// Reutiliza o canvas apenas depois do envio completo da imagem do efeito.
void drawNavigation(){
  constexpr uint16_t colors[]={0xFB56,0x47EE,0xFA08};
  static const char *prior[3]={};
  static bool wasLit[3]={};
  uint32_t now=millis();
  for(int b=0;b<3;b++){
    const char *label=keyAction(b);
    bool lit=keys[b].lit(now);
    if(!footerDirty && wasLit[b]==lit && prior[b]==label)continue;
    wasLit[b]=lit;prior[b]=label;
    int slot=2-b,x=slot*w/3,width=(slot+1)*w/3-x;
    uint16_t color=colors[b],bg=lit?color:0x10E6;
    uint16_t fg=lit?(b==2?paper:ink):paper;
    if(!canvas.getBuffer()){
      lcd.fillRect(x,h-22,width-1,21,bg);
      lcd.setCursor(x+2,h-15);lcd.setTextSize(1);lcd.setTextColor(fg);
      lcd.print('B');lcd.print(b+1);lcd.print(' ');lcd.print(label);
      continue;
    }
    auto &c=canvas;
    c.fillRect(0,0,width,22,ink);
    c.fillRoundRect(1,0,width-2,21,4,bg);
    c.fillRoundRect(3,2,18,17,3,lit?ink:color);
    c.setTextSize(1);c.setTextWrap(false);
    c.setCursor(6,7);c.setTextColor(lit?color:(b==2?paper:ink));
    c.print('B');c.print(b+1);
    c.setTextColor(fg);
    c.setCursor(22+(width-22-int(strlen(label))*6)/2,7);
    c.print(label);
    uint16_t *pixels=c.getBuffer();
    for(int j=1;j<22;j++)memmove(pixels+j*width,pixels+j*AW,width*2);
    lcd.startWrite();lcd.setAddrWindow(x,h-22,width,22);
    lcd.writePixels(pixels,width*22);lcd.endWrite();
  }
  footerDirty=false;
}
