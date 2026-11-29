#include "platform_gl.hpp"
#include <array>
#include <cstdio>

#if defined(__has_include)
    #if __has_include(<CL/cl.h>)
        #include <CL/cl.h>
        #include <CL/cl_gl.h>
        #define BISMUTH_HAS_CL_HEADERS 1
    #else
        #define BISMUTH_HAS_CL_HEADERS 0
    #endif
#else
    #define BISMUTH_HAS_CL_HEADERS 0
#endif

namespace {

PlatformLibHandle gOpenCLLib = nullptr;
bool gOpenCLAvailable = false;

#if BISMUTH_HAS_CL_HEADERS
cl_context gCLContext = nullptr;
cl_device_id gCLDevice = nullptr;
cl_command_queue gCLQueue = nullptr;
#endif

} // namespace

bool initOpenCL() {
    if (gOpenCLAvailable) {
        return true;
    }

#ifdef _WIN32
    static constexpr std::array<const char*, 2> kLibs = {
        "OpenCL.dll",
        nullptr
    };
#else
    static constexpr std::array<const char*, 6> kLibs = {
        "libOpenCL.so",
        "/system/vendor/lib64/libOpenCL.so",
        "/vendor/lib64/libOpenCL.so",
        "/system/lib64/libOpenCL.so",
        "/system/vendor/lib64/egl/libGLES_mali.so",
        "/system/vendor/lib64/libOpenCL_adreno.so"
    };
#endif

    gOpenCLLib = bismuth::platform::openDynamicLib(kLibs.data(), kLibs.size());
    if (!gOpenCLLib) {
        gOpenCLAvailable = false;
        return false;
    }

#if BISMUTH_HAS_CL_HEADERS
    using PFN_clGetPlatformIDs = cl_int (*)(cl_uint, cl_platform_id*, cl_uint*);
    using PFN_clGetDeviceIDs = cl_int (*)(cl_platform_id, cl_device_type, cl_uint, cl_device_id*, cl_uint*);
    using PFN_clCreateContext = cl_context (*)(const cl_context_properties*, cl_uint, const cl_device_id*, void (CL_CALLBACK*)(const char*, const void*, size_t, void*), void*, cl_int*);
    using PFN_clCreateCommandQueue = cl_command_queue (*)(cl_context, cl_device_id, cl_command_queue_properties, cl_int*);

    auto fnGetPlatformIDs = reinterpret_cast<PFN_clGetPlatformIDs>(bismuth::platform::getProcAddress(gOpenCLLib, "clGetPlatformIDs"));
    auto fnGetDeviceIDs = reinterpret_cast<PFN_clGetDeviceIDs>(bismuth::platform::getProcAddress(gOpenCLLib, "clGetDeviceIDs"));
    auto fnCreateContext = reinterpret_cast<PFN_clCreateContext>(bismuth::platform::getProcAddress(gOpenCLLib, "clCreateContext"));
    auto fnCreateQueue = reinterpret_cast<PFN_clCreateCommandQueue>(bismuth::platform::getProcAddress(gOpenCLLib, "clCreateCommandQueue"));

    if (!fnGetPlatformIDs || !fnGetDeviceIDs || !fnCreateContext || !fnCreateQueue) {
        bismuth::platform::closeDynamicLib(gOpenCLLib);
        gOpenCLLib = nullptr;
        gOpenCLAvailable = false;
        return false;
    }

    cl_uint numPlatforms = 0;
    if (fnGetPlatformIDs(0, nullptr, &numPlatforms) != CL_SUCCESS || numPlatforms == 0) {
        bismuth::platform::closeDynamicLib(gOpenCLLib);
        gOpenCLLib = nullptr;
        return false;
    }

    cl_platform_id platform = nullptr;
    if (fnGetPlatformIDs(1, &platform, nullptr) != CL_SUCCESS || !platform) {
        bismuth::platform::closeDynamicLib(gOpenCLLib);
        gOpenCLLib = nullptr;
        return false;
    }

    if (fnGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, 1, &gCLDevice, nullptr) != CL_SUCCESS || !gCLDevice) {
        bismuth::platform::closeDynamicLib(gOpenCLLib);
        gOpenCLLib = nullptr;
        return false;
    }

    auto glCtx = bismuth::platform::currentGLContext();
    auto glDisp = bismuth::platform::currentGLDisplay();

    cl_int err = CL_SUCCESS;
    if (glCtx && glDisp) {
#ifdef _WIN32
        const cl_context_properties props[] = {
            CL_GL_CONTEXT_KHR, reinterpret_cast<cl_context_properties>(glCtx),
            CL_WGL_HDC_KHR, reinterpret_cast<cl_context_properties>(glDisp),
            CL_CONTEXT_PLATFORM, reinterpret_cast<cl_context_properties>(platform),
            0
        };
#else
        const cl_context_properties props[] = {
            CL_GL_CONTEXT_KHR, reinterpret_cast<cl_context_properties>(glCtx),
            CL_EGL_DISPLAY_KHR, reinterpret_cast<cl_context_properties>(glDisp),
            CL_CONTEXT_PLATFORM, reinterpret_cast<cl_context_properties>(platform),
            0
        };
#endif
        gCLContext = fnCreateContext(props, 1, &gCLDevice, nullptr, nullptr, &err);
    }

    if (!gCLContext || err != CL_SUCCESS) {
        const cl_context_properties fallbackProps[] = {
            CL_CONTEXT_PLATFORM, reinterpret_cast<cl_context_properties>(platform),
            0
        };
        gCLContext = fnCreateContext(fallbackProps, 1, &gCLDevice, nullptr, nullptr, &err);
    }

    if (!gCLContext || err != CL_SUCCESS) {
        bismuth::platform::closeDynamicLib(gOpenCLLib);
        gOpenCLLib = nullptr;
        return false;
    }

    gCLQueue = fnCreateQueue(gCLContext, gCLDevice, 0, &err);
    if (!gCLQueue || err != CL_SUCCESS) {
        gCLContext = nullptr;
        bismuth::platform::closeDynamicLib(gOpenCLLib);
        gOpenCLLib = nullptr;
        return false;
    }

    gOpenCLAvailable = true;
    return true;
#else
    gOpenCLAvailable = false;
    return false;
#endif
}

bool isOpenCLAvailable() {
    return gOpenCLAvailable;
}

void shutdownOpenCL() {
#if BISMUTH_HAS_CL_HEADERS
    if (gCLQueue) {
        using PFN_clReleaseCommandQueue = cl_int (*)(cl_command_queue);
        if (auto fn = reinterpret_cast<PFN_clReleaseCommandQueue>(bismuth::platform::getProcAddress(gOpenCLLib, "clReleaseCommandQueue"))) {
            fn(gCLQueue);
        }
        gCLQueue = nullptr;
    }
    if (gCLContext) {
        using PFN_clReleaseContext = cl_int (*)(cl_context);
        if (auto fn = reinterpret_cast<PFN_clReleaseContext>(bismuth::platform::getProcAddress(gOpenCLLib, "clReleaseContext"))) {
            fn(gCLContext);
        }
        gCLContext = nullptr;
    }
    gCLDevice = nullptr;
#endif

    if (gOpenCLLib) {
        bismuth::platform::closeDynamicLib(gOpenCLLib);
        gOpenCLLib = nullptr;
    }
    gOpenCLAvailable = false;
}
