#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/glew.h>
#include <string>
#include <vector>
#include <initializer_list>

namespace GLH {

std::string ReadFile   (const std::string& path);
GLuint CompileShader   (const std::string& path, GLenum type);
GLuint LinkProgram     (std::vector<GLuint> shaders);
GLuint MakeCompute     (const std::string& path);
GLuint MakeRender      (const std::string& vert, const std::string& frag);
GLuint CreateSSBO      (GLsizeiptr bytes, GLenum usage = GL_DYNAMIC_COPY);
GLuint CreateUBO       (GLsizeiptr bytes);
void   CheckGL         (const char* label);
std::string ExeDir     ();

// Create an OpenGL 4.5 Core context on the given HWND.
// Returns true on success; fills outDC and outRC.
bool MakeGLContext(HWND hwnd, HDC& outDC, HGLRC& outRC);

} // namespace GLH
