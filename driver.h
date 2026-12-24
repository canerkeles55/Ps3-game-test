/* surucu karakteri + gosterge */
#include "hands.h"
#include "skin.h"
#include "mask.h"
#include "cab.h"
#include "props.h"
#include "post.h"
static int gear=1,shift_t;static float lookx,looky,steer,temp;
static V L3(float x,float y,float z){V v={x,y,z,0,0};return v;}
static void skin(const unsigned*t,int w,int h){tx0=tx1=t;tw0=tw1=w;th0=th1=h;}
static void lit(V a,V b,V c,unsigned col);
/* govde ve kapilar: icten bakilan yuzeyler siyah kaplama, disi ayni pasli kalir */
static void draw_trim(int i,const signed char*in){
  for(int k=0;k<part[i].n;k++){
    if(i==0&&(post[k]||dupb[k]))continue;
    V p[3];float x=0,y=0,z=0;
    for(int j=0;j<3;j++){V q=gv(&part[i].t[k],j),w=carw(q.x,q.y,q.z);w.u=q.u;w.v=q.v;x+=q.x/3;y+=q.y/3;z+=q.z/3;p[j]=w;}
    int inside=0;
    if(in[k]){V a=p[0],b=p[1],c=p[2];
      float ux=b.x-a.x,uy=b.y-a.y,uz=b.z-a.z,vx_=c.x-a.x,vy=c.y-a.y,vz=c.z-a.z;
      float d=(uy*vz-uz*vy)*(cam.x-a.x)+(uz*vx_-ux*vz)*(cam.y-a.y)+(ux*vy-uy*vx_)*(cam.z-a.z);
      inside=d*in[k]>0;}
    if(inside){
      for(int j=0;j<3;j++){V q=gv(&part[i].t[k],j);p[j].u=(q.x+q.z*.6f)/3;p[j].v=(q.y+q.z*.4f)/3;}
      lit(p[0],p[1],p[2],0x121111);continue; /* kabinle ayni siyah */
    }else use(part[i].m[k]);
    tri(p[0],p[1],p[2],0);}
  tx0=0;
}
/* kullanicinin kabini: torpido, pedallar, vites */
/* duz renk + yumusak isik */
static void lit(V a,V b,V c,unsigned col){
  float ux=b.x-a.x,uy=b.y-a.y,uz=b.z-a.z,vx_=c.x-a.x,vy=c.y-a.y,vz=c.z-a.z;
  float nx=uy*vz-uz*vy,ny=uz*vx_-ux*vz,nz=ux*vy-uy*vx_,l=sqrtf(nx*nx+ny*ny+nz*nz)+1e-6f;
  float k=.8f+.9f*fabsf(nx*.3f+ny*.85f-nz*.43f)/l;int add=(int)((k-.8f)*14);
  int r=(int)((col>>16&255)*k)+add,g=(int)((col>>8&255)*k)+add,bl=(int)((col&255)*k)+add;
  tx0=0;tri(a,b,c,(r>255?255:r)<<16|(g>255?255:g)<<8|(bl>255?255:bl));
}
static void draw_cab(void){
  for(int k=0;k<(int)(sizeof(cabt)/sizeof(CTri));k++){const float*q=cabt[k].p;
    lit(carw(q[0],q[1],q[2]),carw(q[3],q[4],q[5]),carw(q[6],q[7],q[8]),cabt_c[k]);}
}
/* garaj arka plan esyalari */
static void prop(const CTri*t,int n,const unsigned*c,const unsigned*tex,int has,float x,float z,float a){
  float cs=cosf(a),sn=sinf(a),y=ground(x,z);
  {V m={x,y+3,z,0,0};if(!seen(m,12))return;}
  for(int k=0;k<n;k++){V p[3];
    for(int j=0;j<3;j++){const float*q=t[k].p+j*3;p[j]=L3(x+q[0]*cs+q[2]*sn,y+q[1],z-q[0]*sn+q[2]*cs);p[j].u=t[k].uv[j*2];p[j].v=t[k].uv[j*2+1];}
    if(has)skin(tex,256,256);else tx0=0;
    tri(p[0],p[1],p[2],c[k]);}
  tx0=0;
}
#define PROP(N,x,z,a) prop(N##_t,sizeof(N##_t)/sizeof(CTri),N##_c,N##_tex,N##_has,x,z,a)
static void draw_props(void){
  PROP(barrel,85,8,.3f);PROP(barrel,85.5f,12.5f,1.4f);PROP(boxes,84,-5,-1.57f);
  PROP(jerry,85,2.5f,.5f);PROP(boxes,34,-14,.2f);PROP(barrel,34,14.5f,0);PROP(jerry,39,-15.5f,1.9f);
}
/* koltuk: dikisli deri */
static void draw_seat(void){
  for(int k=0;k<part[14].n;k++){V p[3];
    for(int j=0;j<3;j++){V q=gv(&part[14].t[k],j),w;
      if(it[14].s)w=L3(it[14].x+q.x-part[14].c[0],it[14].y+q.y-part[14].c[1],it[14].z+q.z-part[14].c[2]);
      else w=carw(q.x,q.y,q.z);
      w.u=q.x/2.6f;w.v=(q.y+q.z)/2.6f;p[j]=w;}
    skin(k_seat,256,256);tri(p[0],p[1],p[2],0);}
  tx0=0;
}
/* orijinal direksiyon (parca 15): kendi ekseni etrafinda doner */
#define WR 1.2f
static V spin(V p,float a){
  float x=p.x-WX,y=p.y-WY,z=p.z-WZ,c=cosf(a),s=sinf(a),d=(y*NY+z*NZ)*(1-c);
  return L3(WX+x*c+(NY*z-NZ*y)*s, WY+y*c+NZ*x*s+NY*d, WZ+z*c-NY*x*s+NZ*d);
}
static void draw_wheel(void){
  for(int k=0;k<(int)(sizeof(whl)/sizeof(CTri));k++){V p[3];
    for(int j=0;j<3;j++){const float*q=whl[k].p+j*3;V r=spin(L3(q[0],q[1],q[2]),-steer);p[j]=carw(r.x,r.y,r.z);}
    lit(p[0],p[1],p[2],whl_c[k]);}
}
/* ---- kollar ve bacaklar (dunya koordinati) ---- */
static V vs(V a,V b){return L3(a.x-b.x,a.y-b.y,a.z-b.z);}
static V va(V a,V b,float k){return L3(a.x+b.x*k,a.y+b.y*k,a.z+b.z*k);}
static V vx(V a,V b){return L3(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static float vl(V a){return sqrtf(a.x*a.x+a.y*a.y+a.z*a.z)+1e-6f;}
static V vn(V a){float l=1/vl(a);return L3(a.x*l,a.y*l,a.z*l);}
/* mir: -1 sol uzuv; front: karakterin on yonu icin ipucu */
#define CS 2.75f /* karakter olcegi: koltuga gore */
static V dirw(float x,float y,float z){return vs(carw(x,y,z),carw(0,0,0));}
/* karakter icin yumusak isik: ten patlamasin */
static void shade(V a,V b,V c,unsigned col){
  V n=vn(vx(vs(b,a),vs(c,a)));float k=.62f+.34f*fabsf(n.x*.3f+n.y*.85f-n.z*.43f);
  tx0=0;tri(a,b,c,(int)((col>>16&255)*k)<<16|(int)((col>>8&255)*k)<<8|(int)((col&255)*k));
}
static void limb(const Limb*t,int n,V a,V b,V front,float mir){
  V d=vn(vs(b,a)),s=vn(vx(front,d)),f=vx(d,s);float len=vl(vs(b,a));
  for(int i=0;i<n;i++){V p[3];
    for(int j=0;j<3;j++){const float*q=t[i].p+j*3;p[j]=va(va(va(a,d,q[0]*len),s,q[1]*CS*mir),f,q[2]*CS);}
    shade(p[0],p[1],p[2],t[i].c);}
}
#define LIMB(N,a,b,f,m) limb(L_##N,sizeof(L_##N)/sizeof(Limb),a,b,f,m)
/* iki kemikli eklem: dirsek/diz pole yonune kirilir, gerekirse hafif uzar */
static V joint(V r,V t,float l1,float l2,V pole){
  V dv=vs(t,r);float d=vl(dv);if(d>(l1+l2)*.99f){float k=d/((l1+l2)*.99f);l1*=k;l2*=k;}
  V u=vn(dv);float a=(l1*l1-l2*l2+d*d)/(2*d),h=l1*l1-a*a;h=h>0?sqrtf(h):0;
  float pu=pole.x*u.x+pole.y*u.y+pole.z*u.z;V p=vn(va(pole,u,-pu));
  return va(va(r,u,a),p,h);
}
/* omuz -> avuc: el, hd yonunde kavrar */
static void arm(V sh,V grip,V hd,V pole,V front,float mir){
  hd=vn(hd);V wr=va(grip,hd,-.65f),el=joint(sh,wr,1.5f,1.7f,pole);
  LIMB(UA,sh,el,front,mir);LIMB(FA,el,wr,front,mir);LIMB(HA,wr,va(wr,hd,1.2f),front,mir);
}
static int frame,cranking,keyt;
#define KX -1.05f
#define KY 7.25f
#define KZ 6.3f
/* kontak: yuva + donen anahtar */
static void draw_key(void){
  float a=engine?1.57f:cranking?.9f+((frame&2)?.12f:0):0,c=cosf(a),s=sinf(a);
  for(int i=0;i<10;i++){float p=i*.628318f,q=p+.628318f;
    V o0=L3(KX+cosf(p)*.16f,KY+sinf(p)*.16f,KZ),o1=L3(KX+cosf(q)*.16f,KY+sinf(q)*.16f,KZ),
      b0=L3(o0.x,o0.y,KZ+.6f),b1=L3(o1.x,o1.y,KZ+.6f);
    lit(carw(o0.x,o0.y,o0.z),carw(o1.x,o1.y,o1.z),carw(b1.x,b1.y,b1.z),0x8a8a86);
    lit(carw(o0.x,o0.y,o0.z),carw(b1.x,b1.y,b1.z),carw(b0.x,b0.y,b0.z),0x8a8a86);
    lit(carw(KX,KY,KZ-.01f),carw(o0.x,o0.y,o0.z),carw(o1.x,o1.y,o1.z),0x303030);}
#define KP(u,v,w) carw(KX+((u)*c-(v)*s)*.7f,KY+((u)*s+(v)*c)*.7f,KZ-(w)*.7f)
  lit(KP(-.04f,-.1f,0),KP(.04f,-.1f,0),KP(.04f,-.1f,.28f),0xd8d4c8);
  lit(KP(-.06f,-.24f,.25f),KP(.06f,-.24f,.25f),KP(.06f,.24f,.25f),0xd0a840);
  lit(KP(-.06f,-.24f,.25f),KP(.06f,.24f,.25f),KP(-.06f,.24f,.25f),0xd0a840);
  lit(KP(0,-.24f,.25f),KP(0,.24f,.25f),KP(0,.2f,.55f),0x222222);
  lit(KP(0,-.24f,.25f),KP(0,.2f,.55f),KP(0,-.2f,.55f),0x222222);
#undef KP
}
/* motor blogu: mars basarken sert, rolantide hafif sallanir */
static void draw_engine(void){
  float amp=cranking?.22f:engine?.09f:0;
  float jx=sinf(frame*2.3f)*amp,jy=sinf(frame*3.7f)*amp,roll=sinf(frame*1.7f)*amp*.22f,cr=cosf(roll),sr=sinf(roll);
  for(int k=0;k<part[11].n;k++){V p[3];
    for(int j=0;j<3;j++){V q=gv(&part[11].t[k],j);
      float x=q.x-part[11].c[0],y=q.y-part[11].c[1];
      V w=carw(part[11].c[0]+x*cr-y*sr+jx,part[11].c[1]+x*sr+y*cr+jy,q.z);w.u=q.u;w.v=q.v;p[j]=w;}
    use(part[11].m[k]);tri(p[0],p[1],p[2],0);}
  tx0=0;
}
static V rim(float a){ /* direksiyon simidi uzerinde nokta */
  return L3(WX+cosf(a)*WR,WY+sinf(a)*WR*NZ,WZ-sinf(a)*WR*NY);
}
static void draw_driver(float gas,float brake){
  V up=dirw(0,1,0),fw=dirw(0,0,1);
  V hip=carw(-3,5.9f,2.4f),neck=carw(-3,9.6f,2.05f);
  LIMB(TO,hip,neck,fw,1);
  if(!fp)LIMB(HE,neck,carw(-3,11.6f,2.2f),fw,1);
  for(int s=-1;s<=1;s+=2){
    /* direksiyonda 10 ve 2 yonu */
    float ang=(s<0?2.44f:.7f)+steer;V g=rim(ang),hd=L3(-s*.2f,.3f,1);
    if(it[15].s){g=L3(-3+s*.9f,6.6f,4.2f);}
    if(s>0){
      V to=g,td=hd;float t=0;
      if(shift_t>0){t=shift_t>12?(18-shift_t)/6.f:shift_t<6?shift_t/6.f:1;to=L3(0,7.15f,5.45f);td=L3(.3f,-.3f,1);}
      if(cranking||keyt>0){t=keyt>0&&!cranking?fminf(keyt/10.f,1):1;to=L3(KX,KY,KZ-.45f);td=L3(.2f,-.1f,1);}
      g=va(g,vs(to,g),t);hd=va(hd,vs(td,hd),t);
    }
    V sh=carw(-3+s*1.5f,9.0f,2.15f);
    arm(sh,carw(g.x,g.y,g.z),dirw(hd.x,hd.y,hd.z),dirw(s*.8f,-1,0),up,s);
    /* bacaklar: ayaklar pedalda */
    float press=s>0?fmaxf(gas,brake):0;
    V h=carw(-3+s*.75f,5.9f,2.4f),
      ft=carw(s<0?-4.4f:(brake>gas?-3.35f:-2.25f),4.35f-press*.15f,7.1f+press*.35f);
    V kn=joint(h,ft,2.65f,3.3f,va(up,dirw(s*.25f,0,0),1));
    LIMB(TH,h,kn,up,s);LIMB(SH,kn,ft,va(fw,up,.5f),s);
  }
}
/* yaya: tasinan parca / alet elde */
static void draw_foot_hands(void){
  if(held<0&&hand<0)return;
  float fx=sinf(yaw),fz=cosf(yaw),ey=ground(px,pz)+11;
  V eye=L3(px,ey,pz),F=L3(fx,0,fz),R=L3(fz,0,-fx);
  for(int s=-1;s<=1;s+=2){
    if(held<0&&s<0)continue;
    V sh=va(va(va(eye,R,s*2.4f),F,.6f),L3(0,1,0),-3.4f),t;
    if(held>=0){V c=L3(it[held].x,it[held].y,it[held].z);
      float w=fminf(half_[held],3.2f);
      t=va(va(c,R,s*w),F,-fminf(half_[held],2.f));t.y-=.5f;
     }
    else t=va(va(va(eye,F,6.4f),R,2.4f),L3(0,1,0),-2.7f+pitch*6.4f);
    sh=va(t,vn(vs(sh,t)),3.6f);
    arm(sh,t,va(F,R,-s*.25f),va(L3(0,-1,0),R,s*.6f),L3(0,1,0),s);
  }
}
