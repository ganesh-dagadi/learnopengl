#include "renderer.hpp"
#include <iostream>

int Renderer::initializeRenderer(
    wl_display* display,
    wl_egl_window* window
) {
    mEglDisplay = eglGetDisplay((EGLNativeDisplayType)display);
    if (mEglDisplay == EGL_NO_DISPLAY) {
        std::cerr << "Failed to get EGL display \n";
        return -1;
    }

    if (!eglInitialize(mEglDisplay, &majorVersion, &minorVersion)) {
        std::cerr << "EGL could not be initialized with Display \n";
        return -1;
    }
    std::cout << "Egl version: " << majorVersion << "." << minorVersion << std::endl;
    const EGLint attributes[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8, 
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_NONE
    };

    if (!eglChooseConfig(mEglDisplay, attributes, &mEglConfig, 1, &numConfigs)){
        std::cerr << "Failed to choose config \n";
        return -1;
    }
    if (numConfigs == 0) {
        std::cerr << "No suitable configuration found \n";
        return -1;
    }

    if (!eglBindAPI(EGL_OPENGL_ES_API)) {
        std::cerr << "Can not bind to OPEN GL ES API \n";
        return -1;
    }

    const EGLint contextAttributes[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3,
        EGL_NONE
    };

    mEglContext = eglCreateContext(
        mEglDisplay,
        mEglConfig,
        EGL_NO_CONTEXT,
        contextAttributes
    );

    if (mEglContext == EGL_NO_CONTEXT) {
        std::cerr << "Failed to create EGL context\n";
        return -1;
    }

    mEglSurface = eglCreateWindowSurface(mEglDisplay, mEglConfig,
    (EGLNativeWindowType) window, nullptr);
    if (mEglSurface == EGL_NO_SURFACE) {
        std::cerr << "Failed to create EGL surface\n";
        return -1;
    }

    eglMakeCurrent(mEglDisplay, mEglSurface, mEglSurface, mEglContext);
    std::cout << "EGL initilaization completed \n";
    return 0;
}

// called in a render loop  
void Renderer::render(int32_t width, int32_t height) {
    glViewport(0, 0, width, height);
    glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    eglSwapBuffers(mEglDisplay, mEglSurface);
}