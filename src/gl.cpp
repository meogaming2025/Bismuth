#include "platform_gl.hpp"
#include "gl.hpp"

namespace {

inline void* glGetProcAddressRaw(const char* name) {
    return bismuth::platform::getProcAddress(nullptr, name);
}

} // namespace

void loadBismuthGL() {
    glad_glDispatchCompute = reinterpret_cast<PFNGLDISPATCHCOMPUTEPROC>(
        glGetProcAddressRaw("glDispatchCompute")
    );
    glad_glGetProgramResourceIndex = reinterpret_cast<PFNGLGETPROGRAMRESOURCEINDEXPROC>(
        glGetProcAddressRaw("glGetProgramResourceIndex")
    );
}
