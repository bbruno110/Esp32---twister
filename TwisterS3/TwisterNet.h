#pragma once
#include <esp_wifi.h>
#include <esp_wifi_ap_get_sta_list.h>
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
uint64_t peerMac(){
  if(web.client().localIP()!=WiFi.softAPIP())return 0;
  wifi_sta_list_t stations{};
  wifi_sta_mac_ip_list_t pairs{};
  if(esp_wifi_ap_get_sta_list(&stations)!=ESP_OK ||
     esp_wifi_ap_get_sta_list_with_ip(&stations,&pairs)!=ESP_OK)return 0;
  uint32_t ip=web.client().remoteIP();
  for(int i=0;i<pairs.num;i++)if(ip && pairs.sta[i].ip.addr==ip){
    uint64_t id=0;
    for(uint8_t b:pairs.sta[i].mac)id=(id<<8)|b;
    return id;
  }
  return 0;
}
String phoneId(uint64_t mac){
  char buf[13];snprintf(buf,sizeof buf,"%012llX",(unsigned long long)mac);
  return String(buf);
}
int currentAdmin(){return phones.identify(peerMac(),web.header("X-Phone").c_str());}
void statusJson(String &out,int me=-1){
  JsonDocument d;
  d["ap"]=apName;d["clients"]=WiFi.softAPgetStationNum();
  d["admin"]=me>=0;d["limit"]=phones.limit;d["slots"]=phones.slots;d["registered"]=phones.count();
  if(me>=0){
    auto list=d["admins"].to<JsonArray>();
    for(auto &a:phones.admins)if(a.mac)list.add(phoneId(a.mac));
    d["self"]=phoneId(phones.admins[me].mac);
  }
  d["net"]=netState;d["online"]=online;d["joining"]=joining;
  d["ssid"]=me<0?String(""):joining?tryingName:online?savedName:String("");
  d["ip"]=me>=0&&online?WiFi.localIP().toString():String("");
  d["scan"]=scanning;d["rot"]=rotation;d["style"]=style;d["playing"]=showingEffect;
  d["autoRot"]=autoRotate;d["canAlign"]=tilt.stable>=0;d["mount"]=mounting;
  d["showingEffect"]=showingEffect;d["activeStyle"]=activeStyle;
  d["rotationLocked"]=liquidLocked()||mapActive();
  if(liquidLocked()){
    d["drops"]=liquid.count;d["capacity"]=Liquid::capacity;d["burst"]=liquid.burst;
  }
  if(showingEffect && activeStyle==MAP_STYLE){
    d["mapReady"]=navMap.city!=nullptr;
    d["mapSeed"]=navMap.seed;
    d["pilot"]=navMap.automatic;
    d["steer"]=navMap.steer;
    d["pointerDeg"]=lroundf(navMap.pointerAngle()*180/Minimap::pi);
    d["angled"]=navMap.angled;
    d["places"]=navMap.placeCount;
    d["blocked"]=navMap.blocked;
    d["reverse"]=navMap.speed<0;
    d["simKph"]=lroundf(navMap.kph);
    d["simMeters"]=lroundf(navMap.remaining);
    d["destination"]=navMap.back?"A":"B";
  }
  d["motoHome"]=motoHome && !showingEffect && page==PAIR;
  d["page"]=int(page);d["fps"]=showingEffect?roundf(frameClock.fps*10)/10:0;d["uptime"]=millis()/1000;
  auto buttons=d["buttons"].to<JsonArray>();
  auto actions=d["actions"].to<JsonArray>();
  auto recent=d["recent"].to<JsonArray>();
  uint32_t now=millis();
  for(int i=0;i<3;i++){
    buttons.add(keys[i].stable);
    actions.add(keyAction(i));
    recent.add(keys[i].down!=0 && now-keys[i].down<750);
  }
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
bool setCapacity(int limit){
  wifi_config_t cfg{};
  if(esp_wifi_get_config(WIFI_IF_AP,&cfg)!=ESP_OK)return false;
  cfg.ap.max_connection=limit;
  return esp_wifi_set_config(WIFI_IF_AP,&cfg)==ESP_OK;
}
void savePhones(const Phones &next){
  bool change=phones.limit!=next.limit;
  if(change&&!setCapacity(next.limit)){answer("Falha ao alterar limite",503);return;}
  if(prefs.putBytes("phones24",&next,sizeof next)!=sizeof next){
    if(change)setCapacity(phones.limit);
    answer("Falha ao salvar",503);return;
  }
  phones=next;answer("Acesso atualizado");
}
void control(){
  if(!allowed())return;
  String action=web.arg("a"),value=web.arg("v");
  int v=value.toInt();
  if(action=="pair"){
    uint64_t mac=peerMac();
    String token=web.header("X-Phone");
    if(!mac||!Phones::valid(token.c_str())){answer("Use o navegador na rede Twister",403);return;}
    bool recover=web.arg("replace")=="1";
    if(page!=PORTAL||showingEffect||recover!=pairing.recovery||value!=String(v)||!pairing.use(v,millis())){
      answer("Confira o código e o modo na tela do ESP",403);return;
    }
    Phones next=phones;
    if(!next.enroll(mac,token.c_str(),recover)){answer("Limite de administradores atingido",409);return;}
    go(PAIR);savePhones(next);return;
  }
  int me=currentAdmin();
  if(me<0){answer("Apenas administradores",403);return;}
  if(action=="limits"){
    String roles=web.arg("slots");
    Phones next=phones;
    if(value!=String(v)||roles!=String(roles.toInt())||
       !next.configure(v,roles.toInt(),WiFi.softAPgetStationNum())){
      answer("Confira os limites, conexões e administradores cadastrados",409);return;
    }
    savePhones(next);return;
  }
  if(action=="revoke"){
    Phones next=phones;
    uint64_t other=strtoull(value.c_str(),nullptr,16);
    if(value!=phoneId(other)||!next.revoke(me,other)){answer("Administrador inválido",409);return;}
    savePhones(next);return;
  }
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
  if(action=="pilot" && v<=1 && mapActive()){
    pilotMode(v!=0);
    answer(v?"Demonstração":"Direção manual");return;
  }
  if((action=="rot" || action=="align") && (liquidLocked()||mapActive())){
    answer("Saia do efeito para mudar a orientação",409);return;
  }
  if(action=="align"){
    if(!alignTop()){answer("Mantenha a placa em pé e estável",409);return;}
    answer("Topo salvo. Rotação automática ativa");return;
  }
  if(action=="rot"&&v<=4){
    rotateTo(v);
  }
  else if(action=="style"&&v<STYLE_COUNT){selectEffect(v);answer("Salvo. Use o rosa na tela inicial");return;}
  else if(action=="input"&&v<16&&web.arg("verified")=="1"){
    if(!inputs.enable(v,web.arg("on")=="1")){answer("Entrada indisponível",409);return;}
  }else{answer("Opção inválida",400);return;}
  answer("Aplicado");
}
void startNetwork(){
  WiFi.persistent(false);WiFi.mode(WIFI_AP_STA);WiFi.setAutoReconnect(false);
  char suffix[16];snprintf(suffix,sizeof(suffix),"Twister-%02X%02X",uint8_t(ESP.getEfuseMac()>>32),uint8_t(ESP.getEfuseMac()>>40));
  apName=suffix;apKey=secret("access",12);lanKey=secret("lan",20);
  Phones stored;
  if(prefs.getBytesLength("phones24")==sizeof stored &&
     prefs.getBytes("phones24",&stored,sizeof stored)==sizeof stored &&
     stored.configure(stored.limit,stored.slots,0))phones=stored;
  bool ok=WiFi.softAP(apName.c_str(),apKey.c_str(),1,0,phones.limit);
  Serial.printf("AP %s %s\n",apName.c_str(),ok?"OK":"FALHOU");
  dns.start(53,"*",WiFi.softAPIP());
  const char* headers[]={"X-Twister","X-Phone"};web.collectHeaders(headers,2);
  web.on("/",HTTP_GET,[]{
    web.sendHeader("Cache-Control","no-store");web.sendHeader("X-Frame-Options","DENY");
    web.send_P(200,"text/html; charset=utf-8",portal);
  });
  web.on("/api/status",HTTP_GET,[]{
    if(allowed()){String s;statusJson(s,currentAdmin());web.send(200,"application/json",s);}
  });
  web.on("/api/networks",HTTP_GET,[]{
    if(!allowed())return;
    if(currentAdmin()<0){answer("Apenas administradores",403);return;}
    web.send(200,"application/json",scanResult);
  });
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
