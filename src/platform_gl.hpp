#pragma once

#include <cstddef>
#include <cstdint>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include <GL/gl.h>

    using PlatformLibHandle = HMODULE;
    using PlatformGLContext = HGLRC;
    using PlatformGLDisplay = HDC;
#else
    #include <dlfcn.h>
    #include <EGL/egl.h>
    #include <GLES3/gl31.h>
    #include <GLES2/gl2ext.h>

    using PlatformLibHandle = void*;
    using PlatformGLContext = EGLContext;
    using PlatformGLDisplay = EGLDisplay;

    #ifndef GL_READ_ONLY
        #define GL_READ_ONLY GL_MAP_READ_BIT
    #endif
    #ifndef GL_WRITE_ONLY
        #define GL_WRITE_ONLY GL_MAP_WRITE_BIT
    #endif
    #ifndef GL_READ_WRITE
        #define GL_READ_WRITE (GL_MAP_READ_BIT | GL_MAP_WRITE_BIT)
    #endif

    // Extension GL_EXT_disjoint_timer_query cho OpenGL ES
    #ifndef GL_TIME_ELAPSED_EXT
        #define GL_TIME_ELAPSED_EXT 0x88BF
    #endif
    #ifndef GL_QUERY_RESULT_EXT
        #define GL_QUERY_RESULT_EXT 0x8866
    #endif
    #ifndef GL_QUERY_RESULT_AVAILABLE_EXT
        #define GL_QUERY_RESULT_AVAILABLE_EXT 0x8867
    #endif

    using PFNGLGENQUERIESEXTPROC_LOCAL = void (*)(GLsizei n, GLuint* ids);
    using PFNGLDELETEQUERIESEXTPROC_LOCAL = void (*)(GLsizei n, const GLuint* ids);
    using PFNGLBEGINQUERYEXTPROC_LOCAL = void (*)(GLenum target, GLuint id);
    using PFNGLENDQUERYEXTPROC_LOCAL = void (*)(GLenum target);
    using PFNGLGETQUERYOBJECTUI64VEXTPROC_LOCAL = void (*)(GLuint id, GLenum pname, GLuint64* params);
    using PFNGLGETQUERYOBJECTI64VEXTPROC_LOCAL = void (*)(GLuint id, GLenum pname, GLint64* params);
#endif

namespace bismuth::platform {

inline PlatformLibHandle openDynamicLib(const char* const* candidates, std::size_t count) {
#ifdef _WIN32
    for (std::size_t i = 0; i < count; ++i) {
        if (!candidates[i]) continue;
        HMODULE mod = LoadLibraryA(candidates[i]);
        if (mod) return mod;
    }
    return nullptr;
#else
    for (std::size_t i = 0; i < count; ++i) {
        if (!candidates[i]) continue;
        void* handle = dlopen(candidates[i], RTLD_NOW | RTLD_LOCAL);
        if (handle) return handle;
    }
    return nullptr;
#endif
}

inline void closeDynamicLib(PlatformLibHandle handle) {
    if (!handle) return;
#ifdef _WIN32
    FreeLibrary(handle);
#else
    dlclose(handle);
#endif
}

inline void* getProcAddress(PlatformLibHandle lib, const char* symbolName) {
    if (!symbolName) return nullptr;
#ifdef _WIN32
    if (lib) {
        if (auto* addr = reinterpret_cast<void*>(GetProcAddress(lib, symbolName))) {
            return addr;
        }
    }
    return reinterpret_cast<void*>(wglGetProcAddress(symbolName));
#else
    if (auto* eglAddr = reinterpret_cast<void*>(eglGetProcAddress(symbolName))) {
        return eglAddr;
    }
    if (lib) {
        return dlsym(lib, symbolName);
    }
    return dlsym(RTLD_DEFAULT, symbolName);
#endif
}

inline PlatformGLContext currentGLContext() {
#ifdef _WIN32
    return wglGetCurrentContext();
#else
    return eglGetCurrentContext();
#endif
}

inline PlatformGLDisplay currentGLDisplay() {
#ifdef _WIN32
    return wglGetCurrentDC();
#else
    return eglGetCurrentDisplay();
#endif
}

} // namespace bismuth::platform
