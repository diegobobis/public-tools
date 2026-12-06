// Copyright (c) 2026 Diego Bobis. MIT License.
#include "ffgl/FFGLPluginSDK.h"
#include "ffgl/FFGLLog.h"
#include "Segmentation.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <memory>
struct GLState{
 GLint read,draw,program,vao,active,tex[2],sampler[2],pack,unpack,vp[4],pixel[8];GLboolean enables[7],color[4];
 const GLenum caps[7]={GL_BLEND,GL_DEPTH_TEST,GL_STENCIL_TEST,GL_CULL_FACE,GL_SCISSOR_TEST,GL_FRAMEBUFFER_SRGB,GL_RASTERIZER_DISCARD};
 const GLenum stores[8]={GL_PACK_ALIGNMENT,GL_PACK_ROW_LENGTH,GL_PACK_SKIP_PIXELS,GL_PACK_SKIP_ROWS,GL_UNPACK_ALIGNMENT,GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_PIXELS,GL_UNPACK_SKIP_ROWS};
 GLState(){
  glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);glGetIntegerv(GL_CURRENT_PROGRAM,&program);glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vao);glGetIntegerv(GL_VIEWPORT,vp);glGetIntegerv(GL_ACTIVE_TEXTURE,&active);
  for(int i=0;i<2;++i){glActiveTexture(GL_TEXTURE0+i);glGetIntegerv(GL_TEXTURE_BINDING_2D,&tex[i]);glGetIntegerv(GL_SAMPLER_BINDING,&sampler[i]);glBindSampler(i,0);}
  glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pack);glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&unpack);glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
  for(int i=0;i<8;++i){glGetIntegerv(stores[i],&pixel[i]);glPixelStorei(stores[i],i==0||i==4?1:0);}
  for(int i=0;i<7;++i){enables[i]=glIsEnabled(caps[i]);glDisable(caps[i]);}glGetBooleanv(GL_COLOR_WRITEMASK,color);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
 }
 ~GLState(){
  glBindFramebuffer(GL_READ_FRAMEBUFFER,read);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);glUseProgram(program);glBindVertexArray(vao);glViewport(vp[0],vp[1],vp[2],vp[3]);
  for(int i=0;i<2;++i){glActiveTexture(GL_TEXTURE0+i);glBindTexture(GL_TEXTURE_2D,tex[i]);glBindSampler(i,sampler[i]);}glActiveTexture(active);
  glBindBuffer(GL_PIXEL_PACK_BUFFER,pack);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,unpack);for(int i=0;i<8;++i)glPixelStorei(stores[i],pixel[i]);
  for(int i=0;i<7;++i)if(enables[i])glEnable(caps[i]);glColorMask(color[0],color[1],color[2],color[3]);
 }
};
static const char* vertex=R"(#version 330 core
out vec2 uv;
void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);uv=p;gl_Position=vec4(p*2.0-1.0,0,1);}
)";
static const char* fragment=R"(#version 330 core
in vec2 uv;out vec4 outColor;
uniform sampler2D inputTex,maskTex;
uniform vec2 inputMax;
uniform float softness,threshold;
uniform int validMask,mode,enabled;
void main(){
 vec4 c=texture(inputTex,uv*inputMax);
 if(enabled==0){outColor=c;return;}
 float a=0.;
 if(validMask!=0){float m=texture(maskTex,vec2(uv.x,1.-uv.y)).r;float s=max(.001,softness*.25);a=smoothstep(threshold-s,threshold+s,m);}
 if(mode==1){outColor=vec4(vec3(a*c.a),1);return;}
 if(validMask==0){outColor=c;return;}
 if(mode==2)a=1.-a;
 outColor=c*a; // both RGB and alpha remain premultiplied
}
)";
static GLuint shader(GLenum type,const char* code){GLuint id=glCreateShader(type);glShaderSource(id,1,&code,nullptr);glCompileShader(id);GLint ok;glGetShaderiv(id,GL_COMPILE_STATUS,&ok);if(!ok){glDeleteShader(id);return 0;}return id;}
class PersonCut:public CFFGLPlugin{
public:
 PersonCut():CFFGLPlugin(false){
  SetMinInputs(1);SetMaxInputs(1);SetParamInfo(0,"Enabled",FF_TYPE_BOOLEAN,true);
  SetOptionParamInfo(1,"Quality",3,1.f);SetParamElementInfo(1,0,"Fast",0);SetParamElementInfo(1,1,"Balanced",1);SetParamElementInfo(1,2,"Detailed",2);
  SetOptionParamInfo(2,"Output",3,0.f);SetParamElementInfo(2,0,"Person Cutout",0);SetParamElementInfo(2,1,"Mask",1);SetParamElementInfo(2,2,"Background Only",2);
  SetParamInfo(3,"Softness",FF_TYPE_STANDARD,.2f);SetParamInfo(4,"Threshold",FF_TYPE_STANDARD,.5f);
  SetOptionParamInfo(5,"AI FPS",4,15.f);int fps[]={5,10,15,30};for(int i=0;i<4;++i){char label[12];std::snprintf(label,sizeof(label),"%d",fps[i]);SetParamElementInfo(5,i,label,float(fps[i]));}
  SetParamInfo(6,"Status",FF_TYPE_TEXT,"Starting");
 }
 FFResult SetFloatParameter(unsigned i,float v)override{
  if(!std::isfinite(v))return FF_FAIL;
  if(i==0){enabled.store(v>=.5);return FF_SUCCESS;}if(i==1){quality.store(int(std::lround(std::clamp(v,0.f,2.f))));return FF_SUCCESS;}if(i==2){output.store(int(std::lround(std::clamp(v,0.f,2.f))));return FF_SUCCESS;}
  if(i==3){softness.store(std::clamp(v,0.f,1.f));return FF_SUCCESS;}if(i==4){threshold.store(std::clamp(v,0.f,1.f));return FF_SUCCESS;}if(i==5){rate.store(int(std::lround(std::clamp(v,1.f,30.f))));return FF_SUCCESS;}return FF_FAIL;
 }
 float GetFloatParameter(unsigned i)override{switch(i){case 0:return enabled;case 1:return quality;case 2:return output;case 3:return softness;case 4:return threshold;case 5:return rate;default:return 0;}}
 FFResult SetTextParameter(unsigned i,const char*)override{return i==6?FF_SUCCESS:FF_FAIL;}
 char* GetTextParameter(unsigned i)override{if(i!=6)return nullptr;const char* labels[]={"Starting","Detecting","Ready","Vision error: see Arena log","Disabled"};return const_cast<char*>(labels[status.load()]);}
 FFResult InitGL(const FFGLViewportStruct* vp)override{
  if(!vp)return FF_FAIL;GLState state;
  auto v=shader(GL_VERTEX_SHADER,vertex),f=shader(GL_FRAGMENT_SHADER,fragment);if(!v||!f){if(v)glDeleteShader(v);if(f)glDeleteShader(f);return FF_FAIL;}
  program=glCreateProgram();glAttachShader(program,v);glAttachShader(program,f);glLinkProgram(program);glDeleteShader(v);glDeleteShader(f);GLint ok;glGetProgramiv(program,GL_LINK_STATUS,&ok);if(!ok)return FF_FAIL;
  glGenVertexArrays(1,&vao);glGenFramebuffers(1,&sourceFBO);glGenFramebuffers(1,&smallFBO);glGenTextures(1,&smallTex);glGenTextures(1,&maskTex);
  glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,maskTex);setupTexture();unsigned char zero=0;glTexImage2D(GL_TEXTURE_2D,0,GL_R8,1,1,0,GL_RED,GL_UNSIGNED_BYTE,&zero);
  engine=std::make_unique<Segmentation>();return CFFGLPlugin::InitGL(vp);
 }
 FFResult DeInitGL()override{engine.reset();if(program)glDeleteProgram(program);if(vao)glDeleteVertexArrays(1,&vao);glDeleteFramebuffers(1,&sourceFBO);glDeleteFramebuffers(1,&smallFBO);glDeleteTextures(1,&smallTex);glDeleteTextures(1,&maskTex);program=vao=sourceFBO=smallFBO=smallTex=maskTex=0;return FF_SUCCESS;}
 unsigned Disconnect()override{++generation;hasMask=false;activeW=0;return FF_SUCCESS;}
 FFResult ProcessOpenGL(ProcessOpenGLStruct* p)override{
  if(!p||p->numInputTextures<1||!p->inputTextures||!p->inputTextures[0]||!engine)return FF_FAIL;auto t=*p->inputTextures[0];if(!t.Handle||!t.Width||!t.Height||t.Width>t.HardwareWidth||t.Height>t.HardwareHeight)return FF_FAIL;
  GLState restore;double now=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();int q=quality.load();bool on=enabled.load();
  if(t.Width!=activeW||t.Height!=activeH||q!=activeQ||on!=activeOn){++generation;hasMask=false;activeW=t.Width;activeH=t.Height;activeQ=q;activeOn=on;nextRequest=0;status=on?1:4;}
  MaskResult result;
  if(engine->take(result)&&result.generation==generation){
   if(result.error.empty()&&!result.pixels.empty()){
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,maskTex);glTexImage2D(GL_TEXTURE_2D,0,GL_R8,result.width,result.height,0,GL_RED,GL_UNSIGNED_BYTE,result.pixels.data());hasMask=true;lastMask=now;status=2;
   }else{hasMask=false;status=3;nextRequest=now+2.;FFGLLog::LogToHost(result.error.c_str());}
  }
  if(hasMask&&now-lastMask>1.){hasMask=false;status=1;}
  if(on&&now>=nextRequest&&engine->ready()){
   float scale=std::min(1.f,512.f/std::max(t.Width,t.Height));int w=std::max(1,int(t.Width*scale)),h=std::max(1,int(t.Height*scale));
   glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,smallTex);
   if(w!=smallW||h!=smallH){setupTexture();glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);smallW=w;smallH=h;}
   glBindFramebuffer(GL_READ_FRAMEBUFFER,sourceFBO);glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t.Handle,0);glReadBuffer(GL_COLOR_ATTACHMENT0);
   glBindFramebuffer(GL_DRAW_FRAMEBUFFER,smallFBO);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,smallTex,0);glDrawBuffer(GL_COLOR_ATTACHMENT0);
   if(glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE){
    glBlitFramebuffer(0,0,t.Width,t.Height,0,0,w,h,GL_COLOR_BUFFER_BIT,GL_LINEAR);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,smallFBO);glReadBuffer(GL_COLOR_ATTACHMENT0);std::vector<unsigned char> bottom(size_t(w)*h*4),top(bottom.size());glReadPixels(0,0,w,h,GL_BGRA,GL_UNSIGNED_BYTE,bottom.data());
    for(int y=0;y<h;++y)std::memcpy(top.data()+size_t(y)*w*4,bottom.data()+size_t(h-1-y)*w*4,w*4);
    engine->submit(std::move(top),w,h,q,generation);
   }else{status=3;}
   nextRequest=now+1./rate.load();
  }
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER,p->HostFBO);auto vp=currentViewport;glViewport(vp.x,vp.y,vp.width,vp.height);glUseProgram(program);glBindVertexArray(vao);
  glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,t.Handle);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,maskTex);
  glUniform1i(glGetUniformLocation(program,"inputTex"),0);glUniform1i(glGetUniformLocation(program,"maskTex"),1);
  glUniform2f(glGetUniformLocation(program,"inputMax"),float(t.Width)/t.HardwareWidth,float(t.Height)/t.HardwareHeight);
  glUniform1f(glGetUniformLocation(program,"softness"),softness);glUniform1f(glGetUniformLocation(program,"threshold"),threshold);
  glUniform1i(glGetUniformLocation(program,"validMask"),hasMask);glUniform1i(glGetUniformLocation(program,"mode"),output);glUniform1i(glGetUniformLocation(program,"enabled"),on);glDrawArrays(GL_TRIANGLES,0,3);
  return FF_SUCCESS;
 }
private:
 static void setupTexture(){glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);}
 std::atomic<bool>enabled{true};std::atomic<int>quality{1},output{0},rate{15},status{0};std::atomic<float>softness{.2f},threshold{.5f};
 std::unique_ptr<Segmentation>engine;GLuint program=0,vao=0,sourceFBO=0,smallFBO=0,smallTex=0,maskTex=0;
 uint64_t generation=0;unsigned activeW=0,activeH=0;int activeQ=-1,smallW=0,smallH=0;bool activeOn=false,hasMask=false;double nextRequest=0,lastMask=0;
};
static CFFGLPluginInfo info(PluginFactory<PersonCut>,"DBPC","PersonCut",2,2,0,1,FF_EFFECT,"Experimental local person segmentation. Requires macOS 12+.","Diego Bobis - MIT. Vision inference runs asynchronously.");
