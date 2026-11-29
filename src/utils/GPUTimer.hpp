#pragma once

#include "../platform_gl.hpp"
#include <cstdint>
#include <string>
#include <utility>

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
#endif
        return time;
    }
};
