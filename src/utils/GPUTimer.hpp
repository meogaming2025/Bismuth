#pragma once

#include "../platform_gl.hpp"
#include <cstdint>

class GPUTimer {
public:
    GLuint queryObject = 0;
    int64_t time = 0;
    bool active = false;

    GPUTimer() {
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
