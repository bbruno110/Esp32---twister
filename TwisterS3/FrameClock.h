#pragma once
#include <stdint.h>

struct FrameClock {
  static constexpr int hz=60;
  static constexpr int64_t second=1000000, cycle=3*second;
  int64_t start=0, next=0, previous=0, window=0, report=0;
  unsigned frames=0;
  float fps=0,phase=0,dt=0;
  void reset(int64_t now){
    start=next=previous=now;
    window=report=0;
    frames=0;
    fps=phase=dt=0;
  }
  bool due(int64_t now){
    if(now<next)return false;
    int64_t elapsed=now-start;
    phase=float(elapsed%cycle)/cycle;
    dt=float(now-previous)/second;
    previous=now;
    // Pule os instantes perdidos. Não desenhe uma fila de quadros atrasados.
    int64_t slot=elapsed*hz/second;
    next=start+((slot+1)*second+hz-1)/hz;
    return true;
  }
  bool sent(int64_t now){
    // Primeiro envio é a referência. Cada envio seguinte fecha um intervalo.
    if(!report){window=now;report=start+second;return false;}
    frames++;
    if(previous<report)return false;
    fps=float(frames)*second/(now-window);
    frames=0;window=now;
    report=start+((previous-start)/second+1)*second;
    return true;
  }
};
