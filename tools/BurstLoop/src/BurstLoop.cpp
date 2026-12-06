// Copyright (c) 2026 Diego Bobis. MIT License; see LICENSE.
#include "ffgl/FFGLPluginSDK.h"
#include "ffgl/FFGLLog.h"
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdint>

namespace {
constexpr int MaxFrames = 30;
// Restore every GL binding/enable changed by this plugin, including separate FBOs.
struct GLState {
    GLint read, draw, texture, unpack;
    GLboolean scissor, srgb;
    GLState() {
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read);
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpack);
        scissor = glIsEnabled(GL_SCISSOR_TEST);
        srgb = glIsEnabled(GL_FRAMEBUFFER_SRGB);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_FRAMEBUFFER_SRGB);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    }
    ~GLState() {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, read);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, draw);
        glBindTexture(GL_TEXTURE_2D, texture);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, unpack);
        if (scissor) glEnable(GL_SCISSOR_TEST);
        if (srgb) glEnable(GL_FRAMEBUFFER_SRGB);
    }
};
}

class BurstLoop : public CFFGLPlugin {
public:
    BurstLoop() : CFFGLPlugin(true) {
        SetMinInputs(1); SetMaxInputs(1);
        SetParamInfo(0, "Trigger/Hold", FF_TYPE_BOOLEAN, false);
        SetOptionParamInfo(1, "Loop Length", MaxFrames, 3.0f);
        for (int n=1; n<=MaxFrames; ++n) {
            char label[16]; std::snprintf(label, sizeof(label), "%d frames", n);
            SetParamElementInfo(1, n-1, label, float(n));
        }
    }
    FFResult SetFloatParameter(unsigned int index, float value) override {
        if (!std::isfinite(value)) return FF_FAIL;
        if (index==0) {
            // One atomic word stores the gate and an edge generation. A release/repress
            // between renders still retriggers, even if no live frame was rendered.
            auto old=gate.load();
            const bool on=value>=0.5f;
            for (;;) {
                if (bool(old & 1u)==on) break;
                auto next=((old & ~uint64_t(1))+2u) | uint64_t(on);
                if (gate.compare_exchange_weak(old,next)) break;
            }
            return FF_SUCCESS;
        }
        if (index==1) { length.store(int(std::lround(std::fmax(1.0f,std::fmin(30.0f,value))))); return FF_SUCCESS; }
        return FF_FAIL;
    }
    float GetFloatParameter(unsigned int index) override {
        if (index==0) return (gate.load() & 1u) ? 1.0f : 0.0f;
        if (index==1) return float(length.load());
        return 0.0f;
    }
    char* GetParameterDisplay(unsigned int index) override {
        if (index==0) return const_cast<char*>((gate.load() & 1u) ? "Hold" : "Live");
        if (index==1) { std::snprintf(display,sizeof(display),"%d frames",length.load()); return display; }
        return nullptr;
    }
    FFResult InitGL(const FFGLViewportStruct* vp) override {
        if (!vp) return FF_FAIL;
        glGenFramebuffers(1,&sourceFBO); glGenFramebuffers(1,&bufferFBO);
        return sourceFBO && bufferFBO ? CFFGLPlugin::InitGL(vp) : FF_FAIL;
    }
    FFResult DeInitGL() override {
        clearTextures();
        if (sourceFBO) glDeleteFramebuffers(1,&sourceFBO);
        if (bufferFBO) glDeleteFramebuffers(1,&bufferFBO);
        sourceFBO=bufferFBO=0; captured=play=0; seen=0;
        return FF_SUCCESS;
    }
    unsigned int Disconnect() override { captured=play=0; seen=0; return FF_SUCCESS; }
    FFResult ProcessOpenGL(ProcessOpenGLStruct* p) override {
        if (!p || p->numInputTextures<1 || !p->inputTextures || !p->inputTextures[0]) return FF_FAIL;
        const auto& in=*p->inputTextures[0];
        if (!in.Handle || !in.Width || !in.Height || in.Width>in.HardwareWidth || in.Height>in.HardwareHeight) return FF_FAIL;
        GLState saved;
        glBindFramebuffer(GL_READ_FRAMEBUFFER,sourceFBO);
        glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,in.Handle,0);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        if (glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) return FF_FAIL;
        const auto now=gate.load();
        const bool hold=now & 1u;
        // Resolution changes invalidate the old burst; a held gate captures a new burst.
        const bool resized=width!=in.Width || height!=in.Height;
        if (resized) { clearTextures(); width=in.Width; height=in.Height; }
        if (now!=seen || resized) {
            captured=play=0; failed=false; burstLength=length.load(); seen=now;
        }
        if (!hold) { captured=play=0; failed=false; }
        if (hold && !failed && captured<burstLength) {
            if (!allocate(burstLength)) {
                failed=true;
                FFGLLog::LogToHost("BurstLoop: buffer allocation failed or exceeded 512 MiB; using live until next trigger.");
            } else {
                glBindFramebuffer(GL_DRAW_FRAMEBUFFER,bufferFBO);
                glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,frames[captured],0);
                glDrawBuffer(GL_COLOR_ATTACHMENT0);
                glBlitFramebuffer(0,0,width,height,0,0,width,height,GL_COLOR_BUFFER_BIT,GL_NEAREST);
                ++captured;
                // Show incoming frames during acquisition. Next call loops from frame 0.
                return output(sourceFBO,p->HostFBO);
            }
        }
        if (hold && !failed && captured==burstLength) {
            glBindFramebuffer(GL_READ_FRAMEBUFFER,bufferFBO);
            glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,frames[play],0);
            glReadBuffer(GL_COLOR_ATTACHMENT0);
            play=(play+1)%burstLength;
            return output(bufferFBO,p->HostFBO);
        }
        return output(sourceFBO,p->HostFBO);
    }
private:
    FFResult output(GLuint source, GLuint destination) {
        glBindFramebuffer(GL_READ_FRAMEBUFFER,source);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,destination);
        const auto& v=currentViewport;
        glBlitFramebuffer(0,0,width,height,v.x,v.y,v.x+v.width,v.y+v.height,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        return FF_SUCCESS;
    }
    bool allocate(int count) {
        if (allocated>=count) return true;
        if (uint64_t(width)*height*4*count > 512ull*1024*1024) return false;
        GLint maxSize=0; glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxSize);
        if (width>unsigned(maxSize) || height>unsigned(maxSize)) return false;
        for (int i=allocated; i<count; ++i) {
            glGenTextures(1,&frames[i]);
            glBindTexture(GL_TEXTURE_2D,frames[i]);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER,bufferFBO);
            glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,frames[i],0);
            if (glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) { clearTextures(); return false; }
        }
        allocated=count; return true;
    }
    void clearTextures() {
        glDeleteTextures(MaxFrames,frames.data()); frames.fill(0); allocated=0;
    }
    std::atomic<uint64_t> gate{0};
    std::atomic<int> length{3};
    uint64_t seen=0;
    GLuint sourceFBO=0, bufferFBO=0;
    std::array<GLuint,MaxFrames> frames{};
    unsigned width=0,height=0;
    int allocated=0,burstLength=3,captured=0,play=0;
    bool failed=false;
    char display[32]{};
};
static CFFGLPluginInfo info(PluginFactory<BurstLoop>,"DB3F","BurstLoop",2,2,1,0,FF_EFFECT,
    "Capture N incoming frames on Hold, loop until released.","BurstLoop 1.0.0 - MIT License");
