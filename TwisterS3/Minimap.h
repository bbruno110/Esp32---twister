#pragma once
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <initializer_list>

// O desenho e o deslocamento compartilham as mesmas ligações entre esquinas.
struct Minimap {
  static constexpr int side=512,width=192,height=192,cx=96,cy=80;
  static constexpr float pi=3.14159265f,ppm=1.3f;
  static constexpr int n=8,total=n*n,A=49,B=14;
  static constexpr int du[]={0,1,0,-1},dv[]={-1,0,1,0};
  uint8_t *city=nullptr;
  int px[n],py[n];
  uint8_t roads[total],toward[total];
  bool highlighted[total*2];
  int costs[total];
  uint32_t seed=0;
  float x=0,y=0,heading=0,kph=0,remaining=0,initial=0;
  // node é a última esquina, travel aponta para a outra extremidade do trecho.
  int node=A,face=0,travel=0,steer=0;
  float along=0,speed=0,settle=0,lean=0,wait=0;
  bool back=false,automatic=false,blocked=false,brake=false;
  struct Place {int16_t x,y;uint8_t kind;float pop;};
  Place places[total]{};
  int placeCount=0;
  bool angled=false;
  float transition=0,clockSec=0;
  float pitch()const{return transition*transition*(3-2*transition);}
  void tickView(float dt){
    transition=fmaxf(0,fminf(1,transition+(angled?dt:-dt)/.68f));
    clockSec+=dt;
    if(clockSec>=2*pi)clockSec-=2*pi;
    for(int k=0;k<placeCount;k++){
      Place &p=places[k];
      float u=p.x-x,v=p.y-y,d=u*u+v*v;
      if(d<55*55)p.pop=fminf(1,p.pop+dt/.38f);
      else if(d>60*60)p.pop=fmaxf(0,p.pop-dt/.21f);
    }
  }
  struct Camera {
    float q,sn,cs,zoom,compress,depth;
    int pivot;
    Camera(float tilt,float heading):q(tilt),sn(sinf(heading)),cs(cosf(heading)),
      zoom(1+.23f*q),compress(1-.50f*q),depth(.00365f*q),pivot(cy+lroundf(26*q)){}
    void project(float u,float v,int &a,int &b)const{
      float lateral=cs*u+sn*v,along=-sn*u+cs*v;
      float scale=zoom/(1-depth*along);
      a=cx+lroundf(lateral*scale);b=pivot+lroundf(along*compress*scale);
    }
  };
  int X(int i)const{return px[i%n];}
  int Y(int i)const{return py[i/n];}
  int target()const{return back?A:B;}
  static int neighbor(int i,int d){return i+du[d]+n*dv[d];}
  bool open(int i,int d)const{return roads[i]&(1<<d);}
  int length(int i,int d)const{
    int j=neighbor(i,d);
    return abs(X(i)-X(j))+abs(Y(i)-Y(j));
  }
  static int edge(int i,int d){
    return (d==3?i-1:d==0?i-n:i)*2+(d%2);
  }
  void link(int i,int d,bool on){
    int j=neighbor(i,d);
    if(on){roads[i]|=1<<d;roads[j]|=1<<(d^2);}
    else{roads[i]&=~(1<<d);roads[j]&=~(1<<(d^2));}
  }
  // Distância mínima até o destino. O grafo tem só 64 esquinas.
  void route(){
    bool done[total]={};
    for(int i=0;i<total;i++)costs[i]=100000;
    costs[target()]=0;
    for(int k=0;k<total;k++){
      int i=-1;
      for(int j=0;j<total;j++)if(!done[j]&&(i<0||costs[j]<costs[i]))i=j;
      done[i]=true;
      for(int d=0;d<4;d++)if(open(i,d)){
        int j=neighbor(i,d),cost=costs[i]+length(i,d);
        if(cost<costs[j]){costs[j]=cost;toward[j]=d^2;}
      }
    }
  }
  int guide()const{
    if(along<=0)return node;
    int j=neighbor(node,travel);
    return costs[node]+along<costs[j]+length(node,travel)-along?node:j;
  }
  void position(){
    x=X(node)+du[travel]*along;y=Y(node)+dv[travel]*along;
    kph=fabsf(speed)*3.6f;
    int i=guide();
    remaining=(costs[i]+fabsf(x-X(i))+fabsf(y-Y(i)))/ppm;
    memset(highlighted,0,sizeof(highlighted));
    for(int k=0;i!=target() && k<total;k++){
      int d=toward[i];
      highlighted[edge(i,d)]=true;
      i=neighbor(i,d);
    }
  }
  void spot(int u,int v,int r,int color){
    for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)
      if(i*i+j*j<=r*r)city[(v+j)*side+u+i]=color;
  }
  void build(uint8_t *memory,uint32_t id=1){
    city=memory;seed=id;
    uint32_t state=id;
    auto randomN=[&](int m){state=1664525u*state+1013904223u;return int((state>>8)%m);};
    for(int i=0;i<n;i++){
      px[i]=88+i*48+randomN(13)-6;
      py[i]=88+i*48+randomN(13)-6;
    }
    memset(roads,0,sizeof(roads));
    // Ruas verticais a oeste e a leste, com três pontes.
    int bridge1=1+randomN(2),bridge2=5+randomN(2);
    for(int i=0;i<total;i++){
      int row=i/n,col=i%n;
      if(row<n-1)link(i,2,true);
      if(col<n-1 && (col!=3||row==bridge1||row==bridge2||row==4))link(i,1,true);
    }
    // Retire ligações apenas se ainda for possível chegar a todas as esquinas.
    back=false;
    for(int k=0;k<55;k++){
      int i=randomN(total),d=1+randomN(2);
      if(!open(i,d) || (i%n==3&&d==1))continue;
      int j=neighbor(i,d);
      if(i==A||j==A||i==B||j==B)continue;
      if(__builtin_popcount(roads[i])<3||__builtin_popcount(roads[j])<3)continue;
      link(i,d,false);route();
      if(costs[i]>=100000||costs[j]>=100000)link(i,d,true);
    }
    route();
    node=A;travel=face=0;
    along=speed=heading=lean=settle=wait=0;steer=0;
    automatic=blocked=brake=false;
    placeCount=0;angled=false;transition=clockSec=0;
    position();initial=remaining;
    if(!city)return;
    for(int v=0;v<side;v++){
      int bank=(px[3]+px[4])/2+int(4*sinf(v*.033f+id%17));
      for(int u=0;u<side;u++){
        int z=abs(u-bank);
        city[v*side+u]=z<10?7:z<12?8:5;
      }
    }
    // Os lotes ficam dentro das quadras; edifícios nunca definem a via.
    for(int i=0;i<total;i++){
      if(i%n==3)continue;
      int right=i%n==7?side:X(i+1),bottom=i/n==7?side:Y(i+n);
      bool park=randomN(6)==0;
      int color=1+randomN(3);
      for(int v=Y(i);v<bottom;v++)for(int u=X(i);u<right;u++){
        int a=u-X(i),b=v-Y(i);
        int tile=park?5+((a*3+b*11)%37==0):0;
        if(!park&&a>8&&b>8&&right-u>8&&bottom-v>8){
          if(a%17>1&&b%21>1)tile=1+(color+a/17+b/21)%3;
        }
        city[v*side+u]=tile;
      }
    }
    for(int layer=0;layer<3;layer++)for(int i=0;i<total;i++)
      for(int d:{1,2})if(open(i,d)){
        int len=length(i,d);
        for(int step=0;step<=len;step++){
          int u=X(i)+step*du[d],v=Y(i)+step*dv[d];
          spot(u,v,layer==0?7:layer==1?5:2,layer==0?0:layer==1?4:16+edge(i,d));
        }
      }
    // Uma fachada real por lote, fora da pista e dos parques.
    for(int i=0;i<total;i++){
      if(i%n==3)continue;
      int u=X(i)+13,v=Y(i)+13;
      uint8_t tile=city[v*side+u];
      if(tile<1||tile>3)continue;
      places[placeCount++]={int16_t(u),int16_t(v),uint8_t((i%n+2*(i/n)+id)%4),0};
    }
  }
  static float lateral(float ax,float ay,int mount,int rotation){
    switch((mount+4-rotation)%4){
      case 0:return -ax;
      case 1:return -ay;
      case 2:return ax;
      default:return ay;
    }
  }
  void steering(float dt,float tilt){
    lean+=dt/(.035f+dt)*(tilt-lean);
    if(lean>.20f)steer=1;
    else if(lean<-.20f)steer=-1;
    else if(fabsf(lean)<.11f)steer=0;
  }
  // O ponteiro responde mesmo antes do limiar de escolha de uma rua.
  float pointerAngle()const{
    if(automatic)return 0;
    float amount=fmaxf(0,fabsf(lean)-.018f);
    return copysignf(fminf(1.f,amount/.42f)*(pi/3),lean);
  }
  void drive(float dt,bool forward,bool reverse,float tilt,bool sensor=true){
    dt=fminf(.1f,fmaxf(0,dt));
    tickView(dt);
    steering(dt,sensor?tilt:0);
    if(forward||reverse)automatic=false;
    if(wait>0){
      wait=fmaxf(0,wait-dt);
      if(wait==0){back=!back;route();position();initial=remaining;}
      return;
    }
    int pedal=forward-reverse;
    brake=forward&&reverse;
    float old=speed;
    if(automatic && speed<0){
      speed=fminf(0,speed+10*dt);
    }else if(automatic){
      int j=along>0?neighbor(node,travel):node;
      float limit=17;
      if(j==target()||toward[j]!=face){
        float meters=along>0?(length(node,travel)-along)/ppm:0;
        limit=fminf(limit,sqrtf((j==target()?0:36)+12*meters));
      }
      speed=fmaxf(0,fminf(speed+5*dt,fmaxf(speed-7*dt,limit)));
    }else if(brake || speed*pedal<0 || !pedal){
      brake=brake || speed*pedal<0;
      float drag=brake?10.f:1.7f;
      speed=copysignf(fmaxf(0,fabsf(speed)-drag*dt),speed);
      if(speed==0 && old!=0 && brake)settle=.18f;
    }else if(settle<=0){
      // Um toque curto saindo do repouso já aparece como 2 km/h no painel.
      speed=fmaxf(-7,fminf(20,speed+pedal*(pedal>0?5.5f:4.f)*dt));
      if(dt>0 && old==0 && fabsf(speed)<.5f)speed=pedal*.5f;
    }
    settle=fmaxf(0,settle-dt);
    float move=(old+speed)*.5f*dt*ppm;
    if(move!=0){
      bool reversing=move<0;
      int axis=face^(reversing?2:0);
      if(along==0){
        int d=(axis+(reversing?-steer:steer)+4)%4;
        if((automatic && !reversing) || !sensor){
          d=toward[node];
          if(!automatic && reversing)d=axis;
        }else if(!open(node,d) && open(node,axis))d=axis;
        blocked=!open(node,d);
        if(blocked){speed=0;position();return;}
        travel=d;face=d^(reversing?2:0);axis=d;
      }
      along+=axis==travel?fabsf(move):-fabsf(move);
      int len=length(node,travel);
      if(along>=len||along<=0){
        if(along>=len)node=neighbor(node,travel);
        along=0;
        if(node==target()){
          speed=0;wait=automatic?1.4f:.45f;
        }
      }
    }
    // A câmera acompanha a nova rua sem cortar a esquina com o veículo.
    float delta=remainderf(face*pi*.5f-heading,2*pi);
    heading+=fmaxf(-5*dt,fminf(5*dt,delta));
    position();
  }
  struct Band {
    uint16_t *pixels;
    int top;
    void put(int u,int v,uint16_t c){
      if(unsigned(u)<width && unsigned(v-top)<height/2)pixels[(v-top)*width+u]=c;
    }
    void disk(int u,int v,int r,uint16_t c){
      for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r)put(u+i,v+j,c);
    }
    // Algarismos, A, B, N, k, m, /, h e seta.
    void glyph(int x,int y,int id,int scale,uint16_t c){
      constexpr uint8_t chars[][7]={
        {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
        {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
        {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
        {14,17,17,15,1,1,14},{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},
        {17,25,25,21,19,19,17},{16,16,18,20,24,20,18},{0,0,26,21,21,21,21},
        {1,1,2,4,8,16,16},{16,16,30,17,17,17,17},{0,4,2,31,2,4,0},
        {30,17,17,30,20,18,17},{30,17,17,17,17,17,30},{17,17,10,4,4,4,4}};
      for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(chars[id][j]&(16>>i))
        for(int a=0;a<scale;a++)for(int b=0;b<scale;b++)put(x+i*scale+a,y+j*scale+b,c);
    }
    void number(int end,int y,int n,int scale,uint16_t c){
      do{end-=6*scale;glyph(end,y,n%10,scale,c);n/=10;}while(n);
    }
  };
  // Balões em coordenadas da tela. A ponta fica presa à fachada projetada.
  void balloons(Band &g,const Camera &cam,int destX,int destY,int nx,int ny)const{
    constexpr uint16_t fill[]={0xF964,0x072D,0xFFFF,0x665F};
    // Mercado, posto, casa e hospital. Máscaras de 11 por 11 pixels.
    constexpr uint16_t icon[][11]={
      {0x600,0x200,0x3ff,0x1ff,0x1fe,0xfe,0x80,0xfe,0,0x44,0x44},
      {0x3e0,0x223,0x222,0x225,0x3e5,0x3fd,0x3e5,0x3e5,0x3e2,0x3e0,0x7f0},
      {0x20,0x70,0xf8,0x1fc,0x3fe,0x7ff,0x1fc,0x1dc,0x1dc,0x1dc,0x1dc},
      {0x70,0x70,0x70,0x70,0x7ff,0x7ff,0x7ff,0x70,0x70,0x70,0x70}
    };
    int used=0,bx[4],by[4];
    for(int k=0;k<placeCount && used<4;k++){
      const Place &p=places[k];
      if(p.pop<=0)continue;
      int u,v;cam.project(p.x-x,p.y-y,u,v);
      float f=p.pop-1;
      float size=1+2.9f*f*f*f+1.9f*f*f;
      int r=lroundf(10*size);
      if(r<2)continue;
      int a=u,b=v-lroundf(16*size+1.4f*sinf(clockSec*4+k));
      auto near=[&](int x,int y,int limit){
        int dx=a-x,dy=b-y;
        return dx*dx+dy*dy<limit*limit;
      };
      if(near(cx,cam.pivot,29))a=cx+(a<cx?-29:29);
      if(!near(cx,cy,65)){
        float shrink=64/hypotf(a-cx,b-cy);
        a=cx+lroundf((a-cx)*shrink);b=cy+lroundf((b-cy)*shrink);
      }
      if(near(destX,destY,21)||near(nx,ny,23)||near(cx,cam.pivot,25))continue;
      bool overlap=false;
      for(int j=0;j<used;j++)if(near(bx[j],by[j],23))overlap=true;
      if(overlap)continue;
      bx[used]=a;by[used++]=b;
      uint16_t color=fill[p.kind],ink=p.kind==0?0xffff:0x08A6;
      if(abs(u-cx)<80 && abs(v-cy)<68){
        for(int j=1;j<=12;j++)
          g.disk(u+(a-u)*j/12,v+(b-v)*j/12,j/3,color);
      }
      g.disk(a,b+1,r+1,0x0843);
      g.disk(a,b,r,color);
      if(r>=7){
        for(int j=0;j<11;j++)for(int i=0;i<11;i++)
          if(icon[p.kind][j]&(1024>>i))g.put(a+i-5,b+j-5,ink);
      }
    }
  }
  // A base fica na rua. Cada camada sobe em relação à base, com a
  // mesma perspectiva do mapa e duas faces iluminadas no topo.
  static void pointer(Band &g,const Camera &cam,int x,int y,float angle,bool turn){
    int c=lroundf(256*cosf(angle)),s=lroundf(256*sinf(angle));
    int height=lroundf((turn?4:7)*cam.q);
    float scale=turn?.61f:1.f;
    int span=turn?12:23;
    for(int j=-span;j<=span;j++){
      if(y+j-height>=g.top+Minimap::height/2 || y+j<g.top)continue;
      float inv=1.f/(cam.zoom*cam.compress+j*cam.depth);
      int vertical=lroundf(j*inv/scale*256);
      int step=lroundf(cam.compress*inv/scale*256);
      for(int i=-span;i<=span;i++){
        int localX=(c*i*step+s*vertical)/256;
        int localY=(c*vertical-s*i*step)/256;
        int a=abs(localX),edge=2*a-localY,tail=2*localY-a;
        if(edge>17*256||tail>15*256)continue;
        bool border=edge>13*256||tail>9*256;
        bool rim=edge>(8+3*cam.q)*256||tail>(4+3*cam.q)*256;
        uint16_t face=turn?(localX<0?0xFFE7:0xFCE1):(localX<0?0x05FF:0x029F);
        uint16_t side=turn?(localX<0?0xB300:0x7900):(localX<0?0x039F:0x1190);
        if(height){
          g.put(x+i+height/3,y+j+1,0x0862);
          for(int h=0;h<height;h++)g.put(x+i,y+j-h,h?side:0x0862);
        }
        uint16_t color=border?0x0862:rim&&!turn?0xFFFF:face;
        if(height>1&&!border&&a<110)color=turn?0xFFFC:0xB7FF;
        g.put(x+i,y+j-height,color);
      }
    }
  }
  // Um quadrante basta para as quatro bordas. A máscara é calculada uma vez.
  struct Fade {
    uint8_t alpha[cy][cx];
    Fade(){
      for(int y=0;y<cy;y++)for(int x=0;x<cx;x++){
        float u=fmaxf(0,36-x),v=fmaxf(0,32-y);
        float t=fminf(1,fmaxf(0,(32-sqrtf(u*u+v*v))/21));
        alpha[y][x]=lroundf(29*t*t*(3-2*t));
      }
    }
    static uint16_t blend(uint16_t src,uint16_t bg,unsigned a){
      // RGB565 em dois grupos com espaço para os cinco bits do peso.
      constexpr uint32_t mask=0x07E0F81Fu;
      uint32_t fg=(src*65537u)&mask,b=(bg*65537u)&mask;
      uint32_t mixed=((fg*a+b*(32-a))>>5)&mask;
      return uint16_t(mixed|(mixed>>16));
    }
    void apply(uint16_t *buffer,int top,uint16_t bg)const{
      for(int j=top;j<top+height/2 && j<2*cy;j++){
        const auto *row=alpha[j<cy?j:2*cy-1-j];
        auto *dst=buffer+(j-top)*width;
        for(int i=0;i<cx;i++){
          int k=width-1-i;
          dst[i]=blend(dst[i],bg,row[i]);
          dst[k]=blend(dst[k],bg,row[i]);
        }
      }
    }
  };
  void draw(uint16_t *buffer,int top)const{
    Band g{buffer,top};
    constexpr uint16_t bg=0x0862,white=0xffff,cyan=0x36FF,gold=0xFDC4;
    constexpr uint16_t palette[]={0x10C5,0x1969,0x218A,0x29CB,0x534F,0x0AAA,0x246D,0x0232,0x03B7,0x7C51};
    Camera cam(pitch(),heading);
    float sn=cam.sn,cs=cam.cs;
    int px=lroundf(x*4096),py=lroundf(y*4096);
    int start=guide(),current=along>0?edge(node,travel):-1;
    int gx=X(start),gy=Y(start);
    // Projeção inversa por linha, incluindo as fachadas que cruzam as faixas.
    int wall=lroundf(5*cam.q);
    for(int j=top;j<top+height/2+wall;j++){
      float depth=(j-cam.pivot);
      float inv=4096.f/(cam.zoom*cam.compress+depth*cam.depth);
      int dx=lroundf(cs*cam.compress*inv),dy=lroundf(sn*cam.compress*inv);
      int wx=px-cx*dx-lroundf(depth*sn*inv),wy=py-cx*dy+lroundf(depth*cs*inv);
      for(int i=0;i<width;i++,wx+=dx,wy+=dy){
        uint16_t c=bg;
        if(j<2*cy && city){
          int tile=(unsigned(wx)<side*4096u && unsigned(wy)<side*4096u)?
            city[(wy>>12)*side+(wx>>12)]:5;
          if(tile>=16){
            bool routeTile=highlighted[tile-16];
            if(tile-16==current){
              int u0=wx>>12,v0=wy>>12;
              routeTile=(u0-x)*(gx-x)+(v0-y)*(gy-y)>=0;
            }
            c=routeTile?0xBFE6:0x74B4;
          }
          else if(wall && tile>=1 && tile<=3){
            c=0x1107;
            int lift=(wall*tile+2)/3;
            for(int h=1;h<lift;h++)g.put(i,j-h,c);
            g.put(i,j-lift,palette[tile]+0x1082);
          }else c=palette[tile];
        }
        if(j<top+height/2)buffer[(j-top)*width+i]=c;
      }
    }
    // Aplicar após as fachadas e antes das indicações de navegação.
    static const Fade fade;
    fade.apply(buffer,top,bg);
    // Balizas geográficas e destino no limite do campo de visão.
    int destX=-100,destY=-100;
    for(int i:{A,B}){
      bool dest=i==target();
      float u=X(i)-x,v=Y(i)-y,d=hypotf(u,v);
      if(d>50&&!dest)continue;
      if(d>50){
        int j=start;
        float previousU=0,previousV=0;
        for(int k=0;k<total;k++){
          u=X(j)-x;v=Y(j)-y;d=hypotf(u,v);
          if(d>=50){
            // Interseção do trecho horizontal/vertical com a borda da rota.
            if(fabsf(u-previousU)>fabsf(v-previousV))
              u=copysignf(sqrtf(fmaxf(0,2500-v*v)),u);
            else v=copysignf(sqrtf(fmaxf(0,2500-u*u)),v);
            d=50;break;
          }
          if(j==i)break;
          previousU=u;previousV=v;
          j=neighbor(j,toward[j]);
        }
      }
      if(d<18)continue;
      int a,b;cam.project(u,v,a,b);
      float screenDist=hypotf(a-cx,b-cy);
      if(screenDist>60){
        a=cx+lroundf((a-cx)*60/screenDist);b=cy+lroundf((b-cy)*60/screenDist);
      }
      if(dest){destX=a;destY=b;}
      g.disk(a,b,9,bg);g.disk(a,b,7,dest?gold:cyan);
      g.glyph(a-2,b-3,i==B?11:10,1,bg);
    }
    // O norte do mundo é o vetor (0,-1), com o mapa em curso para cima.
    int nx=cx-lroundf(sn*74),ny=cy-lroundf(cs*74);
    if(ny<12)ny=12;
    if(ny>151)ny=151;
    balloons(g,cam,destX,destY,nx,ny);
    g.disk(nx,ny,12,bg);g.disk(nx,ny,10,0xE1C9);
    g.glyph(nx-4,ny-6,12,2,white);
    pointer(g,cam,cx,cam.pivot,pointerAngle(),false);
    if(steer&&!automatic)pointer(g,cam,cx+steer*83,cy,steer*pi/2,true);
    if(top==0){
      uint16_t status=brake||blocked?0xFA29:speed<0?gold:cyan;
      if(automatic||speed!=0)g.glyph(179,2,automatic?10:speed<0?18:19,2,status);
      g.glyph(1,2,back?11:10,2,cyan);g.glyph(14,2,17,2,white);g.glyph(27,2,back?10:11,2,gold);
    }else{
      g.number(57,165,lroundf(kph),3,white);
      for(int i=0;i<4;i++)g.glyph(59+12*i,171,13+i,2,cyan);
      g.number(173,170,lroundf(remaining),2,white);g.glyph(176,175,14,1,gold);
      for(int i=0;i<180;i++)for(int j=189;j<192;j++)
        g.put(i+6,j,i<180*(1-remaining/initial)?0xBFE6:0x2A0A);
    }
    if(blocked)for(int v=-3;v<=3;v++)for(int u=-10;u<=10;u++)g.put(cx+u,cam.pivot-24+v,0xF988);
  }
};
