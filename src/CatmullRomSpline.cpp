#include "CatmullRomSpline.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

CatmullRomSpline::CatmullRomSpline(std::vector<Vec2> controlPoints, float alpha)
    : points_(std::move(controlPoints)), alpha_(alpha)
{
    if (points_.size() < 2) throw std::invalid_argument("a spline needs at least two points");
    if (!(alpha_ >= 0.0f && alpha_ <= 1.0f)) throw std::invalid_argument("alpha must be in [0, 1]");
}

Vec2 CatmullRomSpline::pointAt(long index) const
{
    const long n = static_cast<long>(points_.size());
    if (index < 0) return 2.0f * points_[0] - points_[1];
    if (index >= n) return 2.0f * points_[n - 1] - points_[n - 2];
    return points_[static_cast<std::size_t>(index)];
}

CatmullRomSpline::SpanFrame CatmullRomSpline::frame(std::size_t span) const
{
    SpanFrame f{};
    const long i = static_cast<long>(span);
    for (int k = 0; k < 4; ++k) f.p[k] = pointAt(i - 1 + k);

    // Knot spacing: t[k+1] = t[k] + |P[k+1] - P[k]|^alpha. The small floor
    // keeps the divisions below safe if two points coincide.
    f.t[0] = 0.0f;
    for (int k = 0; k < 3; ++k) {
        const float step = std::pow(distance(f.p[k], f.p[k + 1]), alpha_);
        f.t[k + 1] = f.t[k] + std::max(step, 1e-6f);
    }
    return f;
}

void CatmullRomSpline::evaluateWithDerivative(std::size_t span, float u, Vec2& position,
                                              Vec2& derivative) const
{
    const SpanFrame f = frame(span);
    const float* t = f.t;
    const Vec2* p = f.p;
    const float tt = t[1] + (t[2] - t[1]) * u;

    // Linear blend between a (at ta) and b (at tb), plus its derivative given
    // the derivatives of a and b.
    auto blend = [tt](Vec2 a, Vec2 da, float ta, Vec2 b, Vec2 db, float tb, Vec2& value, Vec2& d) {
        const float span = tb - ta;
        const float wa = (tb - tt) / span;
        const float wb = (tt - ta) / span;
        value = wa * a + wb * b;
        d = (b - a) / span + wa * da + wb * db;
    };

    const Vec2 zero{};
    Vec2 a1, a2, a3, da1, da2, da3;
    blend(p[0], zero, t[0], p[1], zero, t[1], a1, da1);
    blend(p[1], zero, t[1], p[2], zero, t[2], a2, da2);
    blend(p[2], zero, t[2], p[3], zero, t[3], a3, da3);

    Vec2 b1, b2, db1, db2;
    blend(a1, da1, t[0], a2, da2, t[2], b1, db1);
    blend(a2, da2, t[1], a3, da3, t[3], b2, db2);

    blend(b1, db1, t[1], b2, db2, t[2], position, derivative);
}

Vec2 CatmullRomSpline::evaluate(std::size_t span, float u) const
{
    Vec2 position, derivative;
    evaluateWithDerivative(span, u, position, derivative);
    return position;
}

Vec2 CatmullRomSpline::tangent(std::size_t span, float u) const
{
    Vec2 position, derivative;
    evaluateWithDerivative(span, u, position, derivative);
    Vec2 dir = normalize(derivative);
    if (length(dir) == 0.0f) // degenerate: fall back to the chord direction
        dir = normalize(points_[span + 1] - points_[span]);
    return dir;
}

std::vector<SplineSample> CatmullRomSpline::sample(int subdivisionsPerSpan) const
{
    const int steps = std::max(1, subdivisionsPerSpan);
    std::vector<SplineSample> samples;
    samples.reserve(spanCount() * static_cast<std::size_t>(steps) + 1);

    float travelled = 0.0f;
    auto push = [&](std::size_t span, float u) {
        const Vec2 pos = evaluate(span, u);
        if (!samples.empty()) travelled += distance(samples.back().position, pos);
        samples.push_back({pos, tangent(span, u), travelled});
    };

    for (std::size_t span = 0; span < spanCount(); ++span)
        for (int k = 0; k < steps; ++k) push(span, static_cast<float>(k) / steps);
    push(spanCount() - 1, 1.0f);
    return samples;
}
