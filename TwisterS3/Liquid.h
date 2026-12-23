#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

// Partículas com restrições de distância. Todas as posições são em pixels,
// com origem no centro do copo. Velocidade em pixels por passo de 1/120 s.
struct Liquid {
  static constexpr int size=144, mid=size/2, radius=mid-5, initial=144, batch=48, capacity=432;
  static constexpr float quarter=1.570796327f, turn=4*quarter;
  static constexpr float diameter=6.35f, wall=radius-diameter*.5f;
  struct Drop {float x,y,vx,vy;};
  Drop drops[capacity];
  int count=initial;
  bool burst=false;
  float age=0,flat=0;
  // Área de trabalho fixa para manter a pilha do loop pequena.
  static constexpr int cells=20;
  int16_t head[cells*cells],next[capacity];
  float x0[capacity],y0[capacity];
  float angle=0, accumulated=0, wave=0, ripple=0;
  float baseX=0,baseY=0,baseZ=0,baseRate=0,cooldown=0,agitation=0;
  bool ready=false,tracking=false;
  uint8_t kernel[4][11][11];

  void reset(){
    ready=false;accumulated=wave=ripple=0;
    tracking=false;cooldown=agitation=0;
    count=initial;burst=false;age=flat=0;angle=0;
    // Quatro posições subpixel para a contribuição de cada gota à superfície.
    for(int k=0;k<4;k++)for(int j=0;j<11;j++)for(int i=0;i<11;i++){
      float x=i-5-(k&1)*.5f,y=j-5-(k>>1)*.5f;
      float d=fmaxf(0,1-(x*x+y*y)/27);
      kernel[k][j][i]=uint8_t(200*d*d);
    }
  }
  void seed(){
    // A coluna inicial cai, espalha e se acomoda na metade inferior.
    float cs=cosf(angle),sn=sinf(angle);
    for(int i=0;i<count;i++){
      float u=(i%12-5.5f)*6.4f+(i/12%2-.5f)*2;
      float v=(i/12-5.5f)*6.2f;
      float launch=(.85f-.018f*v)*(1-flat);
      drops[i]={cs*u-sn*v,sn*u+cs*v,cs*launch+.033f*u*flat,sn*launch+.033f*v*flat};
    }
    ready=true;
  }

  void add(){
    if(burst)return;
    if(count==capacity){
      burst=true;age=0;
      // A frente de ruptura começa no alto à direita. Gotas vizinhas saem
      // em leques, com velocidades diferentes no centro e na periferia.
      for(int i=0;i<count;i++){
        Drop &p=drops[i];
        float a=atan2f(p.y,p.x);
        float speed=92+42*sinf(5*a)+26*cosf(9*a)+float(i*29%61);
        float fan=.17f*sinf(6*a);
        p.vx=cosf(a+fan)*speed+24;
        p.vy=sinf(a+fan)*speed-72;
        x0[i]=.0016f*(92-p.x+p.y);
      }
      return;
    }
    if(!ready)seed();
    // Jato de 48 gotas pelo lado oposto ao fundo.
    float cs=cosf(angle),sn=sinf(angle);
    for(int i=0;i<batch;i++){
      float u=(i%8-3.5f)*6.4f,v=-55.f+(i/8)*6.4f;
      float speed=1.4f+(i%5)*.26f;
      drops[count++]={cs*u-sn*v,sn*u+cs*v,.025f*u*cs-speed*sn,.025f*u*sn+speed*cs};
    }
    agitation=1;
  }

  void simulate(float gx,float gy,float spin){

    memset(head,-1,sizeof(head));
    float drift=flat*.014f,wx=cosf(wave),wy=sinf(wave);
    float drag=.995f-.014f*flat;
    float separation=diameter+2.f*flat*(capacity-count)/(capacity-initial);
    for(int i=0;i<count;i++){
      Drop &p=drops[i];
      x0[i]=p.x;y0[i]=p.y;
      // No plano, pequenas correntes divergentes mantêm as gotas em suspensão.
      float flow=drift*((i%7)-3);
      p.x+=p.vx*drag+gx-spin*p.y+flow*wx;
      p.y+=p.vy*drag+gy+spin*x0[i]+flow*wy;
      // Células de 9 px com uma borda vazia. Cada par é visitado uma vez.
      int cell=2+int(p.x+mid)/9+(2+int(p.y+mid)/9)*cells;
      for(int row=cell-cells;row<=cell+cells;row+=cells){
        for(int c=row-1;c<=row+1;c++)for(int j=head[c];j>=0;j=next[j]){
          Drop &q=drops[j];
          float dx=p.x-q.x,dy=p.y-q.y,d2=dx*dx+dy*dy;
          if(d2>=72.25f)continue;
          if(d2<.0001f){dx=.01f;dy=0;d2=.0001f;}
          float dist=sqrtf(d2);
          // Pressão quando há sobreposição, coesão fraca e viscosidade no contato.
          float correction=dist<separation ? .44f*(separation-dist) : -.008f*(1-agitation)*(1-flat)*(8.5f-dist);
          float k=correction/dist;
          float sx=k*dx+.021f*(q.vx-p.vx),sy=k*dy+.021f*(q.vy-p.vy);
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
        float bounce=(1.24f+.25f*agitation+.22f*flat)*fmaxf(0,vx*p.x+vy*p.y)/(wall*wall);
        vx-=bounce*p.x;vy-=bounce*p.y;
      }
      float v2=vx*vx+vy*vy, scale=v2>12.25f?3.5f/sqrtf(v2):1;
      p.vx=vx*scale;p.vy=vy*scale;
    }
  }
  // Um impulso curto solta gotas da superfície em direções diferentes.
  void splash(float sn,float cs,float power){
    for(int i=0;i<count;i++){
      Drop &p=drops[i];
      float depth=cs*p.y-sn*p.x;
      if(depth>15 || i%3==0)continue;
      float spread=(cs*p.x+sn*p.y)*.032f+((i*7)%11-5)*.23f;
      float lift=1.8f+.38f*((i*3)%7);
      p.vx+=power*(cs*spread+sn*lift);
      p.vy+=power*(sn*spread-cs*lift);
    }
  }
  void step(float dt,float ax,float ay,float gz,int mount,int rot,bool sensor,float az=0){
    if(burst){age+=dt;if(age>5+turn)age-=turn;return;}
    dt=fminf(dt,.05f);
    float rate=sensor && fabsf(gz)>3 ? gz*(quarter/90) : 0;
    rate=fminf(4.5f,fmaxf(-4.5f,rate));
    // A rotação do LCD fica travada. A gravidade continua girando no copo.
    // Isola movimentos breves da inclinação sustentada e do desvio do sensor.
    if(!tracking || !sensor){
      baseX=ax;baseY=ay;baseZ=az;baseRate=rate;
    }
    tracking=sensor;
    float k=dt/(.12f+dt);
    baseX+=k*(ax-baseX);baseY+=k*(ay-baseY);baseZ+=k*(az-baseZ);
    baseRate+=k*(rate-baseRate);
    float dx=ax-baseX,dy=ay-baseY,dz=az-baseZ;
    float motion=sqrtf(dx*dx+dy*dy+dz*dz);
    float shock=motion+.10f*fabsf(rate-baseRate);
    float g2=baseX*baseX+baseY*baseY;
    float tilt=sqrtf(g2);
    bool inclined=sensor && tilt>.035f;
    flat=sensor?fminf(1.f,fmaxf(0.f,(.20f-tilt)/.16f)):0;
    if(!ready)angle=0;
    if(inclined)angle=atan2f(baseX,baseY)+(mount-rot)*quarter;
    else angle=remainderf(angle+rate*dt,turn);
    if(!ready)seed();
    float gravity=sensor?fminf(1.6f,tilt*1.45f)*(1-flat):.45f;
    float sn=sinf(angle),cs=cosf(angle);
    float gain=motion>.012f?.85f*fminf(1.f,.45f/motion):0;
    float a=(mount-rot)*quarter;
    float kickX=gain*(-dx*cosf(a)-dy*sinf(a));
    float kickY=gain*(-dx*sinf(a)+dy*cosf(a));
    cooldown=fmaxf(0,cooldown-dt);
    agitation=fmaxf(0,agitation-2.4f*dt);
    if(shock>.11f && cooldown<=0){
      agitation=fminf(1.f,.42f+2.4f*shock);
      splash(sn,cs,agitation);
      cooldown=.18f;
    }
    float down=gravity*.085f;
    accumulated+=dt;
    while(accumulated>=1.f/120){
      // Duas ondas laterais mantêm o balanço sem mudar a orientação medida.
      // Na mesa a gravidade simulada é menor, então o ciclo é mais lento.
      float speed=inclined?1.f:.72f;
      wave+=speed*4.6f/120;
      ripple+=speed*7.8f/120;
      if(wave>=turn)wave-=turn;
      if(ripple>=turn)ripple-=turn;
      float sway=down*(.21f*sinf(wave)+.08f*sinf(ripple));
      simulate(cs*sway-sn*down+kickX,sn*sway+cs*down+kickY,rate/120);
      accumulated-=1.f/120;
    }
  }

  static constexpr float rupture=1.38f;
  static void bead(uint16_t *out,int x,int y,int r,uint16_t color){
    for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){
      if(i*i+j*j<=r*r && unsigned(x+i)<size && unsigned(y+j)<size)
        out[(y+j)*size+x+i]=color;
    }
  }
  static void streak(uint16_t *out,int x,int y,int u,int v,int width,uint16_t color){
    int n=1+int(fmaxf(abs(x-u),abs(y-v)));
    for(int j=0;j<=n;j++)bead(out,x+(u-x)*j/n,y+(v-y)*j/n,width,color);
  }

  void renderBurst(uint16_t *out) const {
    float t=age-rupture;
    float stress=fminf(1.f,age/rupture);
    float shake=stress*stress;
    int cx=mid+int(2.3f*shake*sinf(age*54));
    int cy=mid+int(2.f*shake*cosf(age*46));
    int r=radius+int(stress*2.5f+1.6f*sinf(12*age+7*age*age));
    // A borda estica primeiro junto à falha. O líquido ocupa os vazios.
    constexpr uint16_t shades[]={0x5FFF,0x3FFF,0x271F,0x163F,0x0D7F,0x0C9F,0x145C,0x1B79,0x2237};
    if(t<0){
      int strain=int(45*shake);
      for(int y=0;y<size;y++)for(int x=0;x<size;x++){
        int u=x-cx,v=y-cy,d=u*u+v*v;
        int bulge=u-v-65;
        int edge=r*r+(bulge>0?bulge*strain:0);
        int depth=edge-d;
        uint16_t c=0x0862;
        if(depth>=0){
          int band=(v+75)/17;
          c=shades[band>8?8:band];
          if(depth<420)c=0x3FBF;
          if(depth<130)c=0xEFFF;
          if(u< -18 && v< -18 && depth>700 && depth<1080)c=0xCFFF;
        }else if(depth> -300)c=age<.6f?0xFC28:0xFA69;
        out[y*size+x]=c;
      }
      for(int i=0;i<count;i+=4){
        const Drop &p=drops[i];
        int x=cx+int(p.x),y=cy+int(p.y)-int(3*sinf(age*6+i));
        bead(out,x,y,i%16==0?1:0,0x977F);
      }
      // Fissuras ramificadas a partir do mesmo ponto, seguidas pelo vazamento.
      constexpr int paths[][8]={{0,0,-18,8,-13,15,-42,27},{-18,8,-35,4,-39,9,-59,6},
        {-13,15,-5,36,-11,40,-6,59},{-42,27,-37,38,-48,41,-52,55}};
      int ox=cx+int(47+stress*9),oy=cy-int(47+stress*9);
      for(int k=0;k<4;k++)for(int i=0;i<3;i++){
        float b=(age-.56f-k*.16f-i*.065f)/.065f;
        if(b<=0)continue;
        b=fminf(1,b);
        const int *a=paths[k]+2*i;
        int x=ox+a[0],y=oy+a[1],u=x+int((a[2]-a[0])*b),v=y+int((a[3]-a[1])*b);
        streak(out,x,y,u,v,1,0x1214);
        streak(out,x,y-1,u,v-1,0,0xFFFF);
      }
      if(age>1.02f)for(int i=0;i<14;i++){
        float f=fmodf((age-1.02f)*5+i*.37f,1.f);
        int x=ox+int((14+i%5*6)*f),y=oy-int((33-i%6*5)*f);
        bead(out,x,y,1+i%3,0x5FFF);bead(out,x-1,y-1,0,0xFFFF);
      }
      return;
    }
    // As mesmas gotas ficam livres. O jato se abre, cai e forma uma poça.
    memset(out,0,size*size*sizeof(uint16_t));
    if(t<2.2f)for(int i=0;i<count;i++){
      const Drop &p=drops[i];
      float dt=fmaxf(0,t-x0[i]);
      int x=mid+int(p.x+p.vx*dt),y=mid+int(p.y+p.vy*dt+203*dt*dt);
      int rad=dt<.09f?5:dt<.26f?4:dt<.48f?3:1+(i%3);
      if(x< -rad || x>=size+rad || y>=size+rad || y< -rad)continue;
      for(int j=-rad;j<=rad;j++)for(int k=-rad;k<=rad;k++){
        int d=rad*rad-j*j-k*k;
        if(d>0 && unsigned(x+k)<size && unsigned(y+j)<size)
          out[(y+j)*size+x+k]+=d*12;
      }
    }
    int level=size+9-int(29*fminf(1,t*1.45f));
    for(int x=0;x<size;x++){
      int top=level+int((2+6*fmaxf(0,1-t))*sinf(.105f*x+age*6)+2*cosf(.17f*x-age*4));
      for(int y=0;y<size;y++){
        uint16_t &c=out[y*size+x];
        int density=c;
        if(y>=top && density<14)c=y<top+2?0xCFFF:y<top+6?0x273F:shades[4+(y-top)/9];
        else c=density<10?0x0862:density<42?0xCFFF:density<85?0x4FFF:shades[y/17];
      }
    }
    // Fragmentos curvos do invólucro e gotas presas ao vidro.
    if(t<.14f){
      int slip=int(130*t);
      streak(out,127+slip,17-slip,110+slip,25-slip,1,0xEFFF);
      streak(out,110+slip,25-slip,115+slip,32-slip,1,0xEFFF);
      streak(out,115+slip,32-slip,87+slip,59-slip,1,0xEFFF);
      streak(out,110+slip,25-slip,69+slip,23-slip,0,0xFFFF);
    }
    if(t<.85f)for(int k=0;k<19;k++){
      float a=k*turn/19;
      float dt=fmaxf(0,t-.14f*(1-cosf(a+.785f)));
      float dist=radius+10*fmaxf(0,cosf(a+.785f)*4-3)+dt*(65+k*37%110);
      int x=mid+int(cosf(a)*dist),y=mid+int(sinf(a)*dist+dt*(170*dt-34));
      float b=a+dt*(k%2?4:-6);
      int u=int(10*sinf(b)),v=int(10*cosf(b));
      streak(out,x-u,y+v,x+u,y-v,1,0x55FE);
      streak(out,x-u,y+v-1,x+u,y-v-1,0,0xEFFF);
    }
    if(t>.18f)for(int i=0;i<31;i++){
      int x=5+(i*79+i*i*3)%134,y=7+(i*31+i*i*7)%97;
      int rad=1+i%4;
      y+=int(5*sinf(age*2+i));
      bead(out,x,y,rad,0x0CBC);bead(out,x-1,y-1,rad/2,0x46FF);
      bead(out,x-1,y-1,0,0xFFFF);
    }
  }

  void render(uint16_t *out,float t) const {
    // O próprio canvas acumula densidade. Gotas próximas se fundem e as
    // que se desprendem continuam visíveis, com reflexos individuais.
    if(burst){renderBurst(out);return;}
    memset(out,0,size*size*sizeof(uint16_t));
    for(int n=0;n<count;n++){
      const Drop &p=drops[n];
      int x=int((p.x+mid)*2+.5f),y=int((p.y+mid)*2+.5f);
      const auto &spot=kernel[(x&1)+2*(y&1)];
      uint16_t *dst=out+((y>>1)-5)*size+(x>>1)-5;
      for(int j=0;j<11;j++)for(int i=0;i<11;i++)dst[j*size+i]+=spot[j][i];
    }
    static constexpr uint16_t water[]={
      0x47FF,0x2FDE,0x1F7E,0x16FD,0x167D,0x0DDC,0x0D5B,0x0CBA,
      0x0C39,0x0B98,0x0AF7,0x0A76,0x1235,0x11F4,0x11B3,0x1172
    };
    int dx=lroundf(cosf(angle)*256),dy=lroundf(sinf(angle)*256);
    int rim=radius+3;
    if(count==capacity)rim+=lroundf(1.45f*sinf(t*turn*4));
    for(int y=-mid;y<mid;y++){
      int v=mid*dy+y*dx;
      for(int x=-mid;x<mid;x++,v-=dy){
        int rr=x*x+y*y;
        uint16_t &pixel=out[(y+mid)*size+x+mid];
        int density=pixel;
        if(rr<=radius*radius){
          if(density<99)pixel=density<30?0x10AC:density<65?0x1391:0xAFFF;
          else{
            int shade=((v>>8)+12)/6+(density>235);
            pixel=water[shade<0?0:shade>15?15:shade];
          }
          if(rr>(radius-7)*(radius-7) && rr<(radius-4)*(radius-4)
             && x< -20 && y< -20)pixel=0xA71E;
        }else if(rr<=rim*rim){
          pixel=rr<=(radius+1)*(radius+1) ? (count==capacity?0xFF47:0x87FF) : (count==capacity?0xFA6C:0x525D);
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
