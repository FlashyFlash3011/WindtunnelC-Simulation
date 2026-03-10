#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/glew.h>
#include "GLHelpers.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <iostream>

#pragma comment(lib, "opengl32.lib")

namespace GLH {

std::string ReadFile(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) throw std::runtime_error("Cannot open: " + path);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

GLuint CompileShader(const std::string& path, GLenum type) {
    std::string src = ReadFile(path);
    const char* c   = src.c_str();
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &c, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096]; glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        glDeleteShader(s);
        throw std::runtime_error("[Shader] " + path + ": " + log);
    }
    return s;
}

GLuint LinkProgram(std::vector<GLuint> shaders) {
    GLuint prog = glCreateProgram();
    for (auto s : shaders) glAttachShader(prog, s);
    glLinkProgram(prog);
    for (auto s : shaders) { glDetachShader(prog, s); glDeleteShader(s); }
    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[4096]; glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
        glDeleteProgram(prog);
        throw std::runtime_error(std::string("[Program] Link: ") + log);
    }
    return prog;
}

GLuint MakeCompute(const std::string& path) {
    return LinkProgram({ CompileShader(path, GL_COMPUTE_SHADER) });
}

GLuint MakeRender(const std::string& vert, const std::string& frag) {
    return LinkProgram({
        CompileShader(vert, GL_VERTEX_SHADER),
        CompileShader(frag, GL_FRAGMENT_SHADER)
    });
}

GLuint CreateSSBO(GLsizeiptr bytes, GLenum usage) {
    GLuint buf;
    glCreateBuffers(1, &buf);
    glNamedBufferData(buf, bytes, nullptr, usage);
    return buf;
}

GLuint CreateUBO(GLsizeiptr bytes) {
    GLuint buf;
    glCreateBuffers(1, &buf);
    glNamedBufferData(buf, bytes, nullptr, GL_DYNAMIC_DRAW);
    return buf;
}

void CheckGL(const char* label) {
    GLenum err;
    while ((err = glGetError()) != GL_NO_ERROR) {
        std::cerr << "[GL] " << label << " : 0x" << std::hex << err << std::dec << "\n";
    }
}

std::string ExeDir() {
    char buf[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, buf, MAX_PATH);
    std::string p(buf);
    auto pos = p.find_last_of("\\/");
    return pos != std::string::npos ? p.substr(0, pos) : ".";
}

bool MakeGLContext(HWND hwnd, HDC& outDC, HGLRC& outRC) {
    HDC hdc = GetDC(hwnd);
    if (!hdc) return false;

    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize      = sizeof(pfd);
    pfd.nVersion   = 1;
    pfd.dwFlags    = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    pfd.cStencilBits = 8;

    int fmt = ChoosePixelFormat(hdc, &pfd);
    if (!SetPixelFormat(hdc, fmt, &pfd)) return false;

    // Dummy context to load wglCreateContextAttribsARB
    HGLRC dummy = wglCreateContext(hdc);
    wglMakeCurrent(hdc, dummy);

    typedef HGLRC (WINAPI* PFNWGLCCA)(HDC, HGLRC, const int*);
    auto wglCCA = (PFNWGLCCA)wglGetProcAddress("wglCreateContextAttribsARB");
    if (!wglCCA) {
        // Fall back to dummy context
        outDC = hdc; outRC = dummy;
        glewExperimental = GL_TRUE;
        glewInit();
        return true;
    }

    static const int attribs[] = {
        0x2091, 4,          // WGL_CONTEXT_MAJOR_VERSION_ARB
        0x2092, 5,          // WGL_CONTEXT_MINOR_VERSION_ARB
        0x9126, 0x00000001, // WGL_CONTEXT_PROFILE_MASK_ARB = CORE
        0x2094, 0x00000002, // WGL_CONTEXT_FLAGS_ARB = FORWARD_COMPATIBLE
        0
    };

    HGLRC core = wglCCA(hdc, nullptr, attribs);
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(dummy);

    if (!core) return false;
    wglMakeCurrent(hdc, core);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) return false;

    outDC = hdc;
    outRC = core;
    return true;
}

} // namespace GLH
