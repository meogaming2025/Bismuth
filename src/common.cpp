#include "platform_gl.hpp"

using ProcGlObjectLabel = void (*)(GLenum identifier, GLuint name, GLsizei length, const GLchar* label);
ProcGlObjectLabel glObjectLabelProc = nullptr;

namespace {

using FnGenQueries = void (*)(GLsizei n, GLuint* ids);
using FnDeleteQueries = void (*)(GLsizei n, const GLuint* ids);
using FnBeginQuery = void (*)(GLenum target, GLuint id);
using FnEndQuery = void (*)(GLenum target);
using FnGetQueryObjecti64v = void (*)(GLuint id, GLenum pname, int64_t* params);

FnGenQueries gGenQueriesEXT = nullptr;
FnDeleteQueries gDeleteQueriesEXT = nullptr;
FnBeginQuery gBeginQueryEXT = nullptr;
FnEndQuery gEndQueryEXT = nullptr;
FnGetQueryObjecti64v gGetQueryObjecti64vEXT = nullptr;

} // namespace

void initPlatformGLProcs() {
#ifdef _WIN32
    glObjectLabelProc = reinterpret_cast<ProcGlObjectLabel>(
        bismuth::platform::getProcAddress(nullptr, "glObjectLabel")
    );
#else
    glObjectLabelProc = reinterpret_cast<ProcGlObjectLabel>(
        bismuth::platform::getProcAddress(nullptr, "glObjectLabelKHR")
    );
    if (!glObjectLabelProc) {
        glObjectLabelProc = reinterpret_cast<ProcGlObjectLabel>(
            bismuth::platform::getProcAddress(nullptr, "glObjectLabel")
        );
    }

    gGenQueriesEXT = reinterpret_cast<FnGenQueries>(
        bismuth::platform::getProcAddress(nullptr, "glGenQueriesEXT")
    );
    gDeleteQueriesEXT = reinterpret_cast<FnDeleteQueries>(
        bismuth::platform::getProcAddress(nullptr, "glDeleteQueriesEXT")
    );
    gBeginQueryEXT = reinterpret_cast<FnBeginQuery>(
        bismuth::platform::getProcAddress(nullptr, "glBeginQueryEXT")
    );
    gEndQueryEXT = reinterpret_cast<FnEndQuery>(
        bismuth::platform::getProcAddress(nullptr, "glEndQueryEXT")
    );
    gGetQueryObjecti64vEXT = reinterpret_cast<FnGetQueryObjecti64v>(
        bismuth::platform::getProcAddress(nullptr, "glGetQueryObjecti64vEXT")
    );
#endif
}

bool hasGPUTimerExtension() {
#ifdef _WIN32
    return true;
#else
    return gGenQueriesEXT && gDeleteQueriesEXT && gBeginQueryEXT && gEndQueryEXT && gGetQueryObjecti64vEXT;
#endif
}

void beginGPUTimerQuery(GLuint queryId) {
#ifdef _WIN32
    glBeginQuery(GL_TIME_ELAPSED, queryId);
#else
    if (gBeginQueryEXT) {
        gBeginQueryEXT(GL_TIME_ELAPSED, queryId);
    }
#endif
}

void endGPUTimerQuery() {
#ifdef _WIN32
    glEndQuery(GL_TIME_ELAPSED);
#else
    if (gEndQueryEXT) {
        gEndQueryEXT(GL_TIME_ELAPSED);
    }
#endif
}
