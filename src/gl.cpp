#include "platform_gl.hpp"
#include "gl.hpp"

inline void* glGetProcAddressRaw(const char* name) {
    return bismuth::platform::getProcAddress(nullptr, name);
}

void loadGLFunctions() {
#ifdef _WIN32
    gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glGetProcAddressRaw));
#else
    gladLoadGLES2Loader(reinterpret_cast<GLADloadproc>(glGetProcAddressRaw));
#endif
}

void saveAndRestoreVAOExample() {
    GLint storedVAO = 0;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &storedVAO);
    glBindVertexArray(0);
    glBindVertexArray(static_cast<GLuint>(storedVAO));
}
