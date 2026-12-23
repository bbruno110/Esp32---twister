#include "../TwisterS3/FrameClock.h"
#include "../TwisterS3/Liquid.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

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
  auto checkDrops=[&](bool upright=true){
    float sx=0,sy=0;
    for(int i=0;i<water.count;i++){
      auto &p=water.drops[i];
      assert(p.x*p.x+p.y*p.y <= Liquid::wall*Liquid::wall+.01f);
      assert(p.vx*p.vx+p.vy*p.vy <= 12.26f);
      sx+=p.x;sy+=p.y;
    }
    float depth=(sy*cosf(water.angle)-sx*sinf(water.angle))/water.count;
    if(upright)assert(depth>18 && depth<52);
  };
  // Com a placa parada, a água deve oscilar sem perder a referência de baixo.
  for(int upright=0;upright<=1;upright++){
    water.reset();
    float left=0,right=0;
    for(int i=0;i<720;i++){
      water.step(1.f/60,0,upright,0,0,0,true);
      if(i<180)continue;
      checkDrops(upright);
      float center=0;
      int quadrants[4]={};
      for(int j=0;j<water.count;j++){
        auto &p=water.drops[j];
        center+=p.x/water.count;
        quadrants[(p.x>0)+2*(p.y>0)]++;
      }
      if(!upright)for(int q:quadrants)assert(q>12);
      left=fminf(left,center);right=fmaxf(right,center);
    }
    if(upright)assert(left < -6 && right > 6 && left > -30 && right < 30);
  }
  // Um toque lateral leve desloca o líquido. Um solavanco vertical solta gotas.
  water.reset();
  for(int i=0;i<180;i++)water.step(1.f/60,0,0,0,0,0,true,1);
  Liquid still=water;
  float shift=0;
  for(int i=0;i<12;i++){
    water.step(1.f/60,.06f,0,0,0,0,true,1);
    still.step(1.f/60,0,0,0,0,0,true,1);
  }
  for(int i=0;i<water.count;i++)shift+=still.drops[i].x-water.drops[i].x;
  assert(shift/water.count>3 && water.agitation==0);
  water.reset();
  for(int i=0;i<180;i++)water.step(1.f/60,0,1,0,0,0,true,0);
  int airborne=0;
  for(int i=0;i<40;i++){
    water.step(1.f/60,0,1,0,0,0,true,i<3?.25f:0);
    int above=0;
    for(int j=0;j<water.count;j++)if(water.drops[j].y < -25)above++;
    if(above>airborne)airborne=above;
  }
  assert(airborne>=4);
  for(int i=0;i<180;i++)water.step(1.f/60,0,0,0,0,0,true,1);
  assert(water.agitation==0);
  checkDrops(false);
  water.reset();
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
  checkDrops(false);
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
    if(i%75==0 && i>0)water.add();
    if(i<525)assert(!water.burst && water.count==Liquid::initial+i/75*Liquid::batch);
    else assert(water.burst && water.count==Liquid::capacity);
    float a=i*.065f;
    water.step(i%100==0?.16f:1.f/60,sinf(a),cosf(a),i%100<50?250:-250,1,0,true);
    water.render(pixels,float(i%180)/180);
    memcpy(expected,pixels,sizeof(pixels));
    updates.update(pixels,i%180==0,send);
    assert(memcmp(expected,display,sizeof(display))==0);
  }
  updates.update(expected,false,[](int,int,int,int,uint16_t*){assert(false);});
  // Mesmo em pé a esfera cheia deve ter menos de 2% de ar antes da ruptura.
  water.reset();
  for(int batch=0;batch<=6;batch++){
    if(batch)water.add();
    for(int j=0;j<65;j++)water.step(1.f/60,0,1,0,0,0,true);
  }
  water.render(pixels,0);
  int air=0;
  for(auto c:pixels)air+=c==0x10AC;
  assert(!water.burst && air<280);
  // A água ocupa o centro sob pressão e depois escoa para o fundo.
  water.reset();
  for(int i=0;i<7;i++)water.add();
  assert(water.burst && water.age==0);
  for(int i=0;i<600;i++){
    water.step(1.f/60,0,0,0,0,0,true,1);
    water.render(pixels,0);
    int top=0,pool=0;
    for(int j=0;j<n*n;j++)if(pixels[j]!=0x0862){
      if(j<n*n/2)top++;
      if(j>n*(n-12))pool++;
    }
    if(water.age<Liquid::rupture)assert(top>6000);
    if(i>180)assert(top<1600 && pool>1450);
  }
  assert(water.burst);
  // As gotas continuam livres e acompanham mudanças de lado após a quebra.
  for(int sign:{-1,1}){
    for(int i=0;i<180;i++)water.step(1.f/60,sign,0,0,0,0,true);
    float center=0;
    for(auto &p:water.drops){
      assert(fabsf(p.x)<=68 && fabsf(p.y)<=68);
      center+=p.x/water.count;
    }
    assert(-sign*center>30);
  }
  water.reset();
  assert(!water.burst && water.count==Liquid::initial);
  puts("OK: loop, FPS, atraso, montagem, gravidade, giro plano, particulas e atualizacao parcial.");
}
