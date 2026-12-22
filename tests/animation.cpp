#include "../TwisterS3/FrameClock.h"
#include "../TwisterS3/Liquid.h"
#include <cassert>
#include <cstdio>

int main(){
  FrameClock clock;
  const int64_t start=123456789000LL;
  clock.reset(start);
  for(int i=0;i<=600;i++){
    int64_t due=start+(i*1000000LL+59)/60;
    assert(!clock.due(due-1));
    assert(clock.due(due));
    assert(clock.phase>=0 && clock.phase<1);
    if(i%180==0)assert(clock.phase==0);
    bool report=clock.sent(due+9500);
    assert(report==(i>0 && i%60==0));
    if(report)assert(clock.fps==60);
  }
  assert(clock.due(start+11000000));
  assert(clock.sent(start+11009500) && clock.fps==1);
  assert(!clock.due(start+11010000));
  clock.reset(start);
  assert(clock.fps==0 && clock.due(start));

  Liquid water;
  water.reset();
  constexpr int n=Liquid::size;
  uint16_t pixels[n*n];
  auto checkDrops=[&](){
    float sx=0,sy=0;
    for(auto &p:water.drops){
      assert(p.x*p.x+p.y*p.y <= Liquid::wall*Liquid::wall+.01f);
      assert(p.vx*p.vx+p.vy*p.vy <= 12.26f);
      sx+=p.x;sy+=p.y;
    }
    float depth=(sy*cosf(water.angle)-sx*sinf(water.angle))/water.count;
    assert(depth>18 && depth<48);
  };
  for(int mount=0;mount<4;mount++){
    for(int rot=0;rot<4;rot++){
      for(int side=0;side<4;side++){
        float a=(rot-mount+side)*Liquid::quarter;
        for(int i=0;i<90;i++)water.step(1.f/60,sinf(a),cosf(a),0,mount,rot,true);
        assert(fabsf(remainderf(water.angle-side*Liquid::quarter,Liquid::turn))<.001f);
        checkDrops();
      }
    }
  }
  water.reset();
  for(int i=0;i<120;i++)water.step(1.f/60,0,0,i<60?90:0,1,0,true);
  assert(fabsf(water.angle-Liquid::quarter)<.01f);
  checkDrops();
  float before=water.angle;
  water.step(1.f/60,0,0,90,1,1,false);
  assert(fabsf(before-water.angle)<.001f);
  LiquidUpdates updates;
  uint16_t display[n*n],expected[n*n];
  auto send=[&](int x,int y,int width,int height,uint16_t *data){
    assert(x>=0 && y>=0 && width>0 && height>0 && x+width<=n && y+height<=n);
    for(int j=0;j<height;j++)memcpy(display+(y+j)*n+x,data+j*width,width*2);
  };
  for(int i=0;i<720;i++){
    float a=i*.065f;
    water.step(i%100==0?.16f:1.f/60,sinf(a),cosf(a),i%100<50?250:-250,1,0,true);
    water.render(pixels,float(i%180)/180);
    memcpy(expected,pixels,sizeof(pixels));
    updates.update(pixels,i%180==0,send);
    assert(memcmp(expected,display,sizeof(display))==0);
  }
  updates.update(expected,false,[](int,int,int,int,uint16_t*){assert(false);});
  puts("OK: loop, FPS, atraso, montagem, gravidade, giro plano, particulas e atualizacao parcial.");
}
