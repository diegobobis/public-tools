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
 check(argc==3,"binary path");CGLPixelFormatAttribute attrs[]={kCGLPFAAllowOfflineRenderers,kCGLPFAOpenGLProfile,(CGLPixelFormatAttribute)kCGLOGLPVersion_3_2_Core,(CGLPixelFormatAttribute)0};
 CGLPixelFormatObj fmt;CGLContextObj ctx;GLint count;
 check(CGLChoosePixelFormat(attrs,&fmt,&count)==kCGLNoError&&fmt,"pixel format");check(CGLCreateContext(fmt,nullptr,&ctx)==kCGLNoError,"context");CGLDestroyPixelFormat(fmt);CGLSetCurrentContext(ctx);
 std::printf("Renderer: %s\n",glGetString(GL_RENDERER));
 auto lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);check(lib,"load bundle");auto fn=(FF_Main_FuncPtr)dlsym(lib,"plugMain");check(fn,"plugMain");
 check(fn(FF_INITIALISE_V2,{},nullptr).UIntValue==FF_SUCCESS,"init");check(fn(FF_GET_NUM_PARAMETERS,{},nullptr).UIntValue==8,"params");
 FFGLViewportStruct vp{1,1,8,8};auto inst=fn(FF_INSTANTIATE_GL,ptr(&vp),nullptr).PointerValue;check(inst&&inst!=(void*)FF_FAIL,"instance");
 auto set=[&](unsigned i,float f){SetParameterStruct s{};s.ParameterNumber=i;std::memcpy(&s.NewParameterValue.UIntValue,&f,4);check(fn(FF_SET_PARAMETER,ptr(&s),inst).UIntValue==FF_SUCCESS,"set");};
 check(glGetError()==GL_NO_ERROR,"after instance");
 GLuint tex[2],fb[2];glGenTextures(2,tex);glGenFramebuffers(2,fb);
 for(int i=0;i<2;++i){glBindTexture(GL_TEXTURE_2D,tex[i]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,10,10,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);}
 for(int i=0;i<2;++i){glBindFramebuffer(GL_FRAMEBUFFER,fb[i]);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[1],0);}
 check(glGetError()==GL_NO_ERROR,"after texture setup");
 FFGLTextureStruct input{8,8,10,10,tex[0]};auto ip=&input;ProcessOpenGLStruct process{1,&ip,fb[0]};int frames=0;
 auto render=[&](int stamp,int mode,int expectedStamp=-1){
  if(expectedStamp<0)expectedStamp=stamp;
  std::vector<unsigned char> pixels(400,0);
  for(int y=0;y<8;++y)for(int x=0;x<8;++x){int i=(y*10+x)*4;pixels[i]=y*8+x;pixels[i+1]=stamp;pixels[i+2]=70;pixels[i+3]=200;}
  glBindTexture(GL_TEXTURE_2D,tex[0]);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,10,10,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  check(glGetError()==GL_NO_ERROR,"after upload");
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fb[0]);glBindFramebuffer(GL_READ_FRAMEBUFFER,fb[1]);glDisable(GL_SCISSOR_TEST);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);glEnable(GL_SCISSOR_TEST);glScissor(0,0,1,1);glEnable(GL_FRAMEBUFFER_SRGB);
  auto err=glGetError();if(err)std::fprintf(stderr,"setup error code %x frame %d\n",err,frames);check(err==GL_NO_ERROR,"setup error");check(fn(FF_PROCESS_OPENGL,ptr(&process),inst).UIntValue==FF_SUCCESS,"process");check(glGetError()==GL_NO_ERROR,"GL error");
  GLint v;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&v);check(v==int(fb[1]),"read restore");glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&v);check(v==int(fb[0]),"draw restore");check(glIsEnabled(GL_SCISSOR_TEST)&&glIsEnabled(GL_FRAMEBUFFER_SRGB),"state restore");
  std::vector<unsigned char> out(400);glReadPixels(0,0,10,10,GL_RGBA,GL_UNSIGNED_BYTE,out.data());

  for(int y=0;y<10;++y)for(int x=0;x<10;++x){int i=(y*10+x)*4;bool inside=x>=1&&x<=8&&y>=1&&y<=8;
   if(!inside){check(out[i]==0&&out[i+3]==0,"viewport border");continue;}
   if(mode==-3)continue;
   int ox=x-1,oy=y-1;float alpha=oy>=4?(ox<4?1.f:128.f/255.f):0.f;
   if(mode==-2)alpha=0;else if(mode==-1)alpha=1;else if(mode==2)alpha=1-alpha;
   auto near=[&](int got,float want){check(std::abs(got-int(std::lround(want)))<=1,"native soft alpha / frame pairing");};
   if(mode==1){near(out[i],alpha*200);near(out[i+1],alpha*200);near(out[i+2],alpha*200);check(out[i+3]==255,"mask alpha");}
   else{near(out[i],alpha*(oy*8+ox));near(out[i+1],alpha*expectedStamp);near(out[i+2],alpha*70);near(out[i+3],alpha*200);}

  }
  ++frames;
 };
 set(0,0);for(int n=0;n<10;++n)render(10+n,-1);
 if(std::strcmp(argv[2],"actual-infer")==0){
  set(0,1);bool ready=false;
  for(int n=0;n<250;++n){render(30,-3);auto state=(const char*)fn(FF_GET_PARAMETER,num(6),inst).PointerValue;
   if(state&&std::strcmp(state,"Ready")==0){ready=true;break;}
   std::this_thread::sleep_for(std::chrono::milliseconds(20));
  }
  check(ready,"real bundled model produces Ready through FFGL");
 }
 bool synthetic=std::strcmp(argv[2],"synthetic")==0;
 if(synthetic){
  set(0,1);render(20,-2);render(21,0,20);set(2,1);render(22,1,20);set(2,2);render(23,2,20);
  set(0,0);render(24,-1);set(0,1);set(2,0);render(25,-2);render(26,0,25);
  set(7,1);render(27,-2);render(28,0,27);set(7,0);
 }

 check(fn(FF_DEINSTANTIATE_GL,{},inst).UIntValue==FF_SUCCESS,"deinit instance");fn(FF_DEINITIALISE,{},nullptr);glDeleteTextures(2,tex);glDeleteFramebuffers(2,fb);dlclose(lib);CGLSetCurrentContext(nullptr);CGLDestroyContext(ctx);
 std::printf("PASS: %s, %d frames; GL loading, pass-through, state restoration; synthetic mode also checks mask orientation, premultiplied alpha, inverse and reset.\n",argv[2],frames);
}
