#pragma once

#include "VecMath.h"

#include <algorithm>

// Top-down orthographic camera with pan and zoom-towards-cursor.
// Screen coordinates are window pixels with the origin at the top-left.
class Camera2D {
public:
    void setViewport(int widthPx, int heightPx)
    {
        width_ = std::max(1, widthPx);
        height_ = std::max(1, heightPx);
    }

    // Frames the box [min, max] with `margin` (fraction) of empty space.
    void fit(Vec2 min, Vec2 max, float margin = 0.08f)
    {
        center_ = (min + max) * 0.5f;
        const float halfW = (max.x - min.x) * 0.5f;
        const float halfH = (max.y - min.y) * 0.5f;
        halfHeight_ = std::max({halfH, halfW / aspect(), 1e-3f}) * (1.0f + margin);
    }

    Mat4 viewProjection() const
    {
        const float halfW = halfHeight_ * aspect();
        return Mat4::orthographic(center_.x - halfW, center_.x + halfW, center_.y - halfHeight_,
                                  center_.y + halfHeight_, -1.0f, 1.0f);
    }

    Vec2 screenToWorld(double sx, double sy) const
    {
        const float ndcX = static_cast<float>(2.0 * sx / width_ - 1.0);
        const float ndcY = static_cast<float>(1.0 - 2.0 * sy / height_);
        return center_ + Vec2{ndcX * halfHeight_ * aspect(), ndcY * halfHeight_};
    }

    void panPixels(double dx, double dy)
    {
        const float worldPerPixel = 2.0f * halfHeight_ / static_cast<float>(height_);
        center_ += Vec2{-static_cast<float>(dx) * worldPerPixel, static_cast<float>(dy) * worldPerPixel};
    }

    // factor < 1 zooms in. The world point under the cursor stays put.
    void zoomAt(double sx, double sy, float factor)
    {
        const Vec2 before = screenToWorld(sx, sy);
        halfHeight_ = std::clamp(halfHeight_ * factor, 1e-4f, 1e6f);
        const Vec2 after = screenToWorld(sx, sy);
        center_ += before - after;
    }

private:
    float aspect() const { return static_cast<float>(width_) / static_cast<float>(height_); }

    Vec2 center_{};
    float halfHeight_ = 1.0f;
    int width_ = 1;
    int height_ = 1;
};
