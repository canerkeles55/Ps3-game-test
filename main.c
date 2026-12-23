#include <malloc.h>
#include <unistd.h>
#include <ppu-types.h>
#include <rsx/rsx.h>
#include <sysutil/sysutil.h>
#include <sysutil/video.h>
#include <io/pad.h>
#include "game.h"

static int running=1;
static void on_sys(u64 status,u64 param,void *data){ if(status==SYSUTIL_EXIT_GAME) running=0; }
static float axis(unsigned v){ float a=((int)v-128)/127.0f; return fabsf(a)<0.2f?0:a; }

int main(void){
  gcmContextData *ctx;
  void *host=memalign(1024*1024,32*1024*1024);
  rsxInit(&ctx,0x80000,32*1024*1024,host);

  videoState state; videoResolution res; videoConfiguration cfg;
  videoGetState(0,0,&state);
  videoGetResolution(state.displayMode.resolution,&res);
  memset(&cfg,0,sizeof(cfg));
  cfg.resolution=state.displayMode.resolution;
  cfg.format=VIDEO_BUFFER_FORMAT_XRGB;
  cfg.pitch=res.width*4;
  cfg.aspect=state.displayMode.aspect;
  videoConfigure(0,&cfg,NULL,0);
  gcmSetFlipMode(GCM_FLIP_VSYNC);

  u32 *buf[2]; u32 off;
  for(int i=0;i<2;i++){
    buf[i]=(u32*)rsxMemalign(64,res.width*res.height*4);
    rsxAddressToOffset(buf[i],&off);
    gcmSetDisplayBuffer(i,off,res.width*4,res.width,res.height);
  }

  ioPadInit(7);
  sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0,on_sys,NULL);
  game_init();

  padInfo info; padData data; In in; memset(&in,0,sizeof(in));
  int cur=0,first=1;
  while(running){
    sysUtilCheckCallback();
    ioPadGetInfo(&info);
    if(info.status[0]){
      ioPadGetData(0,&data);
      if(data.len>0){
        in.lx=axis(data.ANA_L_H); in.ly=axis(data.ANA_L_V);
        in.rx=axis(data.ANA_R_H); in.ry=axis(data.ANA_R_V);
        in.gas=data.BTN_R2; in.brake=data.BTN_L2;
        in.x=data.BTN_CROSS; in.tri=data.BTN_TRIANGLE;
        in.cir=data.BTN_CIRCLE; in.sq=data.BTN_SQUARE; in.sel=data.BTN_SELECT;
        if(data.BTN_START) running=0;
      }
    }
    update(in);
    draw();

    if(!first){ while(gcmGetFlipStatus()!=0) usleep(200); }
    gcmResetFlipStatus();
    for(u32 y=0;y<res.height;y++){
      u32 *d=buf[cur]+y*res.width, *s=fb+(y*H/res.height)*W;
      for(u32 x=0;x<res.width;x++) d[x]=s[x*W/res.width];
    }
    gcmSetFlip(ctx,cur);
    rsxFlushBuffer(ctx);
    gcmSetWaitFlip(ctx);
    cur^=1; first=0;
  }
  return 0;
}
