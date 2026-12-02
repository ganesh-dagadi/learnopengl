#include "renderer.hpp"
#include <iostream>
#include <string>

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

void checkShaderCompilation(GLuint shader, std::string shaderName) {
    GLint success;
    GLchar infoLog[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if(!success)
    {
    glGetShaderInfoLog(shader, 512, NULL, infoLog);
    std::cout << "ERROR::SHADER::" + shaderName + "::COMPILATION_FAILED\n" <<
    infoLog << std::endl;
    }
}

void Renderer::initTriangle() {

    const char* vertexShaderSrc = 
    "#version 300 es \n"
    "layout (location = 0) in vec3 position; \n"
    "void main() { \n"
    "   gl_Position = vec4(position.x, position.y, position.z, 1.0f); \n"
    "}\n";

    const char* fragmentShaderSrc = 
    "#version 300 es \n"
    "precision highp float;\n"
    "uniform vec4 outColor;\n"
    "out vec4 color; \n"
    "void main() { \n"
    "    color = outColor; \n"
    "} \n";

    GLint vertexShader;
    GLint fragmentShader;

    vertexShader = glCreateShader(GL_VERTEX_SHADER);
    fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(vertexShader, 1, &vertexShaderSrc, NULL);
    glCompileShader(vertexShader);

    checkShaderCompilation(vertexShader, "VERTEX");
    

    glShaderSource(fragmentShader, 1, &fragmentShaderSrc, NULL);
    glCompileShader(fragmentShader);

    checkShaderCompilation(fragmentShader, "FRAGMENT");

    mTriangleProgram = glCreateProgram();
    glAttachShader(mTriangleProgram, vertexShader);
    glAttachShader(mTriangleProgram, fragmentShader);
    glLinkProgram(mTriangleProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLfloat vertices[] = {
        -0.5f, -0.5f, 0.0f,
        0.0f, 0.5f, 0.0f,
        0.5f, -0.5f, 0.0f,
        0.75f, 0.5f, 0.0f,
        1.0f, -0.5f, 0.0f
    };

    GLint indices[] = {
        0, 1, 2,
        2, 3, 4
    };

    GLuint VBO;
    GLuint EBO;
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (GLvoid*)0 );
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

}

// called in a render loop  
void Renderer::render(int32_t width, int32_t height) {
    glViewport(0, 0, width, height);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    GLint colorUniform = glGetUniformLocation(mTriangleProgram, "outColor");
    glUseProgram(mTriangleProgram);
    glBindVertexArray(VAO);
    glUniform4f(colorUniform, 1.0f, 1.0f, 0.0f, 1.0f);
    glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_INT, 0);
    glUniform4f(colorUniform, 1.0f, 0.5f, 1.0f, 1.0f);
    glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_INT, (void*)(3 * sizeof(GLuint)));
    glBindVertexArray(0);
    eglSwapBuffers(mEglDisplay, mEglSurface);
}