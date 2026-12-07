#ifndef RENDERER
#define RENDERER
#include <wayland-client.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <vector>
#include <cstdint>
#include <wayland-egl.h>
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"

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
    GLuint mTexture;

    // camera position
    glm::mat4 viewMat;
    GLfloat x_pos = 0.0f;
    GLfloat y_pos = 0.0f;
    GLfloat z_pos = -3.0f;

    GLfloat x_look = 0.0f;
    GLfloat y_look = 0.0f;
    GLfloat z_look = 0.0f;


    std::vector<std::uint8_t> pixelsBuffer;
    bool isTextureCreated = false;

    int GLOBAL_WIDTH = 1080;
    int GLOBAL_HEIGHT = 600;
public:
    int initializeRenderer(wl_display*, wl_egl_window*);
    void render(int32_t width, int32_t height);
    void initTriangle();
    void handleKeyEvent(char key, bool pressed);
};

#endif