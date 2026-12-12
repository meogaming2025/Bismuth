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

} // namespace bismuth::platform
```[span_14](start_span)[span_14](end_span)

---

### 2. `Buffer.cpp` (đầy đủ, tương thích `Buffer.hpp` và Android GLES)

```cpp
#include "Buffer.hpp"
#include "platform_gl.hpp"
#include <cassert>
#include <cstring>

using namespace geode::prelude;

namespace {

inline GLbitfield mapTypeToAccessBits(i32 type) {
    if (type == GL_READ_ONLY) return GL_MAP_READ_BIT;
    if (type == GL_WRITE_ONLY) return GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_BUFFER_BIT;
    if (type == GL_READ_WRITE) return GL_MAP_READ_BIT | GL_MAP_WRITE_BIT;
    return static_cast<GLbitfield>(type);
}

inline void readBufferSubDataCompat(GLenum target, GLintptr offset, GLsizeiptr size, void* data) {
#ifdef _WIN32
    glGetBufferSubData(target, offset, size, data);
#else
    using PFN_glGetBufferSubData = void (*)(GLenum, GLintptr, GLsizeiptr, void*);
    static auto fn = reinterpret_cast<PFN_glGetBufferSubData>(
        bismuth::platform::getProcAddress(nullptr, "glGetBufferSubData")
    );
    if (fn) {
        fn(target, offset, size, data);
    } else if (data && size > 0) {
        if (void* mapped = bismuth::platform::mapBufferRangeCompat(target, offset, size, GL_MAP_READ_BIT)) {
            std::memcpy(data, mapped, static_cast<std::size_t>(size));
            bismuth::platform::unmapBufferCompat(target);
        }
    }
#endif
}

} // namespace

Buffer::~Buffer() {
    if (mappedData) {
        if (shouldMap) {
            bindAs(GL_ARRAY_BUFFER);
            bismuth::platform::unmapBufferCompat(GL_ARRAY_BUFFER);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
        } else {
            delete[] mappedData;
        }
        mappedData = nullptr;
    }
    if (id != 0) {
        glDeleteBuffers(1, &id);
        id = 0;
    }
}

void Buffer::read(void* data, usize size, usize offset) {
    assert(data != nullptr);
    assert((offset + size) <= this->size);

    GLint previouslyBoundBuffer = 0;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previouslyBoundBuffer);

    glBindBuffer(GL_ARRAY_BUFFER, id);
    readBufferSubDataCompat(
        GL_ARRAY_BUFFER,
        static_cast<GLintptr>(offset),
        static_cast<GLsizeiptr>(size),
        data
    );

    glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(previouslyBoundBuffer));
}

void Buffer::write(void* data, usize size, usize offset) {
    assert(data != nullptr);
    assert((offset + size) <= this->size);

    GLint previouslyBoundBuffer = 0;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previouslyBoundBuffer);

    glBindBuffer(GL_ARRAY_BUFFER, id);
    glBufferSubData(
        GL_ARRAY_BUFFER,
        static_cast<GLintptr>(offset),
        static_cast<GLsizeiptr>(size),
        data
    );

    glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(previouslyBoundBuffer));
}

void* Buffer::map(i32 type) {
    if (mappedData) return nullptr;

    if (shouldMap) {
        bindAs(GL_ARRAY_BUFFER);
        mappedData = static_cast<u8*>(
            bismuth::platform::mapBufferRangeCompat(
                GL_ARRAY_BUFFER,
                0,
                static_cast<GLsizeiptr>(size),
                mapTypeToAccessBits(type)
            )
        );
        if (!mappedData) {
            mappedData = new u8[size];
            shouldMap = false;
        }
    } else {
        mappedData = new u8[size];
    }
    return mappedData;
}

void Buffer::unmap() {
    if (!mappedData) return;

    if (shouldMap) {
        bindAs(GL_ARRAY_BUFFER);
        bismuth::platform::unmapBufferCompat(GL_ARRAY_BUFFER);
    } else {
        delete[] mappedData;
    }
    mappedData = nullptr;
}

void Buffer::flush(usize offset, usize size) {
    if (!mappedData) return;

    if (shouldMap) {
        bindAs(GL_ARRAY_BUFFER);
        bismuth::platform::flushMappedBufferRangeCompat(
            GL_ARRAY_BUFFER,
            static_cast<GLintptr>(offset),
            static_cast<GLsizeiptr>(size)
        );
    } else {
        write(mappedData + offset, size, offset);
    }
}

UPtr<Buffer> Buffer::create(const char* name, usize size, GLenum usage) {
    GLuint buffer = 0;
    glGenBuffers(1, &buffer);

    if (name) {
        bismuth::platform::objectLabelCompat(
            0x82E0 /* GL_BUFFER */,
            buffer,
            static_cast<GLsizei>(std::strlen(name)),
            name
        );
    }

    GLint previouslyBoundBuffer = 0;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previouslyBoundBuffer);

    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(size), nullptr, usage);

    glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(previouslyBoundBuffer));

    auto ret = std::make_unique<Buffer>();
    ret->name = name;
    ret->id = buffer;
    ret->size = size;
    ret->shouldMap = false;

    return ret;
}
```[span_15](start_span)[span_15](end_span)[span_16](start_span)[span_16](end_span)[span_17](start_span)[span_17](end_span)

---

### 3. `GPUTimer.hpp` (đầy đủ, an toàn cho Android GLES)

```cpp
#pragma once

#include <common.hpp>
#include <profiler.hpp>
#include "platform_gl.hpp"

namespace {

inline void genQueriesCompat(GLsizei n, GLuint* ids) {
#ifdef _WIN32
    glGenQueries(n, ids);
#else
    using PFN_glGenQueriesEXT = void (*)(GLsizei, GLuint*);
    static auto fn = reinterpret_cast<PFN_glGenQueriesEXT>(
        bismuth::platform::getProcAddress(nullptr, "glGenQueriesEXT")
    );
    if (fn) fn(n, ids);
#endif
}

inline void deleteQueriesCompat(GLsizei n, const GLuint* ids) {
#ifdef _WIN32
    glDeleteQueries(n, ids);
#else
    using PFN_glDeleteQueriesEXT = void (*)(GLsizei, const GLuint*);
    static auto fn = reinterpret_cast<PFN_glDeleteQueriesEXT>(
        bismuth::platform::getProcAddress(nullptr, "glDeleteQueriesEXT")
    );
    if (fn) fn(n, ids);
#endif
}

inline void beginQueryCompat(GLenum target, GLuint id) {
#ifdef _WIN32
    glBeginQuery(target, id);
#else
    using PFN_glBeginQueryEXT = void (*)(GLenum, GLuint);
    static auto fn = reinterpret_cast<PFN_glBeginQueryEXT>(
        bismuth::platform::getProcAddress(nullptr, "glBeginQueryEXT")
    );
    if (fn) fn(0x88BF /* GL_TIME_ELAPSED_EXT */, id);
#endif
}

inline void endQueryCompat(GLenum target) {
#ifdef _WIN32
    glEndQuery(target);
#else
    using PFN_glEndQueryEXT = void (*)(GLenum);
    static auto fn = reinterpret_cast<PFN_glEndQueryEXT>(
        bismuth::platform::getProcAddress(nullptr, "glEndQueryEXT")
    );
    if (fn) fn(0x88BF /* GL_TIME_ELAPSED_EXT */);
#endif
}

inline void getQueryObjecti64vCompat(GLuint id, GLenum pname, i64* params) {
    if (!params) return;
#ifdef _WIN32
    glGetQueryObjecti64v(id, pname, params);
#else
    using PFN_glGetQueryObjecti64vEXT = void (*)(GLuint, GLenum, GLint64*);
    static auto fn = reinterpret_cast<PFN_glGetQueryObjecti64vEXT>(
        bismuth::platform::getProcAddress(nullptr, "glGetQueryObjecti64vEXT")
    );
    if (fn) {
        fn(id, pname, reinterpret_cast<GLint64*>(params));
    } else {
        *params = 0;
    }
#endif
}

} // namespace

class GPUTimer {
public:
    inline GPUTimer(const char* name)
        : name(name)
    {
        genQueriesCompat(1, &queryObject);
        profiler::addTimer(this);
    }

    inline ~GPUTimer() {
        deleteQueriesCompat(1, &queryObject);
        profiler::removeTimer(this);
    }

    inline void start() {
        if (profiler::isTakingGPUTime)
            beginQueryCompat(GL_TIME_ELAPSED, queryObject);
    }

    inline void stop() {
        if (profiler::isTakingGPUTime) {
            endQueryCompat(GL_TIME_ELAPSED);
            getQueryObjecti64vCompat(queryObject, GL_QUERY_RESULT, &time);
        }
    }

    inline const char* getName() const { return name; }
    inline i64 getTime() const { return time; }

private:
    i64 time = 0;
    const char* name = nullptr;
    u32 queryObject = 0;
};
```[span_18](start_span)[span_18](end_span)[span_19](start_span)[span_19](end_span)

---

### 4. `SAOBuffer.hpp` (sửa `assert(mappedBuffer[0] != nullptr)` và khởi tạo `entryCount = 0`)

```cpp
#pragma once

#include "Buffer.hpp"
#include <cassert>

template <typename T>
struct RefLikePtr {
    T* ptr;

    operator T() const {
        return *ptr;
    }

    T& operator=(const T& value) {
        *ptr = value;
        return *ptr;
    }
};

#define __SAO_VARS_AS_TEMPLATE_ARGS(I, B, T, N) , T
#define __SAO_VARS_AS_ENTRY_MEMBERS(I, B, T, N) RefLikePtr<T> N;
#define __SAO_VARS_AS_ARRAY_ENTRY(I, B, T, N) B,
#define __SAO_VARS_AS_NAME_ENTRY(I, B, T, N) #N,
#define __SAO_VARS_COUNT(I, B, T, N) + 1

#define SAO_BUFFER(Vars_, Name_) \
    struct Name_ { \
        constexpr static const char* __name = #Name_; \
        constexpr static u32 __bindingIds[] = {Vars_(, __SAO_VARS_AS_ARRAY_ENTRY)}; \
        constexpr static const char* __varNames[] = {Vars_(, __SAO_VARS_AS_NAME_ENTRY)}; \
        using Buffer = SAOBuffer<Name_ Vars_(, __SAO_VARS_AS_TEMPLATE_ARGS)>; \
        union { \
            u8* __variables[0 Vars_(, __SAO_VARS_COUNT)]; \
            struct { \
                Vars_(, __SAO_VARS_AS_ENTRY_MEMBERS) \
            }; \
        }; \
    };

template <typename Entry_, typename ...Vars_>
class SAOBuffer;

#define TOTAL_SPRITE_COUNT 0

#include "../../resources/shaders/headers/shared.h"

/*
    This allows for better organization of struct-of-arrays GPU buffers.
*/
template <typename Entry_, typename ...Vars_>
class SAOBuffer {
public:
    Entry_ at(usize index) {
        if constexpr (sizeof...(Vars_) > 0) {
            assert(mappedBuffer[0] != nullptr);
        }
        Entry_ entry;
        if constexpr (sizeof...(Vars_) > 0) {
            fillEntryRecursive<Vars_...>(entry, 0, index);
        }
        return entry;
    }

    Entry_ operator[](size_t index) { return at(index); }

    void bind() {
        if constexpr (sizeof...(Vars_) > 0) {
            bindBuffersRecursive<Vars_...>(0);
        }
    }

    void flushAll() {
        for (usize i = 0; i < sizeof...(Vars_); i++)
            buffers[i]->flush(0, buffers[i]->getSize());
    }

    void flushAllAndUnmap() {
        flushAll();
        for (usize i = 0; i < sizeof...(Vars_); i++) {
            buffers[i]->unmap();
            mappedBuffer[i] = nullptr;
        }
    }

    static UPtr<SAOBuffer<Entry_, Vars_...>> create(usize entryCount, GLenum usage, bool shouldMap = true) {
        auto ret = std::make_unique<SAOBuffer<Entry_, Vars_...>>();
        if (ret->init(entryCount, usage, shouldMap))
            return ret;
        else
            return nullptr;
    }

    inline usize getByteSize() const {
        usize size = 0;
        for (usize i = 0; i < sizeof...(Vars_); i++)
            size += buffers[i]->getSize();
        return size;
    }

private:
    template <typename Var_, typename ...OtherVars_>
    bool createBuffersRecursive(usize index, bool shouldMap) {
        usize size = sizeof(Var_) * entryCount;
        std::string name = std::string(Entry_::__name) + "_" + Entry_::__varNames[index];
        buffers[index] = Buffer::create(name.c_str(), size, usage);
        if (!buffers[index])
            return false;

        if (shouldMap)
            mappedBuffer[index] = (u8*)buffers[index]->mapReadWrite();

        if constexpr (sizeof...(OtherVars_) > 0)
            return createBuffersRecursive<OtherVars_...>(index + 1, shouldMap);
        return true;
    }

    bool init(usize entryCount, GLenum usage, bool shouldMap) {
        this->entryCount = entryCount;
        this->usage = usage;
        if constexpr (sizeof...(Vars_) > 0) {
            return createBuffersRecursive<Vars_...>(0, shouldMap);
        }
        return true;
    }

    template <typename Var_, typename ...OtherVars_>
    void fillEntryRecursive(Entry_& entry, usize varIndex, usize dataIndex) {
        entry.__variables[varIndex] = mappedBuffer[varIndex] + sizeof(Var_) * dataIndex;

        if constexpr (sizeof...(OtherVars_) > 0)
            fillEntryRecursive<OtherVars_...>(entry, varIndex + 1, dataIndex);
    }

    template <typename Var_, typename ...OtherVars_>
    void bindBuffersRecursive(usize varIndex) {
        buffers[varIndex]->bindAsStorageBuffer(Entry_::__bindingIds[varIndex]);

        if constexpr (sizeof...(OtherVars_) > 0)
            bindBuffersRecursive<OtherVars_...>(varIndex + 1);
    }

private:
    GLenum usage = 0;
    UPtr<Buffer> buffers[sizeof...(Vars_)] = {};
    u8* mappedBuffer[sizeof...(Vars_)] = {nullptr};
    usize entryCount = 0;
};
```[span_20](start_span)[span_20](end_span)

---

### Lưu ý thêm cho `ObjectBatch.cpp` và `GroupManager.cpp`
* `GroupManager.cpp` đã khớp với `Buffer.hpp` (`createDynamicDraw`, `mapReadWrite`, `flush`, `getSize`, `write(std::span<PulseEntry>)`)[span_21](start_span)[span_21](end_span)[span_22](start_span)[span_22](end_span).
* `ObjectBatch.cpp` khớp với `Buffer.hpp` (`createStaticDraw`, `createGPUExclusive`, `bindAs`, `bindAsStorageBuffer`) và `GPUTimer.hpp` (`start()`, `stop()`)[span_23](start_span)[span_23](end_span)[span_24](start_span)[span_24](end_span)[span_25](start_span)[span_25](end_span). Tuy nhiên nếu `glMultiDrawArraysIndirect` hoặc `glDispatchCompute` hoặc `glMemoryBarrier` vẫn báo undefined reference trên Android NDK, hãy gửi thêm log lỗi của lần build tiếp theo để mình bọc thêm loader `getProcAddress` tương tự cho các hàm đó.
