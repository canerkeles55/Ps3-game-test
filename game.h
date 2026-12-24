#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "data.h"
static int W=854,H=480,hq=1;
static unsigned fb[854*480];static float zb[854*480];
typedef struct{float lx,ly,rx,ry,gas,brake;int x,tri,cir,sq,sel;}In;
/* state 0: installed, 1: on ground, 2: held */
static struct{int s;float x,y,z;}it[NPART];
static float px=30,pz=9,yaw=1.95f,pitch=-.25f,cx=60,cz=0,ch=-1.5708f,spd,fuel=100,crank,dist;
static int hand=-1,game=-1,bolts,oc,ox_;static float nd,zone=.4f;static int loose[NPART];
static int held=-1,incar,engine,fp=1,ghost,old_t,old_s;
static char msg[64]="X BASILI TUT: PARCA TASI";
static const float need[NPART]={0,1,1,1,1,0,0,0,0,0,0,1,1,1,0,1,0,0};

/* flat around the garage, hills further away */
static float hills(float z){float a=(fabsf(z-18)-100)/100;return a<0?0:a>1?1:a;}
static float toolx(int i){return 80+(i/5)*6;}
static float toolz(int i){return -13+(i%5)*6.5f;}
static float roadh(float z){return (5*sinf(z*.011f)+2*sinf(z*.031f))*hills(z);}
static float ground(float x,float z){
  float a=(fabsf(x)-60)/60;a=a<0?0:a>1?1:a;
  if(x>0){float h=(x-95)/40,v=hills(z);h=h<0?0:h>1?1:h;a*=h>v?h:v;}
  return roadh(z)+a*(9*sinf(x*.037f+z*.013f)+7*sinf(z*.029f-x*.021f)+6);
}
typedef struct{float x,y,z,u,v;}V;
static const unsigned *tx0,*tx1;static int tw0,th0,tw1,th1;
static V cam;static float cy_,sy_,cp,sp;
static V view(V p){
  float x=p.x-cam.x,y=p.y-cam.y,z=p.z-cam.z;
  float rx=x*cy_-z*sy_,fz=x*sy_+z*cy_;
  V r={rx,y*cp-fz*sp,y*sp+fz*cp,p.u,p.v};return r;
}
static inline unsigned lerp(unsigned a,unsigned b,unsigned f){
  return ((((a&0xff00ff)*(256-f)+(b&0xff00ff)*f)>>8)&0xff00ff)|((((a&0xff00)*(256-f)+(b&0xff00)*f)>>8)&0xff00);
}
#ifdef GPU
static void raster(V a,V b,V c,unsigned col);
static void rect(int x,int y,int w,int h,unsigned c);
#else
static void raster(V a,V b,V c,unsigned col){
  V s[3]={a,b,c};int i;
  for(i=0;i<3;i++){float iz=1/s[i].z;s[i].x=W/2-0+s[i].x*iz*(W*.625f);s[i].y=H/2-s[i].y*iz*(W*.625f);s[i].z=iz;s[i].u*=iz;s[i].v*=iz;}
  float d=(s[1].x-s[0].x)*(s[2].y-s[0].y)-(s[2].x-s[0].x)*(s[1].y-s[0].y);
  if(fabsf(d)<.01f)return;
  float mnx=fminf(s[0].x,fminf(s[1].x,s[2].x)),mxx=fmaxf(s[0].x,fmaxf(s[1].x,s[2].x));
  float mny=fminf(s[0].y,fminf(s[1].y,s[2].y)),mxy=fmaxf(s[0].y,fmaxf(s[1].y,s[2].y));
  if(mxx<0||mnx>=W||mxy<0||mny>=H)return;
  int y0=mny<0?0:(int)mny,y1=mxy>H-1?H-1:(int)mxy;
  for(int y=y0;y<=y1;y++){
    float fy=y+.5f,l=1e9f,r=-1e9f;
    for(i=0;i<3;i++){V p=s[i],q=s[(i+1)%3];
      if((fy>=p.y)!=(fy>=q.y)){float x=p.x+(q.x-p.x)*(fy-p.y)/(q.y-p.y);if(x<l)l=x;if(x>r)r=x;}}
    if(r<0||l>=W)continue;
    int x0=l<0?0:(int)(l+.5f),x1=r>W?W:(int)(r+.5f);
    float dzx=((s[1].z-s[0].z)*(s[2].y-s[0].y)-(s[2].z-s[0].z)*(s[1].y-s[0].y))/d;
    float dzy=((s[2].z-s[0].z)*(s[1].x-s[0].x)-(s[1].z-s[0].z)*(s[2].x-s[0].x))/d;
    float z=s[0].z+dzx*(x0+.5f-s[0].x)+dzy*(fy-s[0].y);
#define GX(f) (((s[1].f-s[0].f)*(s[2].y-s[0].y)-(s[2].f-s[0].f)*(s[1].y-s[0].y))/d)
#define GY(f) (((s[2].f-s[0].f)*(s[1].x-s[0].x)-(s[1].f-s[0].f)*(s[2].x-s[0].x))/d)
    if(tx0){
      float ux=GX(u),vx=GX(v),ox=x0+.5f-s[0].x,oy=fy-s[0].y;
      float u=s[0].u+ux*ox+GY(u)*oy,v=s[0].v+vx*ox+GY(v)*oy;
      for(int x=x0;x<x1;x++,z+=dzx,u+=ux,v+=vx){
        if(z<=zb[y*W+x])continue;
        float dist=1/z;int far=dist>90;const unsigned*t=far?tx1:tx0;int w=far?tw1:tw0,h=far?th1:th0;
        float tu=u*dist*w+w*8,tv=v*dist*h+h*8;unsigned c;
        if(hq){ /* bilinear filter */
          int iu=(int)(tu*256)-128,iv=(int)(tv*256)-128;unsigned fu=iu&255,fv=iv&255;
          int x0_=(iu>>8)&(w-1),x1_=(x0_+1)&(w-1),r0=((iv>>8)&(h-1))*w,r1=(((iv>>8)+1)&(h-1))*w;
          c=lerp(lerp(t[r0+x0_],t[r0+x1_],fu),lerp(t[r1+x0_],t[r1+x1_],fu),fv);
        }else c=t[((int)tv&(h-1))*w+((int)tu&(w-1))];
        int f=(int)((dist-220)*1.07f);f=f<0?0:f>256?256:f;
        int k=col; /* col carries the light level, 256 = 1.0 */
        unsigned r=(((c>>16)&255)*k)>>8,g=(((c>>8)&255)*k)>>8,b=((c&255)*k)>>8;
        r=r>255?255:r;g=g>255?255:g;b=b>255?255:b;
        r=(r*(256-f)+0xd9*f)>>8;g=(g*(256-f)+0xc2*f)>>8;b=(b*(256-f)+0x9a*f)>>8;
        zb[y*W+x]=z;fb[y*W+x]=r<<16|g<<8|b;
      }
      continue;
    }
    for(int x=x0;x<x1;x++,z+=dzx){
      if(ghost){if((x+y)&1)fb[y*W+x]=col;}
      else if(z>zb[y*W+x]){zb[y*W+x]=z;fb[y*W+x]=col;}
    }
  }
}
static void rect(int x,int y,int w,int h,unsigned c){
  for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)fb[j*W+i]=c;
}
#endif
static unsigned mix(unsigned c,float k,unsigned f,float t){
  unsigned r=0;for(int i=0;i<24;i+=8){float v=((c>>i)&255)*k*(1-t)+((f>>i)&255)*t;r|=(unsigned)(v>255?255:v)<<i;}return r;
}
static int unlit;
#define FX 1.0f  /* yatay gorus siniri (paylı) */
#define FY 0.7f  /* dikey */
static int seen(V w,float r){ /* kure ekranda mi */
  V p=view(w);
  return !(p.z<1-r||fabsf(p.x)-FX*p.z>r*1.42f||fabsf(p.y)-FY*p.z>r*1.23f);
}
static void tri(V a,V b,V c,unsigned col){
  V u={b.x-a.x,b.y-a.y,b.z-a.z},v={c.x-a.x,c.y-a.y,c.z-a.z};
  V n={u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
  float len=sqrtf(n.x*n.x+n.y*n.y+n.z*n.z)+1e-6f;
  float k=.65f+.45f*fabsf(n.x*.3f+n.y*.9f+n.z*.3f)/len;
  V p[3]={view(a),view(b),view(c)},o[4];int m=0;
#define ALL3(f,k) (p[0].f>k*p[0].z&&p[1].f>k*p[1].z&&p[2].f>k*p[2].z)
  if(ALL3(x,FX)||ALL3(y,FY)||(-p[0].x>FX*p[0].z&&-p[1].x>FX*p[1].z&&-p[2].x>FX*p[2].z)||(-p[0].y>FY*p[0].z&&-p[1].y>FY*p[1].z&&-p[2].y>FY*p[2].z))return;
  if(p[0].z<1&&p[1].z<1&&p[2].z<1)return;
  float fog=(p[0].z-220)/240;fog=fog<0?0:fog>1?1:fog;
  if(tx0)col=unlit?256:(unsigned)(k*250);else if(!ghost)col=mix(col,k,0xd9c29a,fog);
  for(int i=0;i<3;i++){V s=p[i],e=p[(i+1)%3];
    if(s.z>=1)o[m++]=s;
    if((s.z>=1)!=(e.z>=1)){float t=(1-s.z)/(e.z-s.z);V q={s.x+(e.x-s.x)*t,s.y+(e.y-s.y)*t,1,s.u+(e.u-s.u)*t,s.v+(e.v-s.v)*t};o[m++]=q;}}
  for(int i=2;i<m;i++)raster(o[0],o[i-1],o[i],col);
}
static void quad(V a,V b,V c,V d,unsigned col){tri(a,b,c,col);tri(a,c,d,col);}
static void box(float x,float y,float z,float w,float h,float d,unsigned c){
  V p[8];for(int i=0;i<8;i++){p[i].x=x+(i&1?w:0);p[i].y=y+(i&2?h:0);p[i].z=z+(i&4?d:0);}
  quad(p[0],p[1],p[3],p[2],c);quad(p[4],p[5],p[7],p[6],c);quad(p[0],p[4],p[6],p[2],c);
  quad(p[1],p[5],p[7],p[3],c);quad(p[2],p[3],p[7],p[6],c);
}
static float sink(void){return (!it[1].s&&!it[2].s&&!it[3].s&&!it[4].s)?0:1.6f;}
/* car-local point to world */
static V carw(float x,float y,float z){
  static float kx=1e30f,kz,kh,s,c,sl,g;
  if(cx!=kx||cz!=kz||ch!=kh){kx=cx;kz=cz;kh=ch;s=sinf(ch);c=cosf(ch);sl=(roadh(cz+c*11)-roadh(cz-c*11))/22;g=ground(cx,cz);}
  V r={cx+x*c+z*s,g+y+z*sl-sink(),cz-x*s+z*c};return r;
}
static V center(int i){
  if(!it[i].s)return carw(part[i].c[0],part[i].c[1],part[i].c[2]);
  V r={it[i].x,it[i].y,it[i].z};return r;
}
static V gv(const GTri*t,int j){V p={t->p[j*3]*.01f,t->p[j*3+1]*.01f,t->p[j*3+2]*.01f,t->uv[j*2]/1024.f,t->uv[j*2+1]/1024.f};return p;}
static void use(int m){tx0=TEX[m].a;tx1=TEX[m].b;tw0=th0=TEX[m].s;tw1=th1=TEX[m].t;}
/* mode: 0 as stored, 1 car local, 2 offset (turned about y by r) */
static void mesh(const GTri*t,const unsigned char*m,int n,int mode,float ox,float oy,float oz,float r,unsigned over){
  float sr=sinf(r),cr=cosf(r);
  static struct{const GTri*t;int n;V c;float r;}bs[128];static int nbs;
  int b=0;while(b<nbs&&(bs[b].t!=t||bs[b].n!=n))b++;
  if(b==nbs&&nbs<128){
    V lo={1e9f,1e9f,1e9f,0,0},hi={-1e9f,-1e9f,-1e9f,0,0};
    for(int k=0;k<n;k++)for(int j=0;j<3;j++){V q=gv(&t[k],j);
      lo.x=fminf(lo.x,q.x);lo.y=fminf(lo.y,q.y);lo.z=fminf(lo.z,q.z);hi.x=fmaxf(hi.x,q.x);hi.y=fmaxf(hi.y,q.y);hi.z=fmaxf(hi.z,q.z);}
    V c={(lo.x+hi.x)/2,(lo.y+hi.y)/2,(lo.z+hi.z)/2,0,0};
    float dx=hi.x-c.x,dy=hi.y-c.y,dz=hi.z-c.z;
    bs[b].t=t;bs[b].n=n;bs[b].c=c;bs[b].r=sqrtf(dx*dx+dy*dy+dz*dz);nbs++;
  }
  if(b<nbs){V c=bs[b].c,w=c;float rad=bs[b].r*1.1f+.5f;
    if(mode==1)w=carw(c.x,c.y,c.z);
    else if(mode==2){w.x=ox+c.x*cr+c.z*sr;w.y=oy+c.y;w.z=oz-c.x*sr+c.z*cr;}
    if(!seen(w,rad))return;}
  for(int k=0;k<n;k++){V p[3];
    for(int j=0;j<3;j++){V q=gv(&t[k],j),w=q;
      if(mode==1){w=carw(q.x,q.y,q.z);}
      else if(mode==2){w.x=ox+q.x*cr+q.z*sr;w.y=oy+q.y;w.z=oz-q.x*sr+q.z*cr;}
      w.u=q.u;w.v=q.v;p[j]=w;}
    if(over)tx0=0;else use(m[k]);
    tri(p[0],p[1],p[2],over);}
  tx0=0;
}
#include "garage.h"
static void draw_part(int i,int installed,unsigned over){
  if(installed)mesh(part[i].t,part[i].m,part[i].n,1,0,0,0,0,over);
  else mesh(part[i].t,part[i].m,part[i].n,2,it[i].x-part[i].c[0],it[i].y-part[i].c[1],it[i].z-part[i].c[2],0,over);
}
static float half_[NPART];
static void game_init(void){
  static const float at[NPART][2]={{0,0},{37,14},{42,14},{37,-14},{42,-14},{55,14},{48,14},{48,-14},{58,-18},{58,-11},{58,-14.5f},
    {78,13},{68,-13},{84,11},{68,14},{74,-13},{79,-12},{83,-12}};
  for(int i=1;i<NPART;i++){it[i].s=1;it[i].x=at[i][0];it[i].z=at[i][1];
    it[i].y=ground(it[i].x,it[i].z)+part[i].c[1]-part[i].low;}
  for(int i=1;i<NPART;i++){float m=0;
    for(int k=0;k<part[i].n;k++)for(int j=0;j<3;j++){float a=fabsf(part[i].t[k].p[j*3]*.01f-part[i].c[0]),b=fabsf(part[i].t[k].p[j*3+2]*.01f-part[i].c[2]);if(a>m)m=a;if(b>m)m=b;}
    half_[i]=m;}
  it[14].s=it[15].s=0; /* koltuk ve direksiyon takili */
}
static int missing(void){for(int i=1;i<NPART;i++)if(need[i]&&(it[i].s||loose[i]))return i;return 0;}
/* returns the part (or -1) / tool the player looks at */
static float aim(V c,float ey){
  float x=c.x-px,y=c.y-ey,z=c.z-pz,t=x*sinf(yaw)*cosf(pitch)+y*sinf(pitch)+z*cosf(yaw)*cosf(pitch),off=x*x+y*y+z*z-t*t;
  return (t>0&&t<24&&off<16)?t+off:1e9f;
}
#include "driver.h"
static float gas_,brake_;
static void update(In in){
  gas_=in.gas>0;brake_=in.brake>0;
  frame++;if(keyt>0)keyt--;if(!incar)cranking=0;
  int T=in.tri&&!old_t;old_t=in.tri;
  if(in.sq&&!old_s)fp=!fp;
  old_s=in.sq;
  float dt=1/30.f;
  static int os;
#ifdef GPU
  in.sel=0;
#endif
  if(in.sel&&!os){hq=!hq;W=hq?854:640;H=hq?480:360;snprintf(msg,64,hq?"KALITE: YUKSEK":"KALITE: HIZLI");}os=in.sel;
  int C=in.cir&&!oc,X=in.x&&!ox_;oc=in.cir;ox_=in.x;
  if(game>=0){ /* bolt minigame: press X while the needle is in the green */
    nd+=.022f+.004f*bolts;if(nd>1)nd-=1;
    if(X){ if(fabsf(nd-zone)<.09f){bolts++;zone=fmodf(zone+.37f,.8f)+.1f;}else if(bolts>0)bolts--; }
    int total=(game<=4||game==11)?4:2;
    snprintf(msg,64,"%s VIDA %d: %d",part[game].name,bolts,total);
    if(bolts>=total){loose[game]=!loose[game];snprintf(msg,64,"%s %s",part[game].name,loose[game]?"GEVSEDI":"SIKILDI");game=-1;}
    if(C){game=-1;msg[0]=0;}
    return;
  }
  if(!incar){
    yaw+=in.rx*.08f;pitch-=in.ry*.05f;pitch=pitch<-1?-1:pitch>.8f?.8f:pitch;
    float fx=sinf(yaw),fz=cosf(yaw);
    px+=(fx*-in.ly+fz*in.lx)*.9f;pz+=(fz*-in.ly-fx*in.lx)*.9f;
    float ey=ground(px,pz)+11;
    float near_=1e9f;int look=-1;
    for(int i=1;i<NPART;i++)if(!it[i].s){float a=aim(center(i),ey);if(a<near_){near_=a;look=i;}}
    if(look>=0&&held<0){
      snprintf(msg,64,"%s %s",part[look].name,loose[look]?"GEVSEK: DAIRE SIK":"SIKI: DAIRE SOK");
      if(C){int need_=look<=4?0:1;
        if(hand!=need_)snprintf(msg,64,"ANAHTAR LAZIM: %s",need_?"KURBAGACIK":"BIJON");
        else{game=look;bolts=0;nd=0;}}
    }
    if(X&&held<0)for(int i=0;i<2;i++){V c={toolx(i),ground(toolx(i),toolz(i))+.5f,toolz(i)};
      if(hand!=i&&aim(c,ey)<1e8f){hand=i;snprintf(msg,64,"%s ALINDI",i?"KURBAGACIK":"BIJON ANAHTARI");return;}}
    if(in.x&&held<0){
      float best=1e9f;
      for(int i=1;i<NPART;i++){if(!it[i].s&&!loose[i])continue;V c=center(i);float x=c.x-px,y=c.y-ey,z=c.z-pz;
        float t=x*fx*cosf(pitch)+y*sinf(pitch)+z*fz*cosf(pitch),off=x*x+y*y+z*z-t*t;
        if(t>0&&t<22&&off<14&&t+off<best){best=t+off;held=i;}}
      if(held>=0)it[held].s=2;
    }
    if(held>=0){
      /* the long drive gibi: parca bakilan yonde havada, agirlikli takip eder */
      float D=fminf(6.f+half_[held]*.8f,11.f),tx_=px+fx*D*cosf(pitch),tz_=pz+fz*D*cosf(pitch),ty_=ey-1.6f+sinf(pitch)*D;
      it[held].x+=(tx_-it[held].x)*.22f;it[held].y+=(ty_-it[held].y)*.18f;it[held].z+=(tz_-it[held].z)*.22f;
      float g=ground(it[held].x,it[held].z)+part[held].c[1]-part[held].low;if(it[held].y<g)it[held].y=g;
      V s=carw(part[held].c[0],part[held].c[1],part[held].c[2]);
      int near=hypotf(s.x-it[held].x,s.z-it[held].z)<5;
      snprintf(msg,64,"%s%s",part[held].name,near?": BIRAK VE TAK":"");
      if(!in.x){it[held].s=near?0:1;loose[held]=near;if(!near)it[held].y=g;held=-1;msg[0]=0;}
    }
    if(T&&hypotf(px-cx,pz-cz)<22){incar=1;strcpy(msg,"DAIRE BASILI TUT: KONTAK");if(held>=0){it[held].s=1;held=-1;}}
  }else{
    lookx+=(in.rx*1.5f-lookx)*.2f;looky+=(in.ry*-.6f-looky)*.2f;
    steer+=(-in.lx*1.1f-steer)*.2f;
    {float a=fabsf(spd);int g=a<.6f?1:a<1.4f?2:a<2.2f?3:a<3.1f?4:5;
     if(g!=gear&&shift_t==0){gear+=g>gear?1:-1;shift_t=18;}
     if(shift_t>0)shift_t--;}
    cranking=0;
    if(engine&&C&&fabsf(spd)<.2f){engine=0;keyt=20;strcpy(msg,"KONTAK KAPATILDI");}
    else if(in.cir&&!engine){
      
      int m=missing();
      if(m)snprintf(msg,64,"EKSIK: %s",part[m].name);
      else if(fuel>0){cranking=1;if((crank+=dt)>1){engine=1;cranking=0;keyt=24;strcpy(msg,"MOTOR CALISTI: R2 GAZ");}}
    }else crank=0;
    if(engine){spd+=in.gas*.06f;spd-=in.brake*.08f;fuel-=(.004f+in.gas*.012f);if(fuel<=0){fuel=0;engine=0;strcpy(msg,"BENZIN BITTI");}}
    spd*=fabsf(cx)>18?.965f:.985f;spd=spd>4?4:spd<-1?-1:spd;
    ch+=in.lx*.035f*(spd>1?1:spd<-1?-1:spd);
    cx+=sinf(ch)*spd;cz+=cosf(ch)*spd;dist+=fabsf(spd)/6000;
    if(T&&fabsf(spd)<.3f){incar=0;spd=0;px=cx+cosf(ch)*11;pz=cz-sinf(ch)*11;yaw=ch-1.4f;}
  }
}
static const char*gl[26]={"25755","65656","34443","65556","74647","74644","34553","55755","72227","11152","55655","44447","57755","65555","25552","65644","25573","65655","34216","72222","55557","55552","55775","55255","55222","71247"};
static void text(int x,int y,const char*s){
  static const char*dig[10]={"75557","26227","71747","71317","55711","74717","74757","71111","75757","75717"};
  for(;*s;s++,x+=8){const char*g=0;
    if(*s>='0'&&*s<='9')g=dig[*s-'0'];
    else if(*s>='A'&&*s<='Z')g=gl[*s-'A'];
    else if(*s==':')g="02020";
    if(g)for(int r=0;r<5;r++)for(int c=0;c<3;c++)if((g[r]-'0')&(4>>c))
      rect(x+c*2,y+r*2,2,2,0xffffff);
  }
}
static void draw(void){
  #ifndef GPU
  for(int i=0;i<W*H;i++){fb[i]=i<W*H/2?0x8fc0e0:0xd9c29a;zb[i]=0;}
#endif
  float ya,pa;
  if(!incar){ya=yaw;pa=pitch;cam.x=px;cam.y=ground(px,pz)+11;cam.z=pz;}
  else if(fp||(cx>-20&&cx<100&&fabsf(cz)<60)){ya=ch+lookx;pa=-.38f+looky;cam=carw(-3,10.85f,2.65f);if(engine||cranking)cam.y+=sinf(frame*3.7f)*(cranking?.03f:.01f);}
  else{ya=ch;pa=-.28f;cam.x=cx-sinf(ch)*48;cam.z=cz-cosf(ch)*48;cam.y=ground(cx,cz)+22;}
  cy_=cosf(ya);sy_=sinf(ya);cp=cosf(pa);sp=sinf(pa);
  /* only cells around the camera exist: new ones appear ahead, old ones vanish behind */
  int gx=(int)floorf(cam.x/16),gz=(int)floorf(cam.z/16);
  for(int j=gz-26;j<=gz+26;j++)for(int i=gx-20;i<=gx+20;i++){
    float x=i*16,z=j*16,mx=x+8-cam.x,mz=z+8-cam.z;
    if(mx*sy_+mz*cy_<-30)continue;
    {V m={x+8,ground(x+8,z+8),z+8,0,0};if(!seen(m,24))continue;}
    V a={x,ground(x,z)-.3f,z,x/48,z/48},b={x+16,ground(x+16,z)-.3f,z,(x+16)/48,z/48},
      c={x+16,ground(x+16,z+16)-.3f,z+16,(x+16)/48,(z+16)/48},d={x,ground(x,z+16)-.3f,z+16,x/48,(z+16)/48};
    tx0=sand0;tx1=sand1;tw0=th0=256;tw1=th1=64;quad(a,b,c,d,0);
  }
  tx0=road0;tx1=road1;tw0=512;th0=256;tw1=128;th1=64;
  for(int j=gz-26;j<=gz+26;j++){float z=j*16;
    {V m={0,roadh(z+8),z+8,0,0};if(!seen(m,26))continue;}
    V a={-20,roadh(z),z,z/96,0},b={20,roadh(z),z,z/96,.999f},c={20,roadh(z+16),z+16,(z+16)/96,.999f},d={-20,roadh(z+16),z+16,(z+16)/96,0};
    quad(a,b,c,d,0);
  }
  tx0=0;
  draw_garage();
  draw_props();
  for(int i=0;i<NTOOL;i++)if(i!=hand)mesh(tool[i].t,tool[i].m,tool[i].n,2,toolx(i),ground(toolx(i),toolz(i))+.3f,toolz(i),0,0);
  /* cacti and rocks: placed by a hash of the cell, so they appear ahead and vanish behind */
  for(int j=gz-18;j<=gz+18;j++)for(int i=gx-14;i<=gx+14;i++){
    unsigned h=(unsigned)i*73856093u^(unsigned)j*19349663u;h^=h>>13;h*=0x5bd1e995u;h^=h>>15;
    float x=i*16+(h>>8&7),z=j*16+(h>>11&7),mx=x-cam.x,mz=z-cam.z;
    if(fabsf(x)<30||(x>0&&x<120&&fabsf(z)<70)||mx*sy_+mz*cy_<-10)continue;
    float y=ground(x,z)-.5f,k=1+(h>>16&3)*.3f;
    if(h%19==0){box(x,y,z,2*k,14*k,2*k,0x4d7a3a);box(x-4*k,y+6*k,z+.3f,4*k,1.6f*k,1.4f*k,0x457034);box(x-4*k,y+6*k,z+.3f,1.6f*k,6*k,1.4f*k,0x4d7a3a);
      box(x+2*k,y+4*k,z+.3f,3*k,1.6f*k,1.4f*k,0x457034);box(x+3.6f*k,y+4*k,z+.3f,1.6f*k,5*k,1.4f*k,0x4d7a3a);}
    else if(h%11==0){V t={x,y+3*k,z},p[5]={{x-4*k,y,z},{x-k,y,z-3*k},{x+4*k,y,z-k},{x+2*k,y,z+3*k},{x-2*k,y,z+2*k}};
      for(int n=0;n<5;n++)tri(p[n],p[(n+1)%5],t,(n&1)?0x8a7158:0x9c8266);}
  }
  draw_trim(0,in0);
  draw_cab();
  for(int i=1;i<NPART;i++){
    if(i==11&&!it[i].s)draw_engine();
    else if(i==14)draw_seat();
    else if((i==6||i==7)&&!it[i].s)draw_trim(i,i==6?in6:in7);
    else if(i!=15||it[i].s)draw_part(i,!it[i].s,0);
  }
  if(!it[15].s)draw_wheel();
  if(hypotf(cam.x-cx,cam.z-cz)<120){draw_key();if(incar)draw_driver(gas_,brake_);}
  if(held>=0){V s=carw(part[held].c[0],part[held].c[1],part[held].c[2]);
    if(hypotf(s.x-it[held].x,s.z-it[held].z)<5){ghost=1;draw_part(held,1,0x20ff40);ghost=0;}}
  if(hand>=0&&!incar&&held<0){
#ifndef GPU
    for(int i=0;i<W*H;i++)zb[i]=0;
#endif
    float fx=sinf(yaw),fz=cosf(yaw);
    mesh(tool[hand].t,tool[hand].m,tool[hand].n,2,px+fx*7+fz*2.6f,ground(px,pz)+11-2.6f+pitch*7,pz+fz*7-fx*2.6f,yaw-1.2f,0);}
  if(!incar)draw_foot_hands();
  if(game>=0){int x0=W/2-150,y0=H-70;
    for(int x=0;x<300;x++){float f=x/300.f;
      rect(x0+x,y0,1,18,fabsf(f-nd)<.012f?0xffffff:fabsf(f-zone)<.09f?0x30c040:0x333333);}
    text(x0,y0-14,"X: YESILDE BAS   DAIRE: VAZGEC");}
  char b[64];
  snprintf(b,64,"BENZIN %d",(int)fuel);text(8,H-16,b);
  snprintf(b,64,"%d KM:H   %d M",(int)(fabsf(spd)*18),(int)(dist*1000));text(W-150,H-16,b);
  text(8,8,msg);
  text(8,24,incar?"UCGEN: IN  KARE: KAMERA":"UCGEN: ARABAYA BIN");
  if(!incar){rect(W/2-3,H/2,7,1,0xffffff);rect(W/2,H/2-3,1,7,0xffffff);}
  else{char g[16];snprintf(g,16,"VITES %d",gear);text(8,H-30,g);}
}
