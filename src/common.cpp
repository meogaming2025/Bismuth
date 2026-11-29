#include "platform_gl.hpp"

using ProcGlObjectLabel = void (*)(GLenum identifier, GLuint name, GLsizei length, const GLchar* label);
ProcGlObjectLabel glObjectLabelProc = nullptr;

namespace {

PFNGLGENQUERIESEXTPROC_LOCAL gGenQueriesEXT = nullptr;
PFNGLDELETEQUERIESEXTPROC_LOCAL gDeleteQueriesEXT = nullptr;
PFNGLBEGINQUERYEXTPROC_LOCAL gBeginQueryEXT = nullptr;
PFNGLENDQUERYEXTPROC_LOCAL gEndQueryEXT = nullptr;
PFNGLGETQUERYOBJECTI64VEXTPROC_LOCAL gGetQueryObjecti64vEXT = nullptr;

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

    gGenQueriesEXT = reinterpret_cast<PFNGLGENQUERIESEXTPROC_LOCAL>(
        bismuth::platform::getProcAddress(nullptr, "glGenQueriesEXT")
    );
    gDeleteQueriesEXT = reinterpret_cast<PFNGLDELETEQUERIESEXTPROC_LOCAL>(
        bismuth::platform::getProcAddress(nullptr, "glDeleteQueriesEXT")
    );
    gBeginQueryEXT = reinterpret_cast<PFNGLBEGINQUERYEXTPROC_LOCAL>(
        bismuth::platform::getProcAddress(nullptr, "glBeginQueryEXT")
    );
    gEndQueryEXT = reinterpret_cast<PFNGLENDQUERYEXTPROC_LOCAL>(
        bismuth::platform::getProcAddress(nullptr, "glEndQueryEXT")
    );
    gGetQueryObjecti64vEXT = reinterpret_cast<PFNGLGETQUERYOBJECTI64VEXTPROC_LOCAL>(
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
        gBeginQueryEXT(GL_TIME_ELAPSED_EXT, queryId);
    }
#endif
}

void endGPUTimerQuery() {
#ifdef _WIN32
    glEndQuery(GL_TIME_ELAPSED);
#else
    if (gEndQueryEXT) {
        gEndQueryEXT(GL_TIME_ELAPSED_EXT);
    }
#endif
}
