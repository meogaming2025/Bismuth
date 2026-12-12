#pragma once

#include "../platform_gl.hpp"
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace bismuth::platform {

inline void getQueryObjecti64vCompat(GLuint id, GLenum pname, int64_t* params) {
    if (!params) return;
#ifdef _WIN32
    glGetQueryObjecti64v(id, pname, params);
#else
    using PFN_glGetQueryObjecti64vEXT = void (*)(GLuint id, GLenum pname, int64_t* params);
    static auto fn = reinterpret_cast<PFN_glGetQueryObjecti64vEXT>(
        getProcAddress(nullptr, "glGetQueryObjecti64vEXT")
    );
    if (!fn) {
        fn = reinterpret_cast<PFN_glGetQueryObjecti64vEXT>(
            getProcAddress(nullptr, "glGetQueryObjecti64v")
        );
    }
    if (fn) {
        fn(id, pname, params);
    } else {
        *params = 0;
    }
#endif
}

} // namespace bismuth::platform

class GPUTimer {
public:
    std::string name;
    GLuint queryObject = 0;
    int64_t time = 0;
    bool active = false;

    GPUTimer() {
#ifdef _WIN32
        glGenQueries(1, &queryObject);
#endif
    }

    explicit GPUTimer(std::string timerName)
        : name(std::move(timerName)) {
#ifdef _WIN32
        glGenQueries(1, &queryObject);
#endif
    }

    ~GPUTimer() {
#ifdef _WIN32
        if (queryObject != 0) {
            glDeleteQueries(1, &queryObject);
            queryObject = 0;
        }
#endif
    }

    GPUTimer(const GPUTimer&) = delete;
    GPUTimer& operator=(const GPUTimer&) = delete;

    GPUTimer(GPUTimer&& other) noexcept
        : name(std::move(other.name)), queryObject(other.queryObject), time(other.time), active(other.active) {
        other.queryObject = 0;
        other.active = false;
    }

    GPUTimer& operator=(GPUTimer&& other) noexcept {
        if (this != &other) {
#ifdef _WIN32
            if (queryObject != 0) {
                glDeleteQueries(1, &queryObject);
            }
#endif
            name = std::move(other.name);
            queryObject = other.queryObject;
            time = other.time;
            active = other.active;
            other.queryObject = 0;
            other.active = false;
        }
        return *this;
    }

    std::string_view getName() const noexcept {
        return name;
    }

    int64_t getTime() const noexcept {
        return time;
    }

    void begin() {
#ifdef _WIN32
        if (queryObject != 0) {
            glBeginQuery(GL_TIME_ELAPSED, queryObject);
            active = true;
        }
#else
        active = false;
#endif
    }

    void end() {
#ifdef _WIN32
        if (active && queryObject != 0) {
            glEndQuery(GL_TIME_ELAPSED);
            active = false;
        }
#endif
    }

    int64_t getElapsedNanoseconds() {
#ifdef _WIN32
        if (queryObject != 0) {
            glGetQueryObjecti64v(queryObject, GL_QUERY_RESULT, &time);
        }
#else
        if (queryObject != 0) {
            bismuth::platform::getQueryObjecti64vCompat(queryObject, GL_QUERY_RESULT, &time);
        }
#endif
        return time;
    }
};
