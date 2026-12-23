#include <math.h>
#include <io/pad.h>
#include <sys/systime.h>
#include <sysutil/sysutil.h>
#include <tiny3d.h>
#include "data.h"

#define NTEX (sizeof(TEX)/sizeof(TEX[0]))
static u32 texoff[NTEX];
static int running=1;
static void on_sys(u64 status,u64 param,void *d){ if(status==SYSUTIL_EXIT_GAME) running=0; }

/* camera */
static float cx,cy,cz,syaw,cyaw,sp,cp;

static void load_textures(void){
  for(unsigned i=0;i<NTEX;i++){
    int n=TEX[i].s*TEX[i].s;
    u32 *m=(u32*)tiny3d_AllocTexture(n*4);
    for(int k=0;k<n;k++) m[k]=0xff000000u|TEX[i].a[k];
    texoff[i]=tiny3d_TextureOffset(m);
  }
}

/* the CPU only moves the corners; the RSX fills the pixels */
static void vertex(float x,float y,float z,float u,float v,u32 col){
  x-=cx; y-=cy; z-=cz;
  float rx=x*cyaw-z*syaw, fz=x*syaw+z*cyaw;
  float ry=y*cp-fz*sp, d=y*sp+fz*cp;
  tiny3d_VertexPos4(rx*1.25f, ry*2.222f, (d-1.0f)*1.001f, d);
  tiny3d_VertexColor(col);
  tiny3d_VertexTexture(u,v);
}

static void draw_mesh(const GTri *t,const unsigned char *m,int n){
  int last=-1, count=0;
  for(int k=0;k<n;k++){
    if(m[k]!=last || count>=1000){
      if(last>=0) tiny3d_End();
      last=m[k]; count=0;
      tiny3d_SetTexture(0,texoff[last],TEX[last].s,TEX[last].s,TEX[last].s*4,TINY3D_TEX_FORMAT_A8R8G8B8,TEXTURE_LINEAR);
      tiny3d_SetPolygon(TINY3D_TRIANGLES);
    }
    float p[3][3];
    for(int j=0;j<3;j++) for(int a=0;a<3;a++) p[j][a]=t[k].p[j*3+a]*0.01f;
    for(int j=0;j<3;j++) vertex(p[j][0],p[j][1],p[j][2],t[k].uv[j*2]/1024.0f,t[k].uv[j*2+1]/1024.0f,0xffffffff);
    count++;
  }
  if(last>=0) tiny3d_End();
}

/* car: same triangles, turned to face the garage door (-x) and moved to its spot */
static GTri car[30000];
static unsigned char carm[30000];
static int ncar;
static void build_car(void){
  for(int i=0;i<NPART;i++)
    for(int k=0;k<part[i].n && ncar<30000;k++,ncar++){
      GTri t=part[i].t[k];
      for(int j=0;j<3;j++){
        int x=t.p[j*3], z=t.p[j*3+2];
        t.p[j*3]=(short)(6000-z); t.p[j*3+2]=(short)x;
      }
      car[ncar]=t; carm[ncar]=part[i].m[k];
    }
}

static void bar(float x,float y,float w,float h){
  float q[4][2]={{x,y},{x+w,y},{x+w,y+h},{x,y+h}};
  tiny3d_SetPolygon(TINY3D_QUADS);
  for(int i=0;i<4;i++){ tiny3d_VertexPos(q[i][0],q[i][1],1); tiny3d_VertexColor(0xffff00ff); }
  tiny3d_End();
}
static void digit(float x,float y,int d){
  static const char *g[10]={"75557","26227","71747","71317","55711","74717","74757","71111","75757","75717"};
  for(int r=0;r<5;r++) for(int c=0;c<3;c++) if((g[d][r]-'0')&(4>>c)) bar(x+c*12,y+r*12,12,12);
}

int main(void){
  static float identity[16]={1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
  tiny3d_Init(8*1024*1024);
  ioPadInit(7);
  sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0,on_sys,NULL);
  load_textures();
  build_car();

  float yaw=1.5708f, pitch=-0.18f;
  cx=14; cy=14; cz=4;
  padInfo info; padData pad={0};
  u64 s0,ns; sysGetCurrentTime(&s0,&ns);
  int frames=0,fps=0;

  while(running){
    sysUtilCheckCallback();
    ioPadGetInfo(&info);
    if(info.status[0]){
      padData now; ioPadGetData(0,&now);
      if(now.len>0) pad=now;
      if(pad.len>0){
        float lx=((int)pad.ANA_L_H-128)/128.0f, ly=((int)pad.ANA_L_V-128)/128.0f;
        float rx=((int)pad.ANA_R_H-128)/128.0f, ry=((int)pad.ANA_R_V-128)/128.0f;
        if(fabsf(rx)>0.2f) yaw+=rx*0.05f;
        if(fabsf(ry)>0.2f) pitch-=ry*0.03f;
        if(fabsf(lx)>0.2f){ cx+=cosf(yaw)*lx*0.8f; cz-=sinf(yaw)*lx*0.8f; }
        if(fabsf(ly)>0.2f){ cx-=sinf(yaw)*ly*0.8f; cz-=cosf(yaw)*ly*0.8f; }
        if(pad.BTN_START) running=0;
      }
    }
    syaw=sinf(yaw); cyaw=cosf(yaw); sp=sinf(pitch); cp=cosf(pitch);

    tiny3d_Clear(0xff8fc0e0,TINY3D_CLEAR_ALL);
    tiny3d_Project3D();
    tiny3d_SetProjectionMatrix((MATRIX*)identity);
    tiny3d_SetMatrixModelView((MATRIX*)identity);
    draw_mesh(garm.t,garm.m,garm.n);
    draw_mesh(car,carm,ncar);

    frames++;
    u64 s; sysGetCurrentTime(&s,&ns);
    if(s!=s0){ fps=frames/(int)(s-s0); frames=0; s0=s; }
    tiny3d_Project2D();
    digit(40,30,(fps/10)%10); digit(90,30,fps%10);
    tiny3d_Flip();
  }
  return 0;
}
