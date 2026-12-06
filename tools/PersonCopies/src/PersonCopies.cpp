// Copyright (c) 2026 Diego Bobis. MIT License.
#include "ffgl/FFGLPluginSDK.h"
#include "GLState.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
static const char* vs=R"(#version 330 core
out vec2 uv;
void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);uv=p;gl_Position=vec4(p*2.-1.,0,1);}
)";
static const char* fs=R"(#version 330 core
in vec2 uv;out vec4 outColor;
uniform sampler2D source;
uniform vec2 maxUV,halfPixel;
uniform float pairs,spacing,opacity;
uniform int enabled;
vec4 sampleAt(vec2 p){
 if(any(lessThan(p,vec2(0)))||any(greaterThanEqual(p,vec2(1))))return vec4(0);
 return texture(source,clamp(p,halfPixel,vec2(1)-halfPixel)*maxUV);
}
vec4 over(vec4 front,vec4 back){return front+back*(1.-front.a);}
void main(){
 vec4 original=sampleAt(uv);
 if(enabled==0||pairs<=0.||spacing<=0.){outColor=original;return;}
 vec4 behind=vec4(0);
 for(int k=5;k>=1;--k){
  float a=clamp(pairs-float(k-1),0.,1.)*opacity;
  if(a<=0.)continue;
  behind=over(sampleAt(uv+vec2(float(k)*spacing,0))*a,behind);
  behind=over(sampleAt(uv-vec2(float(k)*spacing,0))*a,behind);
 }
 outColor=over(original,behind); // Original is always in front, with premultiplied alpha.
}
)";
static GLuint compile(GLenum type,const char* code){auto s=glCreateShader(type);glShaderSource(s,1,&code,nullptr);glCompileShader(s);GLint ok;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){glDeleteShader(s);return 0;}return s;}
class PersonCopies:public CFFGLPlugin{
public:
 PersonCopies():CFFGLPlugin(false){SetMinInputs(1);SetMaxInputs(1);SetParamInfo(0,"Copies",FF_TYPE_STANDARD,0.f);SetParamInfo(1,"Spacing",FF_TYPE_STANDARD,.12f);SetParamInfo(2,"Copy Opacity",FF_TYPE_STANDARD,1.f);SetParamInfo(3,"Enabled",FF_TYPE_BOOLEAN,true);}
 FFResult SetFloatParameter(unsigned i,float v)override{if(i>3||!std::isfinite(v))return FF_FAIL;values[i]=std::clamp(v,0.f,1.f);return FF_SUCCESS;}
 float GetFloatParameter(unsigned i)override{return i<4?values[i].load():0.f;}
 char* GetParameterDisplay(unsigned i)override{
  if(i>3)return nullptr;
  if(i==0)std::snprintf(display,sizeof(display),"%.1f copies",values[0].load()*10);
  else if(i==3)std::snprintf(display,sizeof(display),"%s",values[3]>=.5f?"On":"Off");
  else std::snprintf(display,sizeof(display),"%.1f %%",values[i].load()*100);
  return display;
 }
 FFResult InitGL(const FFGLViewportStruct* vp)override{
  if(!vp)return FF_FAIL;GLState restore;auto v=compile(GL_VERTEX_SHADER,vs),f=compile(GL_FRAGMENT_SHADER,fs);
  if(!v||!f){if(v)glDeleteShader(v);if(f)glDeleteShader(f);return FF_FAIL;}
  program=glCreateProgram();glAttachShader(program,v);glAttachShader(program,f);glLinkProgram(program);glDeleteShader(v);glDeleteShader(f);GLint ok;glGetProgramiv(program,GL_LINK_STATUS,&ok);if(!ok)return FF_FAIL;
  glGenVertexArrays(1,&vao);
  const char* names[]={"source","maxUV","halfPixel","pairs","spacing","opacity","enabled"};for(int i=0;i<7;i++)uniforms[i]=glGetUniformLocation(program,names[i]);
  return CFFGLPlugin::InitGL(vp);
 }
 FFResult DeInitGL()override{if(program)glDeleteProgram(program);if(vao)glDeleteVertexArrays(1,&vao);program=vao=0;return FF_SUCCESS;}
 FFResult ProcessOpenGL(ProcessOpenGLStruct* p)override{
  if(!p||p->numInputTextures<1||!p->inputTextures||!p->inputTextures[0])return FF_FAIL;auto t=*p->inputTextures[0];if(!t.Handle||!t.Width||!t.Height||t.Width>t.HardwareWidth||t.Height>t.HardwareHeight)return FF_FAIL;
  GLState restore;auto v=currentViewport;glBindFramebuffer(GL_DRAW_FRAMEBUFFER,p->HostFBO);glViewport(v.x,v.y,v.width,v.height);glUseProgram(program);glBindVertexArray(vao);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,t.Handle);
  glUniform1i(uniforms[0],0);glUniform2f(uniforms[1],float(t.Width)/t.HardwareWidth,float(t.Height)/t.HardwareHeight);glUniform2f(uniforms[2],.5f/t.Width,.5f/t.Height);
  glUniform1f(uniforms[3],values[0]*5);glUniform1f(uniforms[4],values[1]);glUniform1f(uniforms[5],values[2]);glUniform1i(uniforms[6],values[3]>=.5f);glDrawArrays(GL_TRIANGLES,0,3);return FF_SUCCESS;
 }
private:
 std::atomic<float> values[4]{{0.f},{.12f},{1.f},{1.f}};GLuint program=0,vao=0;GLint uniforms[7]{};char display[32]{};
};
static CFFGLPluginInfo info(PluginFactory<PersonCopies>,"DBCP","PersonCopies",2,2,1,0,FF_EFFECT,"Symmetric live alpha copies behind the original.","Diego Bobis - MIT. Place after person matting.");
