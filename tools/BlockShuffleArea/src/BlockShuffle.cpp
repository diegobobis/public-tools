// Copyright (c) 2026 Diego Bobis. MIT License.
#include "ffgl/FFGLPluginSDK.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <numeric>
#include <random>
#include <chrono>

struct State {
    GLint read,draw; GLboolean scissor,srgb;
    State(){glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);scissor=glIsEnabled(GL_SCISSOR_TEST);srgb=glIsEnabled(GL_FRAMEBUFFER_SRGB);glDisable(GL_SCISSOR_TEST);glDisable(GL_FRAMEBUFFER_SRGB);}
    ~State(){glBindFramebuffer(GL_READ_FRAMEBUFFER,read);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);if(scissor)glEnable(GL_SCISSOR_TEST);if(srgb)glEnable(GL_FRAMEBUFFER_SRGB);}
};
class BlockShuffle:public CFFGLPlugin {
public:
    BlockShuffle():CFFGLPlugin(false),random(0xDBB51u ^ sequence.fetch_add(7919u)){
        SetMinInputs(1);SetMaxInputs(1);
        SetParamInfo(0,"Trigger/Hold",FF_TYPE_BOOLEAN,false);
        options(1,"Columns",2,8,3,false);options(2,"Rows",1,8,2,false);
        SetOptionParamInfo(3,"Change Seconds",34,30.f);
        for(int n=1;n<=30;++n){char label[24];std::snprintf(label,sizeof(label),"%d s",n);SetParamElementInfo(3,n-1,label,float(n));}
        SetParamElementInfo(3,30,"60 s",60.f);
        SetParamElementInfo(3,31,"120 s",120.f);
        SetParamElementInfo(3,32,"300 s",300.f);
        SetParamElementInfo(3,33,"Quietos / Still",0.f);
        SetParamInfo(4,"Area Left",FF_TYPE_STANDARD,0.0f);
        SetParamInfo(5,"Area Top",FF_TYPE_STANDARD,0.0f);
        SetParamInfo(6,"Area Width",FF_TYPE_STANDARD,0.54f);
        SetParamInfo(7,"Area Height",FF_TYPE_STANDARD,1.0f);
    }
    FFResult SetFloatParameter(unsigned i,float v)override{
        if(!std::isfinite(v))return FF_FAIL;
        if(i==0){auto old=gate.load();bool on=v>=0.5f;for(;;){if(bool(old&1)==on)break;auto next=((old&~uint64_t(1))+2)|uint64_t(on);if(gate.compare_exchange_weak(old,next))break;}return FF_SUCCESS;}
        if(i==1){columns.store(clamp(v,2,8));return FF_SUCCESS;}
        if(i==2){rows.store(clamp(v,1,8));return FF_SUCCESS;}
        if(i==3){interval.store(clamp(v,0,300));return FF_SUCCESS;}
        if(i>=4&&i<=7){area[i-4].store(std::max(0.f,std::min(1.f,v)));return FF_SUCCESS;}
        return FF_FAIL;
    }
    float GetFloatParameter(unsigned i)override{
        if(i==0)return float(gate.load()&1);if(i==1)return columns.load();if(i==2)return rows.load();if(i==3)return interval.load();if(i>=4&&i<=7)return area[i-4].load();return 0.f;
    }
    char* GetParameterDisplay(unsigned i)override{
        if(i>=4&&i<=7){std::snprintf(display,sizeof(display),"%.1f %%",GetFloatParameter(i)*100);return display;}
        return CFFGLPlugin::GetParameterDisplay(i);
    }
    FFResult SetTime(double t)override {if(!std::isfinite(t))return FF_FAIL;clockTime.store(t);return FF_SUCCESS;}
    FFResult InitGL(const FFGLViewportStruct* v)override{if(!v)return FF_FAIL;glGenFramebuffers(1,&source);return source?CFFGLPlugin::InitGL(v):FF_FAIL;}
    FFResult DeInitGL()override{glDeleteFramebuffers(1,&source);source=0;return FF_SUCCESS;}
    unsigned Disconnect()override{seen=~uint64_t(0);return FF_SUCCESS;}
    FFResult ProcessOpenGL(ProcessOpenGLStruct* p)override{
        if(!p||p->numInputTextures<1||!p->inputTextures||!p->inputTextures[0])return FF_FAIL;
        auto t=*p->inputTextures[0];if(!t.Handle||!t.Width||!t.Height||t.Width>t.HardwareWidth||t.Height>t.HardwareHeight)return FF_FAIL;
        State restore;
        glBindFramebuffer(GL_READ_FRAMEBUFFER,source);glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t.Handle,0);glReadBuffer(GL_COLOR_ATTACHMENT0);
        if(glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)return FF_FAIL;
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,p->HostFBO);auto v=currentViewport;auto g=gate.load();
        // Preserve the whole composition first, including alpha and other panels.
        glBlitFramebuffer(0,0,t.Width,t.Height,v.x,v.y,v.x+v.width,v.y+v.height,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        if(!(g&1)){seen=g;return FF_SUCCESS;}
        float left=area[0].load(),top=area[1].load();
        float right=std::min(1.f,left+area[2].load()),bottom=std::min(1.f,top+area[3].load());
        // UI coordinates are top-left; the plugin uses bottom-left FFGL textures.
        Rect src{int(std::lround(left*t.Width)),int(std::lround((1-bottom)*t.Height)),int(std::lround(right*t.Width)),int(std::lround((1-top)*t.Height))};
        Rect dst{int(v.x+std::lround(left*v.width)),int(v.y+std::lround((1-bottom)*v.height)),int(v.x+std::lround(right*v.width)),int(v.y+std::lround((1-top)*v.height))};
        int nx=std::min({columns.load(),src.x1-src.x0,dst.x1-dst.x0});
        int ny=std::min({rows.load(),src.y1-src.y0,dst.y1-dst.y0});
        if(nx<1||ny<1){seen=~uint64_t(0);return FF_SUCCESS;}
        std::array<int,12> settings{nx,ny,0,src.x0,src.y0,src.x1,src.y1,dst.x0,dst.y0,dst.x1,dst.y1,int(t.Width)};
        double now=clockTime.load();
        if(!std::isfinite(now))now=std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        bool reset=g!=seen||settings!=active;
        if(reset){std::iota(mapping.begin(),mapping.end(),0);seen=g;active=settings;last=now;previousA=previousB=-1;lastInterval=interval.load();swapPair(nx,ny);}
        else if(interval.load()!=lastInterval){
            // Changing speed, especially selecting Still, keeps the current layout.
            lastInterval=interval.load();last=now;
        }
        else if(interval.load()>0 && (now<last||now-last>=interval.load())){
            // Do not execute a burst of swaps after a pause or backwards time jump.
            if(now>=last)swapPair(nx,ny);last=now;
        }
        for(int d=0;d<nx*ny;++d){
            int s=mapping[d],sx=s%nx,sy=s/nx,dx=d%nx,dy=d/nx;
            glBlitFramebuffer(src.x0+(src.x1-src.x0)*sx/nx,src.y0+(src.y1-src.y0)*sy/ny,
                src.x0+(src.x1-src.x0)*(sx+1)/nx,src.y0+(src.y1-src.y0)*(sy+1)/ny,
                dst.x0+(dst.x1-dst.x0)*dx/nx,dst.y0+(dst.y1-dst.y0)*dy/ny,
                dst.x0+(dst.x1-dst.x0)*(dx+1)/nx,dst.y0+(dst.y1-dst.y0)*(dy+1)/ny,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        }
        return FF_SUCCESS;
    }
private:
    struct Rect{int x0,y0,x1,y1;};
    void swapPair(int nx,int ny){
        // Swap only two neighbours; keep the rest of the arrangement untouched.
        std::array<std::pair<int,int>,112> pairs{};int count=0;
        for(int y=0;y<ny;++y)for(int x=0;x<nx;++x){int a=y*nx+x;
            if(x+1<nx&&!(a==previousA&&a+1==previousB))pairs[count++]={a,a+1};
            if(y+1<ny&&!(a==previousA&&a+nx==previousB))pairs[count++]={a,a+nx};
        }
        if(!count){if(nx*ny==2)std::swap(mapping[0],mapping[1]);return;}
        auto pair=pairs[std::uniform_int_distribution<int>(0,count-1)(random)];
        std::swap(mapping[pair.first],mapping[pair.second]);previousA=pair.first;previousB=pair.second;
    }
    static int clamp(float v,int lo,int hi){return int(std::lround(std::max(float(lo),std::min(float(hi),v))));}
    void options(unsigned i,const char* name,int lo,int hi,int def,bool square){SetOptionParamInfo(i,name,hi-lo+1,float(def));for(int n=lo;n<=hi;++n){char label[24];if(square)std::snprintf(label,sizeof(label),"%d x %d",n,n);else std::snprintf(label,sizeof(label),"%d",n);SetParamElementInfo(i,n-lo,label,float(n));}}
    static std::atomic<unsigned>sequence;
    std::mt19937 random;std::array<int,64>mapping{},order{};
    std::atomic<uint64_t>gate{0};uint64_t seen=~uint64_t(0);
    std::atomic<int>columns{3},rows{2},interval{30};
    std::array<std::atomic<float>,4>area{{0.f,0.f,0.54f,1.f}};
    std::atomic<double>clockTime{NAN};std::array<int,12>active{};double last=0;
    int previousA=-1,previousB=-1,lastInterval=30;char display[32]{};GLuint source=0;

};
std::atomic<unsigned> BlockShuffle::sequence{1};
static CFFGLPluginInfo info(PluginFactory<BlockShuffle>,"DBSA","BlockShuffleArea",2,2,2,1,FF_EFFECT,
    "Slow pair swaps restricted to an adjustable camera area.","Diego Bobis - MIT License");
