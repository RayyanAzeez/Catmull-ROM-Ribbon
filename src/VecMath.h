// Small vector/matrix helpers. The program is planar (the input is x,y), so a
// 2D vector and an orthographic projection are all the maths it needs.
#pragma once

#include <array>
#include <cmath>

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    constexpr Vec2() = default;
    constexpr Vec2(float x_, float y_) : x(x_), y(y_) {}
};

inline Vec2 operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }
inline Vec2 operator*(Vec2 v, float s) { return {v.x * s, v.y * s}; }
inline Vec2 operator*(float s, Vec2 v) { return {v.x * s, v.y * s}; }
inline Vec2 operator/(Vec2 v, float s) { return {v.x / s, v.y / s}; }
inline Vec2& operator+=(Vec2& a, Vec2 b) { a.x += b.x; a.y += b.y; return a; }

inline float dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
inline float length(Vec2 v) { return std::sqrt(dot(v, v)); }
inline float distance(Vec2 a, Vec2 b) { return length(b - a); }

inline Vec2 normalize(Vec2 v)
{
    const float len = length(v);
    return len > 1e-12f ? v / len : Vec2{};
}

// Rotates 90 degrees counter-clockwise: for a direction of travel this points
// to the left-hand side.
inline Vec2 perpendicular(Vec2 v) { return {-v.y, v.x}; }

inline Vec2 componentMin(Vec2 a, Vec2 b) { return {std::fmin(a.x, b.x), std::fmin(a.y, b.y)}; }
inline Vec2 componentMax(Vec2 a, Vec2 b) { return {std::fmax(a.x, b.x), std::fmax(a.y, b.y)}; }

// Column-major 4x4 matrix, laid out the way glUniformMatrix4fv expects.
struct Mat4 {
    std::array<float, 16> m{};

    static Mat4 orthographic(float left, float right, float bottom, float top, float zNear,
                             float zFar)
    {
        Mat4 r;
        r.m[0]  = 2.0f / (right - left);
        r.m[5]  = 2.0f / (top - bottom);
        r.m[10] = -2.0f / (zFar - zNear);
        r.m[12] = -(right + left) / (right - left);
        r.m[13] = -(top + bottom) / (top - bottom);
        r.m[14] = -(zFar + zNear) / (zFar - zNear);
        r.m[15] = 1.0f;
        return r;
    }

    const float* data() const { return m.data(); }
};
