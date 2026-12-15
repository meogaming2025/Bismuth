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
    #include <GLES2/gl2.h>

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
    #ifndef GL_DRAW_INDIRECT_BUFFER
        #define GL_DRAW_INDIRECT_BUFFER 0x8F3F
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
    #ifndef GL_MAP_FLUSH_EXPLICIT_BIT
        #define GL_MAP_FLUSH_EXPLICIT_BIT 0x0010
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

inline void bindBufferBaseCompat(GLenum target, GLuint index, GLuint buffer) {
#ifdef _WIN32
    glBindBufferBase(target, index, buffer);
#else
    using PFN_glBindBufferBase = void (*)(GLenum, GLuint, GLuint);
    static auto fn = reinterpret_cast<PFN_glBindBufferBase>(getProcAddress(nullptr, "glBindBufferBase"));
    if (fn) fn(target, index, buffer);
#endif
}

inline void bindBufferRangeCompat(GLenum target, GLuint index, GLuint buffer, GLintptr offset, GLsizeiptr size) {
#ifdef _WIN32
    glBindBufferRange(target, index, buffer, offset, size);
#else
    using PFN_glBindBufferRange = void (*)(GLenum, GLuint, GLuint, GLintptr, GLsizeiptr);
    static auto fn = reinterpret_cast<PFN_glBindBufferRange>(getProcAddress(nullptr, "glBindBufferRange"));
    if (fn) fn(target, index, buffer, offset, size);
#endif
}

inline void* mapBufferRangeCompat(GLenum target, GLintptr offset, GLsizeiptr length, GLbitfield access) {
#ifdef _WIN32
    return glMapBufferRange(target, offset, length, access);
#else
    using PFN_glMapBufferRange = void* (*)(GLenum, GLintptr, GLsizeiptr, GLbitfield);
    static auto fn = reinterpret_cast<PFN_glMapBufferRange>(getProcAddress(nullptr, "glMapBufferRange"));
    if (!fn) {
        fn = reinterpret_cast<PFN_glMapBufferRange>(getProcAddress(nullptr, "glMapBufferRangeEXT"));
    }
    return fn ? fn(target, offset, length, access) : nullptr;
#endif
}

inline GLboolean unmapBufferCompat(GLenum target) {
#ifdef _WIN32
    return glUnmapBuffer(target);
#else
    using PFN_glUnmapBuffer = GLboolean (*)(GLenum);
    static auto fn = reinterpret_cast<PFN_glUnmapBuffer>(getProcAddress(nullptr, "glUnmapBuffer"));
    if (!fn) {
        fn = reinterpret_cast<PFN_glUnmapBuffer>(getProcAddress(nullptr, "glUnmapBufferOES"));
    }
    return fn ? fn(target) : GL_FALSE;
#endif
}

inline void flushMappedBufferRangeCompat(GLenum target, GLintptr offset, GLsizeiptr length) {
#ifdef _WIN32
    glFlushMappedBufferRange(target, offset, length);
#else
    using PFN_glFlushMappedBufferRange = void (*)(GLenum, GLintptr, GLsizeiptr);
    static auto fn = reinterpret_cast<PFN_glFlushMappedBufferRange>(getProcAddress(nullptr, "glFlushMappedBufferRange"));
    if (!fn) {
        fn = reinterpret_cast<PFN_glFlushMappedBufferRange>(getProcAddress(nullptr, "glFlushMappedBufferRangeEXT"));
    }
    if (fn) fn(target, offset, length);
#endif
}

inline void objectLabelCompat(GLenum identifier, GLuint name, GLsizei length, const char* label) {
#ifdef _WIN32
    glObjectLabel(identifier, name, length, label);
#else
    using PFN_glObjectLabel = void (*)(GLenum, GLuint, GLsizei, const char*);
    static auto fn = reinterpret_cast<PFN_glObjectLabel>(getProcAddress(nullptr, "glObjectLabel"));
    if (!fn) {
        fn = reinterpret_cast<PFN_glObjectLabel>(getProcAddress(nullptr, "glObjectLabelKHR"));
    }
    if (fn) fn(identifier, name, length, label);
#endif
}

inline void shaderStorageBlockBindingCompat(GLuint program, GLuint storageBlockIndex, GLuint storageBlockBinding) {
#ifdef _WIN32
    glShaderStorageBlockBinding(program, storageBlockIndex, storageBlockBinding);
#else
    using PFN_glShaderStorageBlockBinding = void (*)(GLuint, GLuint, GLuint);
    static auto fn = reinterpret_cast<PFN_glShaderStorageBlockBinding>(getProcAddress(nullptr, "glShaderStorageBlockBinding"));
    if (fn) fn(program, storageBlockIndex, storageBlockBinding);
#endif
}

inline void uniformBlockBindingCompat(GLuint program, GLuint uniformBlockIndex, GLuint uniformBlockBinding) {
#ifdef _WIN32
    glUniformBlockBinding(program, uniformBlockIndex, uniformBlockBinding);
#else
    using PFN_glUniformBlockBinding = void (*)(GLuint, GLuint, GLuint);
    static auto fn = reinterpret_cast<PFN_glUniformBlockBinding>(getProcAddress(nullptr, "glUniformBlockBinding"));
    if (fn) fn(program, uniformBlockIndex, uniformBlockBinding);
#endif
}

inline GLuint getProgramResourceIndexCompat(GLuint program, GLenum programInterface, const char* name) {
#ifdef _WIN32
    return glGetProgramResourceIndex(program, programInterface, name);
#else
    using PFN_glGetProgramResourceIndex = GLuint (*)(GLuint, GLenum, const char*);
    static auto fn = reinterpret_cast<PFN_glGetProgramResourceIndex>(getProcAddress(nullptr, "glGetProgramResourceIndex"));
    return fn ? fn(program, programInterface, name) : 0;
#endif
}

inline GLuint getUniformBlockIndexCompat(GLuint program, const char* uniformBlockName) {
#ifdef _WIN32
    return glGetUniformBlockIndex(program, uniformBlockName);
#else
    using PFN_glGetUniformBlockIndex = GLuint (*)(GLuint, const char*);
    static auto fn = reinterpret_cast<PFN_glGetUniformBlockIndex>(getProcAddress(nullptr, "glGetUniformBlockIndex"));
    return fn ? fn(program, uniformBlockName) : 0;
#endif
}

inline void uniform1uiCompat(GLint location, GLuint v0) {
#ifdef _WIN32
    glUniform1ui(location, v0);
#else
    using PFN_glUniform1ui = void (*)(GLint, GLuint);
    static auto fn = reinterpret_cast<PFN_glUniform1ui>(getProcAddress(nullptr, "glUniform1ui"));
    if (fn) fn(location, v0);
#endif
}

} // namespace bismuth::platform
