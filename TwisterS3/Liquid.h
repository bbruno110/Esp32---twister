#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

// Partículas com restrições de distância. Todas as posições são em pixels,
// com origem no centro do copo. Velocidade em pixels por passo de 1/120 s.
struct Liquid {
  static constexpr int size=128, mid=size/2, radius=mid-5, count=90;
  static constexpr float quarter=1.570796327f, turn=4*quarter;
  static constexpr float diameter=8.4f, wall=radius-diameter*.5f;
  struct Drop {float x,y,vx,vy;};
  Drop drops[count];
  float angle=0, accumulated=0;
  bool ready=false;
  uint8_t kernel[4][13][13];

  void reset(){
    ready=false;accumulated=0;
    // Quatro posições subpixel para a contribuição de cada gota à superfície.
    for(int k=0;k<4;k++)for(int j=0;j<13;j++)for(int i=0;i<13;i++){
      float x=i-6-(k&1)*.5f,y=j-6-(k>>1)*.5f;
      float d=fmaxf(0,1-(x*x+y*y)/42);
      kernel[k][j][i]=uint8_t(200*d*d);
    }
  }
  void seed(){
    // A coluna inicial cai, espalha e se acomoda na metade inferior.
    float cs=cosf(angle),sn=sinf(angle);
    for(int i=0;i<count;i++){
      float u=(i%10-4.5f)*8.3f+(i/10%2-.5f)*2;
      float v=(i/10-4.f)*7.8f;
      drops[i]={cs*u-sn*v,sn*u+cs*v,0,0};
    }
    ready=true;
  }

  void simulate(float gx,float gy,float spin){
    constexpr int cells=14;
    int16_t head[cells*cells],next[count];
    memset(head,-1,sizeof(head));
    float x0[count],y0[count];
    for(int i=0;i<count;i++){
      Drop &p=drops[i];
      x0[i]=p.x;y0[i]=p.y;
      p.x+=p.vx*.991f+gx-spin*p.y;
      p.y+=p.vy*.991f+gy+spin*x0[i];
      // Células de 12 px com uma borda vazia. Cada par é visitado uma vez.
      int cell=1+int(p.x+mid)/12+(1+int(p.y+mid)/12)*cells;
      for(int row=cell-cells;row<=cell+cells;row+=cells){
        for(int c=row-1;c<=row+1;c++)for(int j=head[c];j>=0;j=next[j]){
          Drop &q=drops[j];
          float dx=p.x-q.x,dy=p.y-q.y,d2=dx*dx+dy*dy;
          if(d2>=121)continue;
          if(d2<.0001f){dx=.01f;dy=0;d2=.0001f;}
          float dist=sqrtf(d2);
          // Pressão quando há sobreposição, coesão fraca e viscosidade no contato.
          float correction=dist<diameter ? .44f*(diameter-dist) : -.012f*(11-dist);
          float k=correction/dist;
          float sx=k*dx+.033f*(q.vx-p.vx),sy=k*dy+.033f*(q.vy-p.vy);
          p.x+=sx;p.y+=sy;q.x-=sx;q.y-=sy;
        }
      }
      next[i]=head[cell];head[cell]=i;
    }
    for(int i=0;i<count;i++){
      Drop &p=drops[i];
      float vx=p.x-x0[i]+spin*y0[i],vy=p.y-y0[i]-spin*x0[i];
      float rr=p.x*p.x+p.y*p.y;
      if(rr>wall*wall){
        float s=wall/sqrtf(rr);
        p.x*=s;p.y*=s;
        float bounce=1.24f*fmaxf(0,vx*p.x+vy*p.y)/(wall*wall);
        vx-=bounce*p.x;vy-=bounce*p.y;
      }
      float v2=vx*vx+vy*vy, scale=v2>12.25f?3.5f/sqrtf(v2):1;
      p.vx=vx*scale;p.vy=vy*scale;
    }
  }
  void step(float dt,float ax,float ay,float gz,int mount,int rot,bool sensor){
    dt=fminf(dt,.05f);
    float rate=sensor && fabsf(gz)>3 ? gz*(quarter/90) : 0;
    rate=fminf(4.5f,fmaxf(-4.5f,rate));
    // A rotação do LCD fica travada. A gravidade continua girando no copo.
    float g2=ax*ax+ay*ay;
    bool inclined=sensor && g2>.22f*.22f;
    if(!ready)angle=0;
    if(inclined)angle=atan2f(ax,ay)+(mount-rot)*quarter;
    else angle=remainderf(angle+rate*dt,turn);
    if(!ready)seed();
    float gravity=inclined?fminf(1.6f,sqrtf(g2)):.45f;
    float gx=-sinf(angle)*gravity*.085f,gy=cosf(angle)*gravity*.085f;
    accumulated+=dt;
    while(accumulated>=1.f/120){
      simulate(gx,gy,rate/120);
      accumulated-=1.f/120;
    }
  }

  void render(uint16_t *out,float t) const {
    // O próprio canvas acumula densidade. Gotas próximas se fundem e as
    // que se desprendem continuam visíveis, com reflexos individuais.
    memset(out,0,size*size*sizeof(uint16_t));
    for(const Drop &p:drops){
      int x=int((p.x+mid)*2+.5f),y=int((p.y+mid)*2+.5f);
      const auto &spot=kernel[(x&1)+2*(y&1)];
      uint16_t *dst=out+((y>>1)-6)*size+(x>>1)-6;
      for(int j=0;j<13;j++)for(int i=0;i<13;i++)dst[j*size+i]+=spot[j][i];
    }
    static constexpr uint16_t water[]={
      0x47FF,0x2FDE,0x1F7E,0x16FD,0x167D,0x0DDC,0x0D5B,0x0CBA,
      0x0C39,0x0B98,0x0AF7,0x0A76,0x1235,0x11F4,0x11B3,0x1172
    };
    int dx=lroundf(cosf(angle)*256),dy=lroundf(sinf(angle)*256);
    for(int y=-mid;y<mid;y++){
      int v=mid*dy+y*dx;
      for(int x=-mid;x<mid;x++,v-=dy){
        int rr=x*x+y*y;
        uint16_t &pixel=out[(y+mid)*size+x+mid];
        int density=pixel;
        if(rr<=radius*radius){
          if(density<99)pixel=density<30?0x08E5:density<65?0x1391:0xAFFF;
          else{
            int shade=((v>>8)+12)/6+(density>235);
            pixel=water[shade<0?0:shade];
          }
          if(rr>(radius-7)*(radius-7) && rr<(radius-4)*(radius-4)
             && x< -20 && y< -20)pixel=0xA71E;
        }else if(rr<=(radius+3)*(radius+3)){
          pixel=rr<=(radius+1)*(radius+1) ? 0x85B9 : 0x22ED;
        }else pixel=0x0862;
      }
    }
    for(int i=0;i<count;i++){
      const Drop &p=drops[i];
      int x=int(p.x+mid+.5f),y=int(p.y+mid+.5f);
      uint16_t *dot=out+(y-2)*size+x-2;
      bool glint=(int(t*24)+i*13)%12<2;
      dot[1]=glint?0xDFFF:0x47DE;
      dot[size]=glint?0x97FF:0x35DA;
      if(i%5==0 || glint)dot[0]=0x87FF;
    }
  }
};

// Uma faixa por vez. O cabeçalho de FPS reutiliza o canvas entre quadros,
// então a comparação precisa de uma cópia independente do último envio.
struct LiquidUpdates {
  static constexpr int side=Liquid::size, rows=8;
  static_assert(side%rows==0);
  uint16_t previous[side*side];

  template<class Send>
  void update(uint16_t *frame,bool full,Send send){
    if(full){
      memcpy(previous,frame,sizeof(previous));
      send(0,0,side,side,frame);
      return;
    }
    for(int y=0;y<side;y+=rows){
      uint16_t *src=frame+y*side, *old=previous+y*side;
      int left=side,right=0;
      for(int j=0;j<rows;j++){
        int offset=j*side;
        int x=0;
        while(x<left && old[offset+x]==src[offset+x])x++;
        left=x;
        x=side;
        while(x>right && x>left && old[offset+x-1]==src[offset+x-1])x--;
        if(x>left)right=x;
      }
      if(left>=right)continue;
      left&=~1;right=(right+1)&~1;
      int width=right-left;
      for(int j=0;j<rows;j++){
        uint16_t *line=src+j*side+left;
        memcpy(old+j*side+left,line,width*sizeof(uint16_t));
        memmove(src+j*width,line,width*sizeof(uint16_t));
      }
      send(left,y,width,rows,src);
    }
  }
};
