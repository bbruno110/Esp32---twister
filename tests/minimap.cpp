#include "../TwisterS3/Minimap.h"
#include <cassert>
#include <cstdio>
#include <vector>

int main(int argc,char **){
  Minimap m;
  Minimap::Fade fade;
  assert(fade.alpha[0][0]==0 && fade.alpha[0][95]==0);
  assert(fade.alpha[79][95]==29 && fade.alpha[26][26]>24);
  for(int y=1;y<80;y++)for(int x=1;x<96;x++){
    int a=fade.alpha[y][x];
    assert(a>=fade.alpha[y-1][x] && a>=fade.alpha[y][x-1] && a<=29);
  }
  for(unsigned color=0;color<=65535;color+=37)for(unsigned a=0;a<=32;a++){
    auto out=fade.blend(color,0x862,a);
    for(int shift:{0,5,11}){
      unsigned mask=shift==5?63:31;
      unsigned expected=(((color>>shift)&mask)*a+((0x862>>shift)&mask)*(32-a))/32;
      assert(((out>>shift)&mask)==expected);
    }
  }
  std::vector<uint8_t> map(512*512);
  uint16_t frame[192*192];
  m.build(map.data(),21);
  for(int sign:{-1,1}){
    float x=m.x,y=m.y;
    m.drive(.04f,false,false,sign*.1f);
    assert(sign*m.pointerAngle()>.06f && m.steer==0);
    float before=m.pointerAngle();
    for(int i=0;i<12;i++)m.drive(.04f,false,false,sign*.5f);
    assert(sign*m.pointerAngle()>sign*before && m.steer==sign);
    assert(fabsf(m.pointerAngle()-sign*m.pi/3)<.001f);
    assert(m.x==x && m.y==y && m.heading==0);
    m.draw(frame,0);m.draw(frame+192*96,96);
    assert(frame[(m.cy-5)*192+m.cx+sign*9]==0xffff);
    m.angled=true;
    for(int i=0;i<20;i++)m.tickView(.04f);
    m.draw(frame,0);m.draw(frame+192*96,96);
    int blue=0,amber=0;
    for(int j=0;j<192;j++)for(int i=0;i<192;i++){
      uint16_t c=frame[j*192+i];
      if(c==0x039F||c==0x1190)blue++;
      if((i-m.cx)*sign>70 && (c==0xB300||c==0x7900))amber++;
    }
    assert(blue>10 && amber>5 && m.pitch()==1 && m.steer==sign);
    m.angled=false;
    for(int i=0;i<20;i++)m.tickView(.04f);
    for(int i=0;i<10;i++)m.drive(.04f,false,false,0);
    assert(m.pointerAngle()==0 && m.steer==0);
  }
  auto check=[&](){
    assert(m.node>=0&&m.node<64);
    if(m.along>0){
      assert(m.open(m.node,m.travel));
      assert(m.along<m.length(m.node,m.travel));
    }
    assert(m.x>75&&m.y>75&&m.x<436&&m.y<436);
    assert(m.kph<=72.01f&&m.remaining>=0);
    assert(map[lroundf(m.y)*512+lroundf(m.x)]>=16);
  };
  for(int seed=0;seed<100;seed++){
    m.build(map.data(),seed);
    int kinds=0;
    for(int k=0;k<m.placeCount;k++){
      const auto &p=m.places[k];
      assert(p.kind<4 && p.pop==0);
      int tile=map[p.y*m.side+p.x];
      assert(tile>=1 && tile<=3);
      kinds|=1<<p.kind;
    }
    assert(kinds==15);
    for(int i=0;i<m.total;i++){
      assert(m.costs[i]<100000);
      assert(__builtin_popcount(m.roads[i])>=2);
      for(int d=0;d<4;d++)if(m.open(i,d)){
        int j=m.neighbor(i,d);
        assert(m.open(j,d^2)&&m.edge(i,d)==m.edge(j,d^2));
        if(i%8==3&&d==1)assert(i/8!=0&&i/8!=7);
      }
    }
    for(int d:{-1,1}){
      m.build(map.data(),seed);
      for(int k=0;k<12;k++)m.drive(.04f,false,false,.4f*d);
      m.drive(.04f,true,false,.4f*d);
      assert(m.face==(d<0?3:1));
    }
    m.build(map.data(),seed);
    for(int i=0;i<500;i++)m.drive(.04f,true,false,0);
    assert(m.blocked && m.speed==0);
    int at=m.node;
    m.drive(.04f,true,false,0);
    assert(m.node==at && m.speed==0);
    for(int i=0;i<3500;i++){
      int mode=((i/28)*41+seed)%11;
      m.drive(.037f,mode<6,mode>=5&&mode<10,.4f*(((i/40+seed)%3)-1));
      check();
    }
    m.build(map.data(),seed);m.automatic=true;
    m.angled=true;
    int arrivals=0;
    for(int i=0;i<5000&&arrivals<2;i++){
      bool was=m.back;
      m.drive(.04f,false,false,0);
      check();
      if(seed<3 && i%6==0){
        m.draw(frame,0);m.draw(frame+192*96,96);
      }
      if(was!=m.back){
        assert(m.kph==0&&m.node==(was?m.A:m.B));
        arrivals++;
      }
    }
    assert(arrivals==2);
    assert(m.pitch()==1);
    m.angled=false;
    for(int i=0;i<20;i++)m.tickView(.04f);
    assert(m.pitch()==0);
  }
  m.build(map.data(),21);
  auto hold=[&](bool gas,bool rev,int frames){
    for(int i=0;i<frames;i++){
      float old=m.speed;
      m.drive(.02f,gas,rev,0);check();
      assert(m.speed*old>=0);
    }
  };
  hold(false,true,1);assert(m.speed<0 && lroundf(m.kph)==2);
  hold(false,false,20);assert(m.speed==0);
  m.build(map.data(),21);
  auto stop=[&](bool forward){
    float elapsed=0,initial=fabsf(m.speed);
    while(m.speed!=0 && elapsed<3){
      hold(forward,!forward,1);
      elapsed+=.02f;
    }
    assert(m.speed==0 && fabsf(elapsed-initial/10)<.021f);
    hold(forward,!forward,5);assert(m.speed==0);
  };
  hold(true,false,80);assert(m.speed>8);
  stop(false);
  hold(false,true,45);assert(m.speed<0);
  stop(true);
  hold(true,false,50);assert(m.speed>0);
  hold(true,true,50);assert(m.speed==0);
  m.build(map.data(),21);
  for(int i=0;i<1200;i++){
    float t=i/60.f;
    bool forward=t<5 || t>=10;
    bool reverse=t>=5&&t<10;
    float lean=t>2&&t<4?.44f:t>11&&t<14?-.5f:0;
    m.drive(1.f/60,forward,reverse,lean);check();
    if(i%3==0){
      m.draw(frame,0);m.draw(frame+192*96,96);
      if(argc>1)fwrite(frame,2,192*192,stdout);
    }
  }
  fprintf(stderr,"OK: 100 cidades, rotas, pontes, cruzamentos, volante, freio e re.\n");
}
