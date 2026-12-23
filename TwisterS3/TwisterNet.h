#pragma once
WebServer web(80);
DNSServer dns;
String savedName,savedPass,tryingName,tryingPass;
bool joining=false,online=false,scanning=false;
uint32_t joinTime=0,retryAt=0;
String netState="Aguardando rede",scanResult="[]";
String secret(const char* name,int len){
  String v=prefs.getString(name,"");
  if(v.length()!=len){
    const char digits[]="abcdefghijkmnpqrstuvwxyz23456789";
    v="";
    while(v.length()<len)v+=digits[esp_random()%32];
    prefs.putString(name,v);
  }
  return v;
}
void joinNetwork(String name,String pass){
  WiFi.disconnect(false,false);
  joining=true;online=false;joinTime=millis();
  tryingName=name;tryingPass=pass;netState="Conectando";
  WiFi.begin(name.c_str(),pass.length()?pass.c_str():nullptr);
}
void statusJson(String &out){
  JsonDocument d;
  d["ap"]=apName;d["clients"]=WiFi.softAPgetStationNum();
  d["net"]=netState;d["online"]=online;d["joining"]=joining;
  d["ssid"]=joining?tryingName:online?savedName:String("");
  d["ip"]=online?WiFi.localIP().toString():String("");
  d["scan"]=scanning;d["rot"]=rotation;d["style"]=style;d["playing"]=showingEffect;
  d["autoRot"]=autoRotate;d["canAlign"]=tilt.stable>=0;d["mount"]=mounting;
  d["showingEffect"]=showingEffect;d["activeStyle"]=activeStyle;
  d["rotationLocked"]=liquidLocked();
  if(liquidLocked()){
    d["drops"]=liquid.count;d["capacity"]=Liquid::capacity;d["burst"]=liquid.burst;
  }
  d["page"]=int(page);d["fps"]=showingEffect?roundf(frameClock.fps*10)/10:0;d["uptime"]=millis()/1000;
  d["imu"]=imu.addr;d["cal"]=imu.result;d["samples"]=imu.samples;
  auto a=d["motion"].to<JsonArray>();
  if(imu.addr)for(int i=0;i<6;i++)a.add(roundf(imu.get(i)*1000)/1000);
  auto channels=d["channels"].to<JsonArray>();
  for(int i=0;i<16;i++){
    JsonObject o=channels.add<JsonObject>();o["pin"]=pins[i];o["on"]=inputs.enabled[i];
    if(!inputs.enabled[i])continue;
    o["v"]=inputs.value[i];
    if(inputs.blink(i))o["count"]=inputs.flashes[i==13];
    if(inputs.pulse(i)){o["count"]=(uint32_t)pulses[i==10].edges;o["hz"]=pulses[i==10].hz;}
  }
  serializeJson(d,out);
}
bool localAP(){return web.client().localIP()==WiFi.softAPIP();}
bool allowed(){
  web.sendHeader("Cache-Control","no-store");
  if((!localAP()&&web.header("X-Twister")!=lanKey) ||
     (web.method()==HTTP_POST && !web.hasHeader("X-Twister"))){
    web.send(403,"text/plain","Leia o QR do painel");return false;
  }
  return true;
}
void answer(String msg,int code=200){web.send(code,"text/plain; charset=utf-8",msg);}
void control(){
  if(!allowed())return;
  String action=web.arg("a"),value=web.arg("v");
  int v=value.toInt();
  if(action=="scan"){
    if(joining||scanning){answer("Wi-Fi ocupado",409);return;}
    WiFi.scanDelete();
    int r=WiFi.scanNetworks(true,false,false,200);
    if(r==WIFI_SCAN_FAILED){answer("Busca indisponível",503);return;}
    scanning=true;scanResult="[]";answer("Buscando redes");return;
  }
  if(action=="join"||action=="forget"){
    if(!localAP()){answer("Conecte-se ao ponto de acesso do painel",403);return;}
    if(scanning){answer("Aguarde a busca",409);return;}
    if(action=="forget"){
      prefs.remove("wifi");savedName=savedPass=tryingPass=tryingName="";
      online=joining=false;WiFi.disconnect(false,true);netState="Aguardando rede";
      if(page==PORTAL)redraw=true;
      answer("Rede removida");return;
    }
    String pass=web.arg("pass");
    if(value.isEmpty()||value.length()>32||pass.length()>63||(pass.length()&&pass.length()<8)){
      answer("Verifique o nome e a senha",400);return;
    }
    answer("Conectando ao Wi-Fi");joinNetwork(value,pass);return;
  }
  if(action=="cal"){
    if(!imu.addr){answer("Sensor ausente",409);return;}
    imu.calibrate();
    if(imu.samples<0){answer("Deite a placa para calibrar o sensor",409);return;}
    answer("Mantenha a placa imóvel");return;
  }
  if(value!=String(v)||v<0){answer("Valor inválido",400);return;}
  if((action=="rot" || action=="align") && liquidLocked()){
    answer("Saia de Líquido para mudar a orientação",409);return;
  }
  if(action=="align"){
    if(!alignTop()){answer("Mantenha a placa em pé e estável",409);return;}
    answer("Topo salvo. Rotação automática ativa");return;
  }
  if(action=="rot"&&v<=4){
    rotateTo(v);
  }
  else if(action=="style"&&v<STYLE_COUNT){selectEffect(v);answer("Salvo. B1 no QR ou B2 no efeito");return;}
  else if(action=="input"&&v<16&&web.arg("verified")=="1"){
    if(!inputs.enable(v,web.arg("on")=="1")){answer("Entrada indisponível",409);return;}
  }else{answer("Opção inválida",400);return;}
  answer("Aplicado");
}
void startNetwork(){
  WiFi.persistent(false);WiFi.mode(WIFI_AP_STA);WiFi.setAutoReconnect(false);
  char suffix[16];snprintf(suffix,sizeof(suffix),"Twister-%02X%02X",uint8_t(ESP.getEfuseMac()>>32),uint8_t(ESP.getEfuseMac()>>40));
  apName=suffix;apKey=secret("access",12);lanKey=secret("lan",20);
  bool ok=WiFi.softAP(apName.c_str(),apKey.c_str());
  Serial.printf("AP %s %s\n",apName.c_str(),ok?"OK":"FALHOU");
  dns.start(53,"*",WiFi.softAPIP());
  const char* headers[]={"X-Twister"};web.collectHeaders(headers,1);
  web.on("/",HTTP_GET,[]{
    web.sendHeader("Cache-Control","no-store");web.sendHeader("X-Frame-Options","DENY");
    web.send_P(200,"text/html; charset=utf-8",portal);
  });
  web.on("/api/status",HTTP_GET,[]{
    if(allowed()){String s;statusJson(s);web.send(200,"application/json",s);}
  });
  web.on("/api/networks",HTTP_GET,[]{if(allowed())web.send(200,"application/json",scanResult);});
  web.on("/api/set",HTTP_POST,control);
  web.onNotFound([]{
    if(!localAP()){answer("404",404);return;}
    web.sendHeader("Location","http://192.168.4.1/");web.send(302,"text/plain","");
  });
  web.enableDelay(false);
  web.begin();
  JsonDocument cfg;
  if(!deserializeJson(cfg,prefs.getString("wifi","{}"))){
    savedName=cfg["ssid"]|"";savedPass=cfg["pass"]|"";
  }
  if(savedName.length())joinNetwork(savedName,savedPass);
}
void networkTick(){
  dns.processNextRequest();web.handleClient();
  uint32_t now=millis();
  if(scanning){
    int n=WiFi.scanComplete();
    if(n!=WIFI_SCAN_RUNNING){
      JsonDocument d;auto list=d.to<JsonArray>();
      for(int i=0;i<n && list.size()<32;i++){
        String s=WiFi.SSID(i);if(!s.length())continue;
        bool duplicate=false;
        for(JsonObject prev:list)if(prev["name"]==s){duplicate=true;break;}
        if(duplicate)continue;
        auto obj=list.add<JsonObject>();obj["name"]=s;obj["rssi"]=WiFi.RSSI(i);
        obj["open"]=WiFi.encryptionType(i)==WIFI_AUTH_OPEN;
      }
      serializeJson(d,scanResult);WiFi.scanDelete();scanning=false;
      Serial.printf("Busca Wi-Fi: %d APs, %u SSIDs\n",n,(unsigned)list.size());
    }
  }
  bool connected=WiFi.status()==WL_CONNECTED && WiFi.localIP()!=IPAddress(0,0,0,0);
  if(joining){
    if(connected && WiFi.SSID()==tryingName){
      joining=false;online=true;netState="Conectado";
      if(savedName!=tryingName||savedPass!=tryingPass){
        savedName=tryingName;savedPass=tryingPass;
        JsonDocument cfg;cfg["ssid"]=savedName;cfg["pass"]=savedPass;
        String data;serializeJson(cfg,data);
        if(!prefs.putString("wifi",data))netState="Conectado sem salvar";
      }
      Serial.println("Wi-Fi conectado");
      if(page==PORTAL)redraw=true;
    }else if(now-joinTime>20000){
      WiFi.disconnect(false,false);joining=false;netState="Falha na conexão";
      tryingPass="";retryAt=now+60000;
    }
  }else if(online&&!connected){
    online=false;netState="Sem sinal";retryAt=now+10000;
    if(page==PORTAL)redraw=true;
  }else if(!online&&!scanning&&savedName.length()&&int32_t(now-retryAt)>=0){
    joinNetwork(savedName,savedPass);
  }
}
