#pragma once
#include <stdint.h>
#include <math.h>

// Montagem da Twister: com os pinos do LCD para baixo e USB à direita,
// o topo físico do LCD aponta para -X do GY-521. -X (3) + 1 => rotação 0.
constexpr uint8_t TWISTER_MOUNT = 1;

// Face do sensor voltada para o mesmo lado do LCD. Índices crescem
// no sentido horário em coordenadas físicas, a partir do eixo +Y.
struct OrientationFilter {
  int8_t candidate=-1, stable=-1;
  uint32_t previous=0, since=0;
  float x=0,y=0,z=0;
  bool seeded=false;
  // Em uma mesa, a gravidade não indica o topo. Integramos apenas
  // gestos curtos delimitados por repouso, sem acumular deriva contínua.
  float bias=0,angle=0;
  uint32_t flatMs=0,turnMs=0,quietMs=0;
  bool turning=false;

  void endTurn(){
    angle=0;turnMs=quietMs=0;turning=false;
  }
  int flatGesture(uint32_t dt,float ax,float ay,float az,float gz){
    if(dt>80 || az<.82f || az>1.24f || ax*ax+ay*ay>.36f*.36f){
      flatMs=0;endTurn();return 0;
    }
    if(flatMs<450){
      if(fabsf(gz)>8){flatMs=0;return 0;}
      bias=flatMs ? bias+.12f*(gz-bias) : gz;
      flatMs+=dt;return 0;
    }
    float rate=gz-bias;
    if(!turning){
      if(fabsf(rate)<12){
        if(fabsf(rate)<2)bias+=.015f*rate;
        return 0;
      }
      turning=true;
    }
    turnMs+=dt;
    if(turnMs>4500){flatMs=0;endTurn();return 0;}
    angle+=rate*dt*.001f;
    quietMs=fabsf(rate)<6?quietMs+dt:0;
    if(quietMs<320)return 0;
    int steps=lroundf(angle/90.f);
    if(fabsf(angle-90.f*steps)>28 || steps>3 || steps< -3)steps=0;
    endTurn();
    return steps;
  }

  void reset(){
    seeded=false;
    flatMs=0;endTurn();
    candidate=stable=-1;
  }
  int sample(uint32_t now,float ax,float ay,float az,float gz){
    uint32_t dt=seeded ? now-previous : 0;
    if(!seeded || now-previous>150){
      reset();
      seeded=true;x=ax;y=ay;z=az;
    }else{
      float k=float(now-previous)/(65.f+float(now-previous));
      x+=k*(ax-x);y+=k*(ay-y);z+=k*(az-z);
    }
    previous=now;
    int step=flatGesture(dt,ax,ay,az,gz);
    float g2=ax*ax+ay*ay+az*az;
    float a=fabsf(x),b=fabsf(y);
    // Rejeita choques, placa quase plana e a faixa diagonal entre eixos.
    if(g2<.70f*.70f || g2>1.35f*1.35f || x*x+y*y<.50f*.50f ||
       fmaxf(a,b)<1.3f*fminf(a,b) || fabsf(z)>1.05f){
      candidate=stable=-1;
      return step;
    }
    int side=a>b ? (x>0?1:3) : (y>0?0:2);
    if(side!=candidate){
      candidate=side;stable=-1;since=now;
    }else if(now-since>=400)stable=side;
    return step;
  }
  int target(uint8_t offset)const{
    return stable<0 ? -1 : (stable+offset)%4;
  }
};
