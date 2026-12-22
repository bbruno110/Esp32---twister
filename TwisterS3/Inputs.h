#pragma once
#include <Wire.h>
#include <esp_adc/adc_oneshot.h>

struct Motion {
  uint8_t addr=0, fails=0;
  float raw[6]={}, offset[6]={}, sum[6]={}, lo[6]={},hi[6]={};
  uint32_t last=0, probe=0;
  int samples=-1;
  String result="Sem ajuste";
  bool reg(uint8_t r,uint8_t v){
    Wire.beginTransmission(addr); Wire.write(r); Wire.write(v);
    return Wire.endTransmission()==0;
  }
  bool readReg(uint8_t r,uint8_t len){
    Wire.beginTransmission(addr); Wire.write(r);
    return Wire.endTransmission(false)==0 && Wire.requestFrom(addr,len)==len;
  }
  void find(){
    probe=millis();
    for(uint8_t a:{0x68,0x69}){
      addr=a;
      if(!readReg(0x75,1))continue;
      int id=Wire.read();
      Serial.printf("IMU 0x%02X WHO_AM_I=0x%02X\n",a,id);
      if(id==0x68 && reg(0x6B,1) && reg(0x1C,0) && reg(0x1B,0) && reg(0x1A,3) && reg(0x19,9)){
        fails=0;last=millis();return;
      }
    }
    addr=0;
  }
  void begin(){
    Wire.begin(1,2,100000); Wire.setTimeOut(15);
    if(prefs.getBytesLength("imu")==sizeof(offset)){
      prefs.getBytes("imu",offset,sizeof(offset)); result="Ajuste salvo";
    }
    find();
    if(!addr)Serial.println("MPU6050 ausente");
  }
  void calibrate(){
    if(!addr){result="Sem sensor";return;}
    if(fabsf(raw[0])>.4f || fabsf(raw[1])>.4f || fabsf(raw[2])<.75f){
      result="Deite a placa";return;
    }
    samples=0;result="Medindo";
  }
  float get(int i)const{return raw[i]-offset[i];}
  void tick(){
    if(!addr){if(millis()-probe>5000)find();return;}
    if(millis()-last<10)return;
    last=millis();
    if(!readReg(0x3B,14)){
      if(++fails>=3){addr=0;probe=last;samples=-1;result="Sem sensor";}
      return;
    }
    fails=0;
    for(int i=0;i<7;i++){
      int msb=Wire.read(); int16_t v=(msb<<8)|Wire.read();
      if(i!=3)raw[i<3?i:i-1]=v/(i<3?16384.f:131.f);
    }
    if(samples<0)return;
    for(int i=0;i<6;i++){
      float v=raw[i];
      if(samples==0){sum[i]=0;hi[i]=lo[i]=v;}
      hi[i]=fmaxf(hi[i],v); lo[i]=fminf(lo[i],v); sum[i]+=v;
    }
    if(++samples<200)return;
    samples=-1;
    for(int i=0;i<6;i++){
      sum[i]/=200;
      if(hi[i]-lo[i]>(i<3?.065f:3.f) || (i>=3 && fabsf(sum[i])>8)){
        result="Movimento";return;
      }
    }
    if(fabsf(sum[0])>.15f || fabsf(sum[1])>.15f || fabsf(fabsf(sum[2])-1)>.15f){
      result="Nivele a placa";return;
    }
    sum[2]-=copysignf(1,sum[2]);
    if(prefs.putBytes("imu",sum,sizeof(sum))!=sizeof(sum)){result="Falha na memoria";return;}
    memcpy(offset,sum,sizeof(sum));result="Ajuste salvo";
    Serial.println("MPU6050 calibrado");
  }
} imu;

// T01..T16. Sem GPIO = -1. Apenas entradas, após condicionamento externo.
constexpr int8_t pins[]={18,4,17,-1,6,16,-1,14,15,13,7,-1,-1,5,-1,-1};
struct Pulse {
  volatile uint32_t edges=0;
  uint32_t previous=0;
  float hz=0;
};
Pulse pulses[2];
void ARDUINO_ISR_ATTR countEdge(void *p){
  auto *pulse=static_cast<Pulse*>(p);
  pulse->edges=pulse->edges+1;
}
struct InputBank{
  bool enabled[16]={};
  int value[16]={};
  uint32_t lastHz=0,lastAdc=0,changed[2]={},flashes[2]={};
  bool level[2]={};
  adc_oneshot_unit_handle_t units[2]={};
  adc_channel_t channels[16]={};
  adc_unit_t unitId[16]={};
  bool analog(int i){return i==4||i==7||i==9;}
  bool blink(int i){return i==1||i==13;}
  bool pulse(int i){return i==8||i==10;}
  void begin(){
    for(int i:{1,13}){
      pinMode(pins[i],INPUT_PULLUP);
      enabled[i]=true;value[i]=level[i==13]=!digitalRead(pins[i]);
    }
  }
  bool enable(int i,bool on){
    if(i<0||i>=16||pins[i]<0||blink(i))return false;
    if(enabled[i]==on)return true;
    if(analog(i)){
      if(on){
        if(adc_oneshot_io_to_channel(pins[i],&unitId[i],&channels[i])!=ESP_OK)return false;
        auto &adc=units[unitId[i]];
        if(!adc){
          adc_oneshot_unit_init_cfg_t cfg={};cfg.unit_id=unitId[i];
          if(adc_oneshot_new_unit(&cfg,&adc)!=ESP_OK)return false;
        }
        adc_oneshot_chan_cfg_t cfg={};cfg.atten=ADC_ATTEN_DB_12;cfg.bitwidth=ADC_BITWIDTH_DEFAULT;
        if(adc_oneshot_config_channel(adc,channels[i],&cfg)!=ESP_OK)return false;
        value[i]=-1;
      }
    }else{
      pinMode(pins[i],INPUT);
      if(pulse(i)){
        auto &p=pulses[i==10];
        if(on){
          p.edges=0;p.previous=0;p.hz=0;
          attachInterruptArg(pins[i],countEdge,&p,RISING);
        }else detachInterrupt(pins[i]);
      }
    }
    enabled[i]=on;return true;
  }
  void tick(){
    uint32_t now=millis(),dt=now-lastHz;
    for(int i=0;i<16;i++)if(enabled[i]){
      if(blink(i)){
        int b=i==13;
        bool state=!digitalRead(pins[i]);
        if(level[b]!=state){level[b]=state;changed[b]=now;}
        if(value[i]!=state && now-changed[b]>=15){
          value[i]=state;if(state)flashes[b]++;
          Serial.printf("T%02d=%d eventos=%lu\n",i+1,value[i],(unsigned long)flashes[b]);
        }
      }else if(analog(i)){
        if(now-lastAdc>=150 && adc_oneshot_read(units[unitId[i]],channels[i],&value[i])!=ESP_OK)value[i]=-1;
      }else value[i]=digitalRead(pins[i]);
    }
    if(now-lastAdc>=150)lastAdc=now;
    if(dt>=1000){
      for(auto &p:pulses){
        uint32_t n=p.edges;p.hz=(n-p.previous)*1000.f/dt;p.previous=n;
      }
      lastHz=now;
    }
  }
} inputs;
