// Minimal OpenGL 3.3 core function loader.
//
// Only the entry points this program actually uses are declared. Every one of
// them (including the GL 1.1 ones) is fetched at runtime through the context's
// proc-address function (glfwGetProcAddress), so no system <GL/gl.h> and no
// generated loader (glad/GLEW) is needed.
#pragma once

#include <cstddef>
#include <string>

#ifdef _WIN32
#define GLAPI_CALL __stdcall
#else
#define GLAPI_CALL
#endif

using GLenum     = unsigned int;
using GLbitfield = unsigned int;
using GLuint     = unsigned int;
using GLint      = int;
using GLsizei    = int;
using GLboolean  = unsigned char;
using GLfloat    = float;
using GLubyte    = unsigned char;
using GLchar     = char;
using GLsizeiptr = std::ptrdiff_t;

// --- Constants ---------------------------------------------------------------
constexpr GLboolean GL_FALSE = 0;
constexpr GLboolean GL_TRUE  = 1;

constexpr GLenum GL_POINTS     = 0x0000;
constexpr GLenum GL_LINES      = 0x0001;
constexpr GLenum GL_LINE_STRIP = 0x0003;
constexpr GLenum GL_TRIANGLES  = 0x0004;

constexpr GLbitfield GL_COLOR_BUFFER_BIT = 0x4000;

constexpr GLenum GL_BLEND               = 0x0BE2;
constexpr GLenum GL_MULTISAMPLE         = 0x809D;
constexpr GLenum GL_SRC_ALPHA           = 0x0302;
constexpr GLenum GL_ONE_MINUS_SRC_ALPHA = 0x0303;
constexpr GLenum GL_FRONT_AND_BACK      = 0x0408;
constexpr GLenum GL_LINE                = 0x1B01;
constexpr GLenum GL_FILL                = 0x1B02;

constexpr GLenum GL_UNSIGNED_BYTE = 0x1401;
constexpr GLenum GL_UNSIGNED_INT  = 0x1405;
constexpr GLenum GL_FLOAT         = 0x1406;

constexpr GLenum GL_RENDERER = 0x1F01;
constexpr GLenum GL_VERSION  = 0x1F02;

constexpr GLenum GL_TEXTURE_2D            = 0x0DE1;
constexpr GLenum GL_TEXTURE0              = 0x84C0;
constexpr GLenum GL_TEXTURE_MAG_FILTER    = 0x2800;
constexpr GLenum GL_TEXTURE_MIN_FILTER    = 0x2801;
constexpr GLenum GL_TEXTURE_WRAP_S        = 0x2802;
constexpr GLenum GL_TEXTURE_WRAP_T        = 0x2803;
constexpr GLenum GL_NEAREST               = 0x2600;
constexpr GLenum GL_LINEAR                = 0x2601;
constexpr GLenum GL_LINEAR_MIPMAP_LINEAR  = 0x2703;
constexpr GLenum GL_REPEAT                = 0x2901;
constexpr GLenum GL_RGBA                  = 0x1908;
constexpr GLenum GL_RGBA8                 = 0x8058;
constexpr GLenum GL_UNPACK_ALIGNMENT      = 0x0CF5;
constexpr GLenum GL_PACK_ALIGNMENT        = 0x0D05;

constexpr GLenum GL_FRAGMENT_SHADER  = 0x8B30;
constexpr GLenum GL_VERTEX_SHADER    = 0x8B31;
constexpr GLenum GL_COMPILE_STATUS   = 0x8B81;
constexpr GLenum GL_LINK_STATUS      = 0x8B82;
constexpr GLenum GL_INFO_LOG_LENGTH  = 0x8B84;

constexpr GLenum GL_ARRAY_BUFFER         = 0x8892;
constexpr GLenum GL_ELEMENT_ARRAY_BUFFER = 0x8893;
constexpr GLenum GL_STATIC_DRAW          = 0x88E4;

constexpr GLenum GL_READ_FRAMEBUFFER      = 0x8CA8;
constexpr GLenum GL_DRAW_FRAMEBUFFER      = 0x8CA9;
constexpr GLenum GL_FRAMEBUFFER_COMPLETE  = 0x8CD5;
constexpr GLenum GL_COLOR_ATTACHMENT0     = 0x8CE0;
constexpr GLenum GL_FRAMEBUFFER           = 0x8D40;
constexpr GLenum GL_RENDERBUFFER          = 0x8D41;

// --- Functions (X-macro: return type, name without "gl", parameters) --------
#define GLAPI_FUNCTIONS(X)                                                                         \
    X(void, Clear, GLbitfield mask)                                                                \
    X(void, ClearColor, GLfloat r, GLfloat g, GLfloat b, GLfloat a)                                \
    X(void, Viewport, GLint x, GLint y, GLsizei w, GLsizei h)                                      \
    X(void, Enable, GLenum cap)                                                                    \
    X(void, Disable, GLenum cap)                                                                   \
    X(void, BlendFunc, GLenum sfactor, GLenum dfactor)                                             \
    X(void, PolygonMode, GLenum face, GLenum mode)                                                 \
    X(void, PointSize, GLfloat size)                                                               \
    X(GLenum, GetError, void)                                                                      \
    X(const GLubyte*, GetString, GLenum name)                                                      \
    X(void, PixelStorei, GLenum pname, GLint param)                                                \
    X(void, ReadPixels, GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type,        \
      void* data)                                                                                  \
    X(void, GenTextures, GLsizei n, GLuint* textures)                                              \
    X(void, DeleteTextures, GLsizei n, const GLuint* textures)                                     \
    X(void, BindTexture, GLenum target, GLuint texture)                                            \
    X(void, TexImage2D, GLenum target, GLint level, GLint internalFormat, GLsizei w, GLsizei h,    \
      GLint border, GLenum format, GLenum type, const void* pixels)                                \
    X(void, TexParameteri, GLenum target, GLenum pname, GLint param)                               \
    X(void, GenerateMipmap, GLenum target)                                                         \
    X(void, ActiveTexture, GLenum texture)                                                         \
    X(GLuint, CreateShader, GLenum type)                                                           \
    X(void, ShaderSource, GLuint shader, GLsizei count, const GLchar* const* source,               \
      const GLint* length)                                                                         \
    X(void, CompileShader, GLuint shader)                                                          \
    X(void, GetShaderiv, GLuint shader, GLenum pname, GLint* params)                               \
    X(void, GetShaderInfoLog, GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* log)        \
    X(void, DeleteShader, GLuint shader)                                                           \
    X(GLuint, CreateProgram, void)                                                                 \
    X(void, AttachShader, GLuint program, GLuint shader)                                           \
    X(void, LinkProgram, GLuint program)                                                           \
    X(void, GetProgramiv, GLuint program, GLenum pname, GLint* params)                             \
    X(void, GetProgramInfoLog, GLuint program, GLsizei bufSize, GLsizei* length, GLchar* log)      \
    X(void, DeleteProgram, GLuint program)                                                         \
    X(void, UseProgram, GLuint program)                                                            \
    X(GLint, GetUniformLocation, GLuint program, const GLchar* name)                               \
    X(void, Uniform1i, GLint location, GLint v0)                                                   \
    X(void, Uniform4f, GLint location, GLfloat x, GLfloat y, GLfloat z, GLfloat w)                 \
    X(void, UniformMatrix4fv, GLint location, GLsizei count, GLboolean transpose,                  \
      const GLfloat* value)                                                                        \
    X(void, GenVertexArrays, GLsizei n, GLuint* arrays)                                            \
    X(void, DeleteVertexArrays, GLsizei n, const GLuint* arrays)                                   \
    X(void, BindVertexArray, GLuint array)                                                         \
    X(void, GenBuffers, GLsizei n, GLuint* buffers)                                                \
    X(void, DeleteBuffers, GLsizei n, const GLuint* buffers)                                       \
    X(void, BindBuffer, GLenum target, GLuint buffer)                                              \
    X(void, BufferData, GLenum target, GLsizeiptr size, const void* data, GLenum usage)            \
    X(void, VertexAttribPointer, GLuint index, GLint size, GLenum type, GLboolean normalized,      \
      GLsizei stride, const void* pointer)                                                         \
    X(void, EnableVertexAttribArray, GLuint index)                                                 \
    X(void, DrawElements, GLenum mode, GLsizei count, GLenum type, const void* indices)            \
    X(void, DrawArrays, GLenum mode, GLint first, GLsizei count)                                   \
    X(void, GenFramebuffers, GLsizei n, GLuint* ids)                                               \
    X(void, DeleteFramebuffers, GLsizei n, const GLuint* ids)                                      \
    X(void, BindFramebuffer, GLenum target, GLuint framebuffer)                                    \
    X(void, FramebufferRenderbuffer, GLenum target, GLenum attachment, GLenum rbTarget,            \
      GLuint renderbuffer)                                                                         \
    X(GLenum, CheckFramebufferStatus, GLenum target)                                               \
    X(void, GenRenderbuffers, GLsizei n, GLuint* ids)                                              \
    X(void, DeleteRenderbuffers, GLsizei n, const GLuint* ids)                                     \
    X(void, BindRenderbuffer, GLenum target, GLuint renderbuffer)                                  \
    X(void, RenderbufferStorage, GLenum target, GLenum internalFormat, GLsizei w, GLsizei h)       \
    X(void, RenderbufferStorageMultisample, GLenum target, GLsizei samples, GLenum internalFormat, \
      GLsizei w, GLsizei h)                                                                        \
    X(void, BlitFramebuffer, GLint sx0, GLint sy0, GLint sx1, GLint sy1, GLint dx0, GLint dy0,     \
      GLint dx1, GLint dy1, GLbitfield mask, GLenum filter)

#define GLAPI_DECLARE(ret, name, ...)                         \
    using PFN_gl##name = ret(GLAPI_CALL*)(__VA_ARGS__);      \
    extern PFN_gl##name gl##name;
GLAPI_FUNCTIONS(GLAPI_DECLARE)
#undef GLAPI_DECLARE

namespace glapi {

using GenericProc = void (*)();
using LoadProc    = GenericProc (*)(const char* name);

// Resolves every function above. Returns false and lists the missing names in
// `missing` if the driver does not provide one of them.
bool load(LoadProc loader, std::string& missing);

} // namespace glapi
