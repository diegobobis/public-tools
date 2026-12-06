#include "ffgl/FFGL.h"
#include <OpenGL/OpenGL.h>
#include <dlfcn.h>
#include <array>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
static void check(bool b,const char* s){if(!b){std::fprintf(stderr,"FAIL: %s\n",s);std::exit(1);}}
static FFMixed ptr(void* p){FFMixed v{};v.PointerValue=p;return v;}
static FFMixed num(unsigned n){FFMixed v{};v.UIntValue=n;return v;}
int main(int argc,char**argv){
 check(argc==2,"binary path");CGLPixelFormatAttribute attrs[]={kCGLPFAAllowOfflineRenderers,kCGLPFAOpenGLProfile,(CGLPixelFormatAttribute)kCGLOGLPVersion_3_2_Core,(CGLPixelFormatAttribute)0};
 CGLPixelFormatObj fmt;CGLContextObj ctx;GLint count;
 check(CGLChoosePixelFormat(attrs,&fmt,&count)==kCGLNoError&&fmt,"pixel format");check(CGLCreateContext(fmt,nullptr,&ctx)==kCGLNoError,"context");CGLDestroyPixelFormat(fmt);CGLSetCurrentContext(ctx);
 std::printf("Renderer: %s\n",glGetString(GL_RENDERER));
 auto lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);check(lib,"load bundle");auto fn=(FF_Main_FuncPtr)dlsym(lib,"plugMain");check(fn,"plugMain");
 check(fn(FF_INITIALISE_V2,{},nullptr).UIntValue==FF_SUCCESS,"init");check(fn(FF_GET_NUM_PARAMETERS,{},nullptr).UIntValue==8,"params");
 for(unsigned i=0;i<4;++i){auto d=fn(FF_GET_PARAMETER_DEFAULT,num(i),nullptr);float f;std::memcpy(&f,&d.UIntValue,4);check(f==(i==0?0:i==1?3:i==2?2:30),"defaults");}
 FFGLViewportStruct vp{1,1,8,8};auto inst=fn(FF_INSTANTIATE_GL,ptr(&vp),nullptr).PointerValue;check(inst&&inst!=(void*)FF_FAIL,"instance");
 auto set=[&](unsigned i,float f){SetParameterStruct s{};s.ParameterNumber=i;std::memcpy(&s.NewParameterValue.UIntValue,&f,4);check(fn(FF_SET_PARAMETER,ptr(&s),inst).UIntValue==FF_SUCCESS,"set");};
 check(glGetError()==GL_NO_ERROR,"after instance");
 GLuint tex[2],fb[2];glGenTextures(2,tex);glGenFramebuffers(2,fb);
 for(int i=0;i<2;++i){glBindTexture(GL_TEXTURE_2D,tex[i]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,10,10,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);}
 for(int i=0;i<2;++i){glBindFramebuffer(GL_FRAMEBUFFER,fb[i]);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[1],0);}
 check(glGetError()==GL_NO_ERROR,"after texture setup");
 FFGLTextureStruct input{8,8,10,10,tex[0]};auto ip=&input;ProcessOpenGLStruct process{1,&ip,fb[0]};int frames=0;
 auto render=[&](int stamp,int grid,bool active){
  std::vector<unsigned char> pixels(400,0);
  for(int y=0;y<8;++y)for(int x=0;x<8;++x){int i=(y*10+x)*4;pixels[i]=y*8+x;pixels[i+1]=stamp;pixels[i+2]=70;pixels[i+3]=200;}
  glBindTexture(GL_TEXTURE_2D,tex[0]);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,10,10,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  check(glGetError()==GL_NO_ERROR,"after upload");
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fb[0]);glBindFramebuffer(GL_READ_FRAMEBUFFER,fb[1]);glDisable(GL_SCISSOR_TEST);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);glEnable(GL_SCISSOR_TEST);glScissor(0,0,1,1);glEnable(GL_FRAMEBUFFER_SRGB);
  auto err=glGetError();if(err)std::fprintf(stderr,"setup error code %x frame %d\n",err,frames);check(err==GL_NO_ERROR,"setup error");check(fn(FF_PROCESS_OPENGL,ptr(&process),inst).UIntValue==FF_SUCCESS,"process");check(glGetError()==GL_NO_ERROR,"GL error");
  GLint v;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&v);check(v==int(fb[1]),"read restore");glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&v);check(v==int(fb[0]),"draw restore");check(glIsEnabled(GL_SCISSOR_TEST)&&glIsEnabled(GL_FRAMEBUFFER_SRGB),"state restore");
  std::vector<unsigned char> out(400);glReadPixels(0,0,10,10,GL_RGBA,GL_UNSIGNED_BYTE,out.data());
  std::vector<int> mapping(grid*grid,-1);int block=4/grid;
  for(int y=0;y<10;++y)for(int x=0;x<10;++x){int i=(y*10+x)*4;bool inside=x>=1&&x<=8&&y>=1&&y<=8;
   if(!inside){check(out[i]==0&&out[i+3]==0,"viewport border");continue;}
   check(out[i+1]==stamp&&out[i+2]==70&&out[i+3]==200,"live update and alpha");int ox=x-1,oy=y-1,r=out[i];check(r<64,"valid source pixel");
   if(!active || ox<2 || ox>=6 || oy<2 || oy>=6){check(r==oy*8+ox,"outside ROI must match live exactly");continue;}
   int sx=r%8,sy=r/8;check(sx>=2&&sx<6&&sy>=2&&sy<6,"source stays inside camera area");sx-=2;sy-=2;ox-=2;oy-=2;int d=(oy/block)*grid+ox/block,s=(sy/block)*grid+sx/block;
   check(sx%block==ox%block&&sy%block==oy%block,"block spatial orientation");
   if(mapping[d]==-1)mapping[d]=s;check(mapping[d]==s,"whole rectangular block");
  }
  if(active){auto sorted=mapping;std::sort(sorted.begin(),sorted.end());for(int i=0;i<grid*grid;++i)check(sorted[i]==i,"permutation without duplicate or lost regions");}
  ++frames;return mapping;
 };
 auto time=[&](double t){check(fn(FF_SET_TIME,ptr(&t),inst).UIntValue==FF_SUCCESS,"host seconds");};
 set(3,5);set(1,2);set(2,2);set(4,.25f);set(5,.25f);set(6,.5f);set(7,.5f);
 time(0);render(1,2,false);set(0,1);auto previous=render(2,2,true);
 int moved=0;for(int i=0;i<4;++i)moved+=previous[i]!=i;check(moved==2,"only two blocks initially move");
 for(int n=1;n<50;++n){time(n/10.0);check(render(n+2,2,true)==previous,"five real seconds without changes");}
 time(5);auto next=render(55,2,true);int changes=0;for(int i=0;i<4;++i)changes+=next[i]!=previous[i];check(changes==2,"one pair at five seconds");
 time(100);previous=render(56,2,true);changes=0;for(int i=0;i<4;++i)changes+=next[i]!=previous[i];check(changes==2,"no catchup burst after pause");
 time(1);check(render(57,2,true)==previous,"backward time reset without motion");
 set(0,0);render(58,2,false);set(0,1);render(59,2,true);
 set(6,0);render(60,2,false); // empty area is a safe full passthrough
 set(6,.5f);set(3,30);time(2);previous=render(61,2,true);
 time(31.9);check(render(62,2,true)==previous,"30 second interval");time(32);check(render(63,2,true)!=previous,"30 second change");
 auto frozen=render(64,2,true);set(3,0);time(33);check(render(65,2,true)==frozen,"Still preserves exact current layout");
 time(99999);check(render(66,2,true)==frozen,"Still indefinitely with live content");
 time(0);check(render(67,2,true)==frozen,"Still survives time seek");
 set(3,300);time(1);check(render(68,2,true)==frozen,"resume keeps layout");
 time(300.9);check(render(69,2,true)==frozen,"five minute delay");
 time(301);check(render(70,2,true)!=frozen,"change at five minutes");
 set(3,0);set(0,0);render(71,2,false);set(0,1);time(302);auto fixed=render(72,2,true);
 time(40000);check(render(73,2,true)==fixed,"trigger in Still creates fixed arrangement");
 set(0,0);render(74,2,false);
 check(fn(FF_DEINSTANTIATE_GL,{},inst).UIntValue==FF_SUCCESS,"deinit instance");fn(FF_DEINITIALISE,{},nullptr);glDeleteTextures(2,tex);glDeleteFramebuffers(2,fb);dlclose(lib);CGLSetCurrentContext(nullptr);CGLDestroyContext(ctx);
 std::printf("PASS: %d frames; offset ROI isolation, source confinement, two-block changes, 5/30/300 seconds, Still and resume, pause/seek, release, empty ROI, alpha, viewport and GL state.\n",frames);
}
