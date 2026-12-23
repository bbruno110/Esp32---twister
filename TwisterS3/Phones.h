#pragma once
#include <stdint.h>
#include <string.h>

struct Phones {
  static constexpr int maxPhones=4;
  struct Admin { uint64_t mac; char token[33]; };
  Admin admins[maxPhones]={};
  uint8_t limit=4,slots=1;

  int count()const{
    int n=0;
    for(auto &a:admins)if(a.mac)n++;
    return n;
  }
  int find(uint64_t mac)const{
    for(int i=0;i<maxPhones;i++)if(admins[i].mac==mac)return i;
    return -1;
  }
  bool configure(int clients,int roles,int active){
    if(clients<active||clients>maxPhones||roles<1||roles>clients||roles<count())return false;
    limit=clients;slots=roles;return true;
  }
  static bool valid(const char *token){
    return strlen(token)==32 && strspn(token,"0123456789abcdef")==32;
  }
  int identify(uint64_t mac,const char *token)const{
    int i=find(mac);
    return mac && i>=0 && valid(token) && !memcmp(token,admins[i].token,32)?i:-1;
  }
  bool enroll(uint64_t mac,const char *token,bool recover){
    if(!mac||!valid(token))return false;
    if(recover)memset(admins,0,sizeof admins);
    int i=find(mac);
    if(i<0){
      if(count()>=slots)return false;
      i=find(0);
    }
    if(i<0)return false;
    admins[i].mac=mac;memcpy(admins[i].token,token,33);
    return true;
  }
  bool revoke(int me,uint64_t other){
    int i=find(other);
    if(me<0||!other||i<0||i==me)return false;
    admins[i]={};return true;
  }
};
struct PairCode {
  uint32_t pin=0,start=0;
  int tries=0;
  bool recovery=false;
  void open(uint32_t random,uint32_t now,bool replace){
    pin=100000+random%900000;start=now;tries=5;recovery=replace;
  }
  bool active(uint32_t now)const{return tries>0 && now-start<90000;}
  bool use(uint32_t value,uint32_t now){
    if(!active(now))return false;
    if(pin!=value){--tries;return false;}
    tries=0;return true;
  }
};
