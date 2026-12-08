#include "GpuResources.h"

#include "stb_image.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

// --- ShaderProgram -----------------------------------------------------------

namespace {

GLuint compileStage(GLenum type, const char* source)
{
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &len);
        std::string log(static_cast<std::size_t>(len > 1 ? len : 1), '\0');
        glGetShaderInfoLog(shader, len, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error(std::string(type == GL_VERTEX_SHADER ? "vertex" : "fragment") +
                                 " shader failed to compile:\n" + log);
    }
    return shader;
}

} // namespace

ShaderProgram::ShaderProgram(const char* vertexSource, const char* fragmentSource)
{
    const GLuint vs = compileStage(GL_VERTEX_SHADER, vertexSource);
    GLuint fs = 0;
    try {
        fs = compileStage(GL_FRAGMENT_SHADER, fragmentSource);
    } catch (...) {
        glDeleteShader(vs);
        throw;
    }

    program_ = glCreateProgram();
    glAttachShader(program_, vs);
    glAttachShader(program_, fs);
    glLinkProgram(program_);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = 0;
    glGetProgramiv(program_, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &len);
        std::string log(static_cast<std::size_t>(len > 1 ? len : 1), '\0');
        glGetProgramInfoLog(program_, len, nullptr, log.data());
        release();
        throw std::runtime_error("shader program failed to link:\n" + log);
    }
}

ShaderProgram::~ShaderProgram() { release(); }

ShaderProgram::ShaderProgram(ShaderProgram&& other) noexcept
    : program_(std::exchange(other.program_, 0)) {}

ShaderProgram& ShaderProgram::operator=(ShaderProgram&& other) noexcept
{
    if (this != &other) {
        release();
        program_ = std::exchange(other.program_, 0);
    }
    return *this;
}

void ShaderProgram::release()
{
    if (program_) glDeleteProgram(program_);
    program_ = 0;
}

void ShaderProgram::use() const { glUseProgram(program_); }

void ShaderProgram::setInt(const char* name, int value) const
{
    glUniform1i(glGetUniformLocation(program_, name), value);
}

void ShaderProgram::setColor(const char* name, float r, float g, float b, float a) const
{
    glUniform4f(glGetUniformLocation(program_, name), r, g, b, a);
}

void ShaderProgram::setMatrix(const char* name, const Mat4& matrix) const
{
    glUniformMatrix4fv(glGetUniformLocation(program_, name), 1, GL_FALSE, matrix.data());
}

// --- Texture2D -----------------------------------------------------------------

Texture2D::Texture2D(const std::string& path)
{
    // Image rows start at the top; OpenGL's v = 0 is the bottom row.
    stbi_set_flip_vertically_on_load(1);
    int channels = 0;
    unsigned char* pixels = stbi_load(path.c_str(), &width_, &height_, &channels, 4);
    if (!pixels)
        throw std::runtime_error("cannot load texture '" + path + "': " + stbi_failure_reason());

    glGenTextures(1, &id_);
    glBindTexture(GL_TEXTURE_2D, id_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(GL_RGBA8), width_, height_, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, pixels);
    stbi_image_free(pixels);

    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, static_cast<GLint>(GL_REPEAT));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, static_cast<GLint>(GL_REPEAT));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, static_cast<GLint>(GL_LINEAR_MIPMAP_LINEAR));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, static_cast<GLint>(GL_LINEAR));
}

Texture2D::~Texture2D() { release(); }

Texture2D::Texture2D(Texture2D&& other) noexcept
    : id_(std::exchange(other.id_, 0)), width_(other.width_), height_(other.height_) {}

Texture2D& Texture2D::operator=(Texture2D&& other) noexcept
{
    if (this != &other) {
        release();
        id_ = std::exchange(other.id_, 0);
        width_ = other.width_;
        height_ = other.height_;
    }
    return *this;
}

void Texture2D::release()
{
    if (id_) glDeleteTextures(1, &id_);
    id_ = 0;
}

void Texture2D::bind(unsigned unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, id_);
}

// --- GpuMesh -------------------------------------------------------------------

GpuMesh::~GpuMesh() { release(); }

GpuMesh::GpuMesh(GpuMesh&& other) noexcept
    : vao_(std::exchange(other.vao_, 0)), vbo_(std::exchange(other.vbo_, 0)),
      ebo_(std::exchange(other.ebo_, 0)), vertexCount_(other.vertexCount_),
      indexCount_(other.indexCount_) {}

GpuMesh& GpuMesh::operator=(GpuMesh&& other) noexcept
{
    if (this != &other) {
        release();
        vao_ = std::exchange(other.vao_, 0);
        vbo_ = std::exchange(other.vbo_, 0);
        ebo_ = std::exchange(other.ebo_, 0);
        vertexCount_ = other.vertexCount_;
        indexCount_ = other.indexCount_;
    }
    return *this;
}

void GpuMesh::release()
{
    if (ebo_) glDeleteBuffers(1, &ebo_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
    vao_ = vbo_ = ebo_ = 0;
    vertexCount_ = indexCount_ = 0;
}

void GpuMesh::upload(const std::vector<Vertex>& vertices, const std::vector<std::uint32_t>& indices)
{
    if (!vao_) {
        glGenVertexArrays(1, &vao_);
        glGenBuffers(1, &vbo_);
        glGenBuffers(1, &ebo_);
    }
    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                 vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(indices.size() * sizeof(std::uint32_t)), indices.data(),
                 GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, x)));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, u)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
    vertexCount_ = static_cast<int>(vertices.size());
    indexCount_ = static_cast<int>(indices.size());
}

void GpuMesh::draw(GLenum mode) const
{
    if (!vao_) return;
    glBindVertexArray(vao_);
    if (indexCount_ > 0)
        glDrawElements(mode, indexCount_, GL_UNSIGNED_INT, nullptr);
    else
        glDrawArrays(mode, 0, vertexCount_);
    glBindVertexArray(0);
}

void GpuMesh::drawRange(GLenum mode, int first, int count) const
{
    if (!vao_ || count <= 0) return;
    glBindVertexArray(vao_);
    glDrawArrays(mode, first, count);
    glBindVertexArray(0);
}
