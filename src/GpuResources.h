// RAII wrappers around the OpenGL objects the renderer uses. Each one owns its
// GL handle, is move-only, and frees the handle in its destructor, so they
// must be destroyed while the GL context is still current.
#pragma once

#include "GLApi.h"
#include "VecMath.h"
#include "RibbonMesh.h"

#include <cstdint>
#include <string>
#include <vector>

class ShaderProgram {
public:
    ShaderProgram() = default;
    ShaderProgram(const char* vertexSource, const char* fragmentSource);
    ~ShaderProgram();
    ShaderProgram(ShaderProgram&& other) noexcept;
    ShaderProgram& operator=(ShaderProgram&& other) noexcept;
    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;

    void use() const;
    void setInt(const char* name, int value) const;
    void setColor(const char* name, float r, float g, float b, float a) const;
    void setMatrix(const char* name, const Mat4& matrix) const;

private:
    void release();
    GLuint program_ = 0;
};

class Texture2D {
public:
    Texture2D() = default;
    // Loads a PNG or JPEG (anything stb_image reads) as RGBA, with mipmaps and
    // repeat wrapping so it tiles along the strip.
    explicit Texture2D(const std::string& path);
    ~Texture2D();
    Texture2D(Texture2D&& other) noexcept;
    Texture2D& operator=(Texture2D&& other) noexcept;
    Texture2D(const Texture2D&) = delete;
    Texture2D& operator=(const Texture2D&) = delete;

    void bind(unsigned unit) const;
    int width() const { return width_; }
    int height() const { return height_; }

private:
    void release();
    GLuint id_ = 0;
    int width_ = 0;
    int height_ = 0;
};

// Vertex array + buffers holding Vertex data (position + uv), optionally
// indexed.
class GpuMesh {
public:
    GpuMesh() = default;
    ~GpuMesh();
    GpuMesh(GpuMesh&& other) noexcept;
    GpuMesh& operator=(GpuMesh&& other) noexcept;
    GpuMesh(const GpuMesh&) = delete;
    GpuMesh& operator=(const GpuMesh&) = delete;

    void upload(const std::vector<Vertex>& vertices, const std::vector<std::uint32_t>& indices = {});
    void draw(GLenum mode) const;
    void drawRange(GLenum mode, int first, int count) const; // non-indexed only
    int vertexCount() const { return vertexCount_; }

private:
    void release();
    GLuint vao_ = 0, vbo_ = 0, ebo_ = 0;
    int vertexCount_ = 0;
    int indexCount_ = 0;
};
