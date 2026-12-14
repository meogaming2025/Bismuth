#include <Geode/Geode.hpp>
#include <algorithm>
#include <cstring>
#include <set>
#include <unordered_map>
#include <vector>
#include "Geode/cocos/CCDirector.h"
#include "common.hpp"
#include "profiler.hpp"
#include "HotKey.hpp"
#include "utils/GPUTimer.hpp"
#include "renderer/Renderer.hpp"
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <Geode/modify/CCDisplayLinkDirector.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/CCSprite.hpp>

using namespace geode::prelude;

bool takeSnapshotNextFrame = false;
bool isTakingSnapshot = false;
bool profiler::isTakingGPUTime = false;
static std::unordered_map<void*, i64> timeSpentInFunction;
static i64 lastFunctionTime;
static std::vector<void*> functionCallStack;
static std::set<GPUTimer*> gpuTimers;

namespace {
#if defined(GEODE_IS_ANDROID)
    #ifndef GL_TIME_ELAPSED_EXT
    #define GL_TIME_ELAPSED_EXT 0x88BF
    #endif
    #ifndef GL_QUERY_RESULT_EXT
    #define GL_QUERY_RESULT_EXT 0x8866
    #endif

    using PFNGLBEGINQUERYEXTPROC = void (GL_APIENTRY*)(GLenum target, GLuint id);
    using PFNGLENDQUERYEXTPROC = void (GL_APIENTRY*)(GLenum target);
    using PFNGLGETQUERYOBJECTI64VEXTPROC = void (GL_APIENTRY*)(GLuint id, GLenum pname, GLint64* params);

    bool gQueryChecked = false;
    bool gQuerySupported = false;
    PFNGLBEGINQUERYEXTPROC gBeginQuery = nullptr;
    PFNGLENDQUERYEXTPROC gEndQuery = nullptr;
    PFNGLGETQUERYOBJECTI64VEXTPROC gGetQueryObjecti64v = nullptr;

    void ensureQueryFuncs() {
        if (gQueryChecked) return;
        gQueryChecked = true;
        const char* exts = reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
        if (exts && std::strstr(exts, "GL_EXT_disjoint_timer_query")) {
            gBeginQuery = reinterpret_cast<PFNGLBEGINQUERYEXTPROC>(eglGetProcAddress("glBeginQueryEXT"));
            gEndQuery = reinterpret_cast<PFNGLENDQUERYEXTPROC>(eglGetProcAddress("glEndQueryEXT"));
            gGetQueryObjecti64v = reinterpret_cast<PFNGLGETQUERYOBJECTI64VEXTPROC>(eglGetProcAddress("glGetQueryObjecti64vEXT"));
            gQuerySupported = (gBeginQuery && gEndQuery && gGetQueryObjecti64v);
        }
    }

    inline void beginGpuQuery(GLuint id) {
        ensureQueryFuncs();
        if (gQuerySupported) gBeginQuery(GL_TIME_ELAPSED_EXT, id);
    }

    inline void endGpuQuery(i64* outTime) {
        if (gQuerySupported) {
            gEndQuery(GL_TIME_ELAPSED_EXT);
            GLint64 val = 0;
            gGetQueryObjecti64v(50, GL_QUERY_RESULT_EXT, &val);
            if (outTime) *outTime = static_cast<i64>(val);
        } else if (outTime) {
            *outTime = 0;
        }
    }
#else
    inline void beginGpuQuery(GLuint id) {
        glBeginQuery(GL_TIME_ELAPSED, id);
    }

    inline void endGpuQuery(i64* outTime) {
        glEndQuery(GL_TIME_ELAPSED);
        if (outTime) {
            GLint64 val = 0;
            glGetQueryObjecti64v(50, GL_QUERY_RESULT, &val);
            *outTime = static_cast<i64>(val);
        }
    }
#endif
}

DECLARE_HOTKEY(KEY_P, { takeSnapshotNextFrame = true; });

class $modify(MyCCDisplayLinkDirector, cocos2d::CCDisplayLinkDirector) {
    void mainLoop() {
        u64 processTime = 0;
        if (takeSnapshotNextFrame) {
            isTakingSnapshot = true;
            profiler::isTakingGPUTime = false;
            takeSnapshotNextFrame = false;
            timeSpentInFunction.clear();
            if (!profiler::isTakingGPUTime) beginGpuQuery(50);
            processTime = getTime();
        }
        CCDisplayLinkDirector::mainLoop();
        if (isTakingSnapshot) {
            isTakingSnapshot = false;
            processTime = getTime() - processTime;
            i64 gpuTime = 0;
            if (!profiler::isTakingGPUTime) {
                endGpuQuery(&gpuTime);
            }
            profiler::isTakingGPUTime = false;
            std::vector<std::pair<void*, i64>> functionsTime;
            for (auto pair : timeSpentInFunction) functionsTime.push_back(pair);
            std::sort(
                functionsTime.begin(), functionsTime.end(),
                [&](const std::pair<void*, i64>& a, const std::pair<void*, i64>& b) {
                    return a.second < b.second;
                }
            );
            i32 functionSumTime = 0;
            for (auto [name, time] : functionsTime) {
                log::info("- {} : {}ms", (const char*)name, (double)time / 1000000.0);
                functionSumTime += time;
            }
            log::info("Functions time sum: {}ms", (double)functionSumTime / 1000000.0);
            log::info("CPU time: {}ms", (double)processTime / 1000000.0);
            log::info("Total GPU time: {}ms", (double)gpuTime / 1000000.0);
            for (auto timer : gpuTimers) {
                log::info("{}: {}ms", timer->getName(), (double)timer->getTime() / 1000000.0);
            }
        }
    }
};

static void addToFunctionTime(void* name, u64 time) {
    if (timeSpentInFunction.find(name) == timeSpentInFunction.end()) timeSpentInFunction[name] = time;
    else timeSpentInFunction[name] += time;
}

namespace profiler {
    void functionPush(const char* name) {
        auto time = getTime();
        if (!isTakingSnapshot) return;
        if (!functionCallStack.empty()) addToFunctionTime(functionCallStack.back(), time - lastFunctionTime);
        functionCallStack.push_back((void*)name);
        lastFunctionTime = getTime();
    }

    void functionPop() {
        auto time = getTime();
        if (!isTakingSnapshot) return;
        if (!functionCallStack.empty()) addToFunctionTime(functionCallStack.back(), time - lastFunctionTime);
        functionCallStack.pop_back();
        lastFunctionTime = getTime();
    }

    void addTimer(GPUTimer* timer) {
        gpuTimers.insert(timer);
    }

    void removeTimer(GPUTimer* timer) {
        gpuTimers.erase(timer);
    }
}

#include <Geode/modify/CCSprite.hpp>
#include <Geode/modify/CCNodeRGBA.hpp>
#include <Geode/modify/CCDisplayLinkDirector.hpp>
_PROFILER_HOOK_VOID(cocos2d::CCDisplayLinkDirector, mainLoop);
#include <Geode/modify/CCDirector.hpp>
_PROFILER_HOOK_VOID(cocos2d::CCDirector, drawScene);
#include <Geode/modify/CCScheduler.hpp>
_PROFILER_HOOK_VOID(cocos2d::CCScheduler, update, float);
#include <Geode/modify/CCScene.hpp>
_PROFILER_HOOK_VOID(cocos2d::CCScene, visit);
#include <Geode/modify/CCEGLView.hpp>
_PROFILER_HOOK_VOID(cocos2d::CCEGLView, swapBuffers);
#include <Geode/modify/PlayLayer.hpp>
_PROFILER_HOOK_VOID(PlayLayer, updateVisibility, float);
#include <Geode/modify/CCNode.hpp>
#include <Geode/modify/GJEffectManager.hpp>
_PROFILER_HOOK_VOID(GJEffectManager, prepareMoveActions, float, bool);
#include <Geode/modify/GJBaseGameLayer.hpp>
_PROFILER_HOOK_VOID(GJBaseGameLayer, update, float);
_PROFILER_HOOK_VOID(GJBaseGameLayer, preUpdateVisibility, float);
_PROFILER_HOOK_VOID(GJBaseGameLayer, visit);
_PROFILER_HOOK_VOID(GJBaseGameLayer, processDynamicObjectActions, int, float);
_PROFILER_HOOK_VOID(GJBaseGameLayer, processTransformActions, bool);
_PROFILER_HOOK_VOID(GJBaseGameLayer, processRotationActions);
_PROFILER_HOOK_VOID(GJBaseGameLayer, processMoveActions);
_PROFILER_HOOK_VOID(GJBaseGameLayer, processPlayerFollowActions, float);
_PROFILER_HOOK_VOID(GJBaseGameLayer, processAdvancedFollowActions, float);
_PROFILER_HOOK_VOID(GJBaseGameLayer, processFollowActions);
_PROFILER_HOOK_VOID(GJBaseGameLayer, processMoveActionsStep, float, bool);
