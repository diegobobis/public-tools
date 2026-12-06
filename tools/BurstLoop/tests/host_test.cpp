// Integration test: load the shipped bundle via its real FFGL ABI in a CGL context.
#include "ffgl/FFGL.h"
#include <OpenGL/OpenGL.h>
#include <dlfcn.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <cmath>
#include <cstring>

static void check(bool ok,const char* message) { if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);} }
static FFMixed ptr(void* p){ FFMixed v{};v.PointerValue=p;return v; }
static FFMixed integer(unsigned n){ FFMixed v{};v.UIntValue=n;return v; }
int main(int argc,char** argv) {
    check(argc==2,"bundle executable path required");
    CGLPixelFormatAttribute attrs[]={kCGLPFAAllowOfflineRenderers,kCGLPFAOpenGLProfile,(CGLPixelFormatAttribute)kCGLOGLPVersion_3_2_Core,(CGLPixelFormatAttribute)0};
    CGLPixelFormatObj fmt=nullptr; GLint n=0; CGLContextObj ctx=nullptr;
    check(CGLChoosePixelFormat(attrs,&fmt,&n)==kCGLNoError && fmt,"CGL pixel format");
    check(CGLCreateContext(fmt,nullptr,&ctx)==kCGLNoError,"CGL context");
    CGLDestroyPixelFormat(fmt); CGLSetCurrentContext(ctx);
    std::printf("Renderer: %s\n",glGetString(GL_RENDERER));
    void* library=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
    if(!library) std::fprintf(stderr,"%s\n",dlerror());
    check(library,"dlopen binary");
    auto mainFn=reinterpret_cast<FF_Main_FuncPtr>(dlsym(library,"plugMain"));
    check(mainFn,"plugMain exported");
    check(mainFn(FF_INITIALISE_V2,{},nullptr).UIntValue==FF_SUCCESS,"initialise");
    check(mainFn(FF_GET_NUM_PARAMETERS,{},nullptr).UIntValue==2,"parameter count");
    auto def=mainFn(FF_GET_PARAMETER_DEFAULT,integer(1),nullptr);
    float defaultLength; std::memcpy(&defaultLength,&def.UIntValue,4);
    check(defaultLength==3.0f,"default length 3");
    FFGLViewportStruct viewport{1,1,4,3};
    auto instance=mainFn(FF_INSTANTIATE_GL,ptr(&viewport),nullptr).PointerValue;
    check(instance && instance!=reinterpret_cast<void*>(FF_FAIL),"instantiate");
    auto set=[&](unsigned index,float value){ SetParameterStruct p{}; p.ParameterNumber=index;std::memcpy(&p.NewParameterValue.UIntValue,&value,4);check(mainFn(FF_SET_PARAMETER,ptr(&p),instance).UIntValue==FF_SUCCESS,"set parameter");};
    GLuint input,output,fbo,readFBO,pbo;
    glGenTextures(1,&input);glBindTexture(GL_TEXTURE_2D,input);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,8,8,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glGenTextures(1,&output);glBindTexture(GL_TEXTURE_2D,output);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,8,8,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,output,0);
    glGenFramebuffers(1,&readFBO);glBindFramebuffer(GL_READ_FRAMEBUFFER,readFBO);
    glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,output,0);
    glGenBuffers(1,&pbo);
    FFGLTextureStruct texture{4,3,8,8,input}; auto texturePtr=&texture;
    ProcessOpenGLStruct process{1,&texturePtr,fbo};
    int calls=0;
    auto render=[&](int incoming,int expected){
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glBindTexture(GL_TEXTURE_2D,input);
        std::vector<unsigned char> pixels(8*8*4,0);
        for(unsigned y=0;y<texture.Height;++y)for(unsigned x=0;x<texture.Width;++x){auto i=(y*8+x)*4;pixels[i]=incoming;pixels[i+1]=x*13;pixels[i+2]=y*17;pixels[i+3]=200;}
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,8,8,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);glBindFramebuffer(GL_READ_FRAMEBUFFER,readFBO);
        glDisable(GL_SCISSOR_TEST);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_SCISSOR_TEST);glScissor(0,0,1,1);glEnable(GL_FRAMEBUFFER_SRGB);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER,pbo);
        check(glGetError()==GL_NO_ERROR,"test setup GL error");
        check(mainFn(FF_PROCESS_OPENGL,ptr(&process),instance).UIntValue==FF_SUCCESS,"render success");
        check(glGetError()==GL_NO_ERROR,"plugin GL error");
        GLint v;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&v);check(v==int(readFBO),"read FBO restored");
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&v);check(v==int(fbo),"draw FBO restored");
        glGetIntegerv(GL_TEXTURE_BINDING_2D,&v);check(v==int(input),"texture restored");
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&v);check(v==int(pbo),"PBO restored");
        check(glIsEnabled(GL_SCISSOR_TEST)&&glIsEnabled(GL_FRAMEBUFFER_SRGB),"enable state restored");
        std::vector<unsigned char> result(8*8*4);glReadPixels(0,0,8,8,GL_RGBA,GL_UNSIGNED_BYTE,result.data());
        for(int y=0;y<8;++y)for(int x=0;x<8;++x){auto i=(y*8+x)*4;
            bool inside=x>=1&&x<5&&y>=1&&y<4;
            check(result[i]==(inside?expected:0),"frame sequence / viewport boundary");
            if(inside && texture.Width==4 && texture.Height==3){check(result[i+1]==(x-1)*13 && result[i+2]==(y-1)*17,"orientation / padding crop");check(result[i+3]==200,"alpha preserved");}
        }
        ++calls;
    };
    render(10,10);set(0,1);
    render(20,20);render(21,21);render(22,22);
    for(int i=0;i<12;++i)render(30+i,20+i%3);
    set(0,0);render(50,50);
    set(1,1);set(0,1);render(60,60);render(61,60);set(0,0);render(62,62);
    set(1,3);set(0,1);render(70,70);set(0,0);render(71,71); // release mid acquisition
    set(0,1);render(80,80);render(81,81);render(82,82);
    set(1,5);render(83,80);render(84,81); // length change deferred to next trigger
    set(0,0);set(0,1); // edges between renders
    for(int i=0;i<5;++i)render(90+i,90+i);
    for(int i=0;i<10;++i)render(100+i,90+i%5);
    texture.Width=2;texture.Height=2;
    for(int i=0;i<5;++i)render(120+i,120+i);
    render(130,120);set(0,0);render(131,131);
    texture.Width=4;texture.Height=3;
    set(1,30);set(0,1);
    for(int i=0;i<30;++i)render(140+i,140+i);
    for(int i=0;i<60;++i)render(180,140+i%30);
    set(0,0);render(199,199);
    check(mainFn(FF_DEINSTANTIATE_GL,{},instance).UIntValue==FF_SUCCESS,"deinstantiate");
    check(mainFn(FF_DEINITIALISE,{},nullptr).UIntValue==FF_SUCCESS,"deinitialise");
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glDeleteBuffers(1,&pbo);
    glDeleteTextures(1,&input);glDeleteTextures(1,&output);glDeleteFramebuffers(1,&fbo);glDeleteFramebuffers(1,&readFBO);
    dlclose(library); CGLSetCurrentContext(nullptr); CGLDestroyContext(ctx);
    std::printf("PASS: %d OpenGL frames; FFGL loading, defaults, 1/3/5/30-frame loops, release, retrigger, resize, alpha, crop, viewport and GL state.\n",calls);
}
