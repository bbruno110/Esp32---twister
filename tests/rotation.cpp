#include "../TwisterS3/Orientation.h"
#include <cassert>
#include <cstdio>
int main(){
  OrientationFilter f;
  uint32_t t=0xffffff00;
  auto feed=[&](int n,float x,float y,float z=0,float rate=0){
    int steps=0;
    while(n--){ t+=10;steps+=f.sample(t,x,y,z,rate); }
    return steps;
  };
  // Mesa, ruído, reinício e travessia de millis().
  assert(feed(100,-.177f,.008f,1.069f,-.95f)==0);
  assert(f.target(0)==-1);
  feed(70,0,1);assert(f.target(0)==0);
  feed(20,1,0);assert(f.target(0)==-1);
  feed(60,1,0);assert(f.target(0)==1);
  feed(70,0,-1);assert(f.target(0)==2);
  feed(70,-1,0);assert(f.target(0)==3);
  assert(f.target(1)==0 && f.target(2)==1 && f.target(3)==2);
  // Foto do painel na V14 e rotações físicas sucessivas de 90° anti-horárias.
  feed(90,-.822f,-.019f,.604f);assert(f.target(TWISTER_MOUNT)==0);
  feed(90,-.139f,.840f,.572f);assert(f.target(TWISTER_MOUNT)==1);
  feed(90,.840f,.025f,.58f);assert(f.target(TWISTER_MOUNT)==2);
  feed(90,-.109f,-.865f,.53f);assert(f.target(TWISTER_MOUNT)==3);
  feed(80,.71f,.7f);assert(f.target(0)==-1);
  feed(80,1.8f,0);assert(f.target(0)==-1);
  f.reset();feed(10,-1,0);t+=500;feed(32,-1,0);assert(f.target(0)==-1);
  // Giros planos com desvio no giroscópio, seguido de repouso.
  auto table=[&](int n,float gz){ return feed(n,-.175f,.01f,1.07f,gz-.94f); };
  f.reset();assert(table(100,0)==0);
  assert(table(100,90)==0);assert(table(40,0)==1);
  assert(table(100,-90)==0);assert(table(40,0)==-1);
  assert(table(100,-180)==0);assert(table(40,0)==-2);
  assert(table(50,90)==0);assert(table(40,0)==0);
  assert(table(5000,0)==0);
  puts("OK: quatro orientacoes, ajuste de montagem, diagonais, repouso, tremor, pausas, giros na mesa e rollover.");
}
