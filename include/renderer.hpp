#ifndef RENDERER
#define RENDERER
#include <wayland-client.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <wayland-egl.h>
class Renderer{
    EGLDisplay mEglDisplay;
    EGLConfig mEglConfig;
    EGLint numConfigs;
    EGLContext mEglContext;
    EGLSurface mEglSurface;
    EGLint majorVersion;
    EGLint minorVersion;

    GLuint mTriangleProgram;
    GLuint VAO;
public:
    int initializeRenderer(wl_display*, wl_egl_window*);
    void render(int32_t width, int32_t height);
    void initTriangle();
};

#endif