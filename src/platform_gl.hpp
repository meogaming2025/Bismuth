#pragma once

#include <cstddef>
#include <cstdint>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>

    using PlatformLibHandle = HMODULE;
    using PlatformGLContext = HGLRC;
    using PlatformGLDisplay = HDC;
#else
    #include <dlfcn.h>
    #include <EGL/egl.h>

    using PlatformLibHandle = void*;
    using PlatformGLContext = EGLContext;
    using PlatformGLDisplay = EGLDisplay;

    #ifndef GL_VERTEX_ARRAY_BINDING
        #define GL_VERTEX_ARRAY_BINDING 0x85B5
    #endif
    #ifndef GL_UNIFORM_BUFFER
        #define GL_UNIFORM_BUFFER 0x8A11
    #endif
    #ifndef GL_SHADER_STORAGE_BUFFER
        #define GL_SHADER_STORAGE_BUFFER 0x90D2
    #endif
    #ifndef GL_DYNAMIC_COPY
        #define GL_DYNAMIC_COPY 0x88EA
    #endif
    #ifndef GL_MAP_READ_BIT
        #define GL_MAP_READ_BIT 0x0001
    #endif
    #ifndef GL_MAP_WRITE_BIT
        #define GL_MAP_WRITE_BIT 0x0002
    #endif
    #ifndef GL_MAP_INVALIDATE_BUFFER_BIT
        #define GL_MAP_INVALIDATE_BUFFER_BIT 0x0008
    #endif
    #ifndef GL_READ_ONLY
        #define GL_READ_ONLY GL_MAP_READ_BIT
    #endif
    #ifndef GL_WRITE_ONLY
        #define GL_WRITE_ONLY GL_MAP_WRITE_BIT
    #endif
    #ifndef GL_READ_WRITE
        #define GL_READ_WRITE (GL_MAP_READ_BIT | GL_MAP_WRITE_BIT)
    #endif
    #ifndef GL_TIME_ELAPSED
        #define GL_TIME_ELAPSED 0x88BF
    #endif
    #ifndef GL_QUERY_RESULT
        #define GL_QUERY_RESULT 0x8866
    #endif
#endif

namespace bismuth::platform {

inline PlatformLibHandle openDynamicLib(const char* const* candidates, std::size_t count) {
#ifdef _WIN32
    for (std::size_t i = 0; i < count; ++i) {
        if (!candidates[i]) continue;
        if (HMODULE mod = LoadLibraryA(candidates[i])) return mod;
    }
    return nullptr;
#else
    for (std::size_t i = 0; i < count; ++i) {
        if (!candidates[i]) continue;
        if (void* handle = dlopen(candidates[i], RTLD_NOW | RTLD_LOCAL)) return handle;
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
        if (auto* addr = reinterpret_cast<void*>(GetProcAddress(lib, symbolName))) return addr;
    }
    return reinterpret_cast<void*>(wglGetProcAddress(symbolName));
#else
    if (auto* eglAddr = reinterpret_cast<void*>(eglGetProcAddress(symbolName))) return eglAddr;
    if (lib) return dlsym(lib, symbolName);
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
