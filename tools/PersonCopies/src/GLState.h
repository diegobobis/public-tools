#pragma once
#include "ffgl/FFGL.h"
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
