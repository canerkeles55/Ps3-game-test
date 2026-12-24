#include <math.h>
#include <string.h>
#include <io/pad.h>
#include <sysutil/sysutil.h>
#include <tiny3d.h>
#define GPU
#include "game.h"

static int running=1;
static void on_sys(u64 status,u64 param,void *d){ if(status==SYSUTIL_EXIT_GAME) running=0; }
static float axis(unsigned v){ float a=((int)v-128)/127.0f; return fabsf(a)<0.2f?0:a; }

/* dokular ilk kullanimda ekran karti bellegine kopyalanir */
static struct{const unsigned*p;u32 off;}tc[512];static int ntc;
static u32 tex_off(const unsigned*p,int w,int h){
  for(int i=0;i<ntc;i++)if(tc[i].p==p)return tc[i].off;
  u32 *m=(u32*)tiny3d_AllocTexture(w*h*4);
  for(int k=0;k<w*h;k++)m[k]=0xff000000u|p[k];
  u32 o=tiny3d_TextureOffset(m);
  if(ntc<512){tc[ntc].p=p;tc[ntc].off=o;ntc++;}
  return o;
}
/* ayni dokulu ucgenler tek seferde gonderilir */
static const unsigned*cur;static int cnt=-1;
static void flush(void){ if(cnt>=0)tiny3d_End(); cnt=-1; }
static void raster(V a,V b,V c,unsigned col){
  if(cnt<0||cur!=tx0||cnt>900){
    flush();cur=tx0;cnt=0;
    if(tx0)tiny3d_SetTexture(0,tex_off(tx0,tw0,th0),tw0,th0,tw0*4,TINY3D_TEX_FORMAT_A8R8G8B8,TEXTURE_LINEAR);
    tiny3d_SetPolygon(TINY3D_TRIANGLES);
  }
  V p[3]={a,b,c};
  unsigned k=col>255?255:col;
  u32 rgba=tx0?(k<<24|k<<16|k<<8|0xff):(col<<8|(ghost?0x70:0xff));
  for(int i=0;i<3;i++){
    tiny3d_VertexPos(p[i].x,p[i].y,p[i].z);
    tiny3d_VertexColor(rgba);
    if(tx0)tiny3d_VertexTexture(p[i].u,p[i].v);
  }
  cnt+=3;
}
static int hud;
static void rect(int x,int y,int w,int h,unsigned c){
  if(!hud){flush();tiny3d_Project2D();hud=1;}
  float sx=848.f/854,sy=512.f/480,q[4][2]={{x,y},{x+w,y},{x+w,y+h},{x,y+h}};
  tiny3d_SetPolygon(TINY3D_QUADS);
  for(int i=0;i<4;i++){tiny3d_VertexPos(q[i][0]*sx,q[i][1]*sy,1);tiny3d_VertexColor(c<<8|0xff);}
  tiny3d_End();
}
/* Tiny3D viewport is width/1920, height/1080, so a normal NDC projection
   collapses the world to a few pixels. cot=1 and knf=1/(1200*aspect) puts
   the old focal length (0.625*screenW) back on that virtual screen.
   2D mode ignores this matrix and forces identity. */
static void set_camera_proj(void){
  float w=Video_Resolution.width, h=Video_Resolution.height;
  if(h<1.f){ w=1920.f; h=1080.f; }
  float aspect=(w/h)*(1080.f/1920.f);
  float knf=1.f/(1200.f*aspect);
  float farp=10000.f;
  float nearp=knf*farp/(farp+knf);
  MATRIX proj=MatrixProjPerspective(90.f, aspect, nearp, farp);
  tiny3d_SetProjectionMatrix(&proj);
  tiny3d_SetMatrixModelView(NULL);
}

int main(void){
  tiny3d_Init(8*1024*1024);
  ioPadInit(7);
  sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0,on_sys,NULL);
  game_init();
  padInfo info; padData pad; In in; memset(&in,0,sizeof(in));
  while(running){
    sysUtilCheckCallback();
    ioPadGetInfo(&info);
    if(info.status[0]){
      ioPadGetData(0,&pad);
      if(pad.len>0){
        in.lx=axis(pad.ANA_L_H); in.ly=axis(pad.ANA_L_V);
        in.rx=axis(pad.ANA_R_H); in.ry=axis(pad.ANA_R_V);
        in.gas=pad.BTN_R2; in.brake=pad.BTN_L2;
        in.x=pad.BTN_CROSS; in.tri=pad.BTN_TRIANGLE;
        in.cir=pad.BTN_CIRCLE; in.sq=pad.BTN_SQUARE;
        if(pad.BTN_START) running=0;
      }
    }
    update(in);
    tiny3d_Clear(0xff8fc0e0,TINY3D_CLEAR_ALL);
    tiny3d_Project3D();
    set_camera_proj();
    hud=0;
    draw();
    { /* FPS sayaci: PS3 zaman sayaci 79.8 MHz */
      static unsigned long long t0;static int n,fps;char s[16];
      unsigned long long t=__builtin_ppc_get_timebase();n++;
      if(t-t0>=79800000ull){fps=n;n=0;t0=t;}
      snprintf(s,16,"FPS %d",fps);text(780,10,s);
    }
    flush();
    tiny3d_Flip();
  }
  return 0;
}
