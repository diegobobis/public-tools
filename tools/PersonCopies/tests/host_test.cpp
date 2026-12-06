#include "ffgl/FFGL.h"
#include <OpenGL/OpenGL.h>
#include <dlfcn.h>
#include <array>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <cmath>
#include <thread>
#include <chrono>
static void check(bool b,const char* s){if(!b){std::fprintf(stderr,"FAIL: %s\n",s);std::exit(1);}}
static FFMixed ptr(void* p){FFMixed v{};v.PointerValue=p;return v;}
static FFMixed num(unsigned n){FFMixed v{};v.UIntValue=n;return v;}
int main(int argc,char**argv){
 check(argc==2,"binary path");CGLPixelFormatAttribute attrs[]={kCGLPFAAllowOfflineRenderers,kCGLPFAOpenGLProfile,(CGLPixelFormatAttribute)kCGLOGLPVersion_3_2_Core,(CGLPixelFormatAttribute)0};
 CGLPixelFormatObj fmt;CGLContextObj ctx;GLint count;
 check(CGLChoosePixelFormat(attrs,&fmt,&count)==kCGLNoError&&fmt,"pixel format");check(CGLCreateContext(fmt,nullptr,&ctx)==kCGLNoError,"context");CGLDestroyPixelFormat(fmt);CGLSetCurrentContext(ctx);
 std::printf("Renderer: %s\n",glGetString(GL_RENDERER));
 auto lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);check(lib,"load bundle");auto fn=(FF_Main_FuncPtr)dlsym(lib,"plugMain");check(fn,"plugMain");
 check(fn(FF_INITIALISE_V2,{},nullptr).UIntValue==FF_SUCCESS,"init");check(fn(FF_GET_NUM_PARAMETERS,{},nullptr).UIntValue==4,"params");
 FFGLViewportStruct vp{1,1,8,8};auto inst=fn(FF_INSTANTIATE_GL,ptr(&vp),nullptr).PointerValue;check(inst&&inst!=(void*)FF_FAIL,"instance");
 auto set=[&](unsigned i,float f){SetParameterStruct s{};s.ParameterNumber=i;std::memcpy(&s.NewParameterValue.UIntValue,&f,4);check(fn(FF_SET_PARAMETER,ptr(&s),inst).UIntValue==FF_SUCCESS,"set");};
 check(glGetError()==GL_NO_ERROR,"after instance");
 GLuint tex[2],fb[2];glGenTextures(2,tex);glGenFramebuffers(2,fb);
 for(int i=0;i<2;++i){glBindTexture(GL_TEXTURE_2D,tex[i]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,10,10,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);}
 for(int i=0;i<2;++i){glBindFramebuffer(GL_FRAMEBUFFER,fb[i]);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[1],0);}
 check(glGetError()==GL_NO_ERROR,"after texture setup");
 FFGLTextureStruct input{8,8,10,10,tex[0]};auto ip=&input;ProcessOpenGLStruct process{1,&ip,fb[0]};int frames=0;
 auto render=[&](int stamp,float pairs,int shift,float opacity,bool enabled){
  set(0,pairs/5.f);set(1,shift/8.f);set(2,opacity);set(3,enabled?1.f:0.f);
  std::vector<unsigned char> pixels(400,0);
  for(int y=2;y<6;++y)for(int x=2;x<6;++x){int i=(y*10+x)*4;pixels[i]=y*8+x;pixels[i+1]=stamp;pixels[i+2]=70;pixels[i+3]=(x==3||x==4)?255:128;}
  glBindTexture(GL_TEXTURE_2D,tex[0]);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,10,10,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  check(glGetError()==GL_NO_ERROR,"after upload");
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fb[0]);glBindFramebuffer(GL_READ_FRAMEBUFFER,fb[1]);glDisable(GL_SCISSOR_TEST);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);glEnable(GL_SCISSOR_TEST);glScissor(0,0,1,1);glEnable(GL_FRAMEBUFFER_SRGB);
  auto err=glGetError();if(err)std::fprintf(stderr,"setup error code %x frame %d\n",err,frames);check(err==GL_NO_ERROR,"setup error");check(fn(FF_PROCESS_OPENGL,ptr(&process),inst).UIntValue==FF_SUCCESS,"process");check(glGetError()==GL_NO_ERROR,"GL error");
  GLint v;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&v);check(v==int(fb[1]),"read restore");glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&v);check(v==int(fb[0]),"draw restore");check(glIsEnabled(GL_SCISSOR_TEST)&&glIsEnabled(GL_FRAMEBUFFER_SRGB),"state restore");
  std::vector<unsigned char> out(400);glReadPixels(0,0,10,10,GL_RGBA,GL_UNSIGNED_BYTE,out.data());

  for(int y=0;y<10;++y)for(int x=0;x<10;++x){int i=(y*10+x)*4;bool inside=x>=1&&x<=8&&y>=1&&y<=8;
   if(!inside){check(out[i]==0&&out[i+3]==0,"viewport border");continue;}
   int ox=x-1,oy=y-1;
   auto sample=[&](int x){std::array<float,4> c{};if(x>=2&&x<6&&oy>=2&&oy<6){c={float(oy*8+x)/255,stamp/255.f,70/255.f,(x==3||x==4)?1.f:128/255.f};}return c;};
   auto over=[](std::array<float,4> front,std::array<float,4> back){for(int c=0;c<4;++c)front[c]+=back[c]*(1-front[3]);return front;};
   std::array<float,4> composite{};
   if(enabled&&shift>0){for(int k=5;k>=1;--k){float a=std::clamp(pairs-(k-1),0.f,1.f)*opacity;auto l=sample(ox+k*shift),r=sample(ox-k*shift);for(int c=0;c<4;++c){l[c]*=a;r[c]*=a;}composite=over(l,composite);composite=over(r,composite);}}
   composite=over(sample(ox),composite);
   for(int c=0;c<4;++c)check(std::abs(int(out[i+c])-int(std::lround(composite[c]*255)))<=1,"copies/foreground/alpha oracle");

  }
  ++frames;
 };
 for(float pairs:{0.f,.5f,1.f,1.5f,3.f,5.f})for(int spacing:{0,1,2,4})for(float opacity:{0.f,.5f,1.f})render(45,pairs,spacing,opacity,true);
 render(60,5,1,1,false);render(61,0,1,1,true);render(62,1,2,1,true);
 check(fn(FF_DEINSTANTIATE_GL,{},inst).UIntValue==FF_SUCCESS,"deinit instance");fn(FF_DEINITIALISE,{},nullptr);glDeleteTextures(2,tex);glDeleteFramebuffers(2,fb);dlclose(lib);CGLSetCurrentContext(nullptr);CGLDestroyContext(ctx);
 std::printf("PASS: %d frames; copy count/fade, spacing, opacity, foreground priority, partial alpha, clipping, bypass, live updates and GL state.\n",frames);
}
