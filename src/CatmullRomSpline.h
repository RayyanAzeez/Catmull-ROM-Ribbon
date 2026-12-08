#pragma once

#include "VecMath.h"

#include <cstddef>
#include <vector>

struct SplineSample {
    Vec2  position;
    Vec2  tangent;  // unit direction of travel
    float distance; // arc length from the start of the curve, along the samples
};

// Catmull-Rom spline that passes through every control point.
//
// Each span P[i] -> P[i+1] is shaped by its neighbours P[i-1] and P[i+2]. The
// first and last spans have no outer neighbour, so a "ghost" point is made by
// reflecting the second (or second-to-last) point through the end point. That
// way the curve still starts and ends exactly on the first and last points.
//
// alpha selects the knot spacing:
//   0.0 uniform     - classic form; can overshoot or loop when points are
//                     unevenly spaced
//   0.5 centripetal - default; never forms cusps or self-intersections inside
//                     a span (Yuksel et al. 2011)
//   1.0 chordal     - looser curve that follows long spans more closely
class CatmullRomSpline {
public:
    static constexpr float kUniform     = 0.0f;
    static constexpr float kCentripetal = 0.5f;
    static constexpr float kChordal     = 1.0f;

    explicit CatmullRomSpline(std::vector<Vec2> controlPoints, float alpha = kCentripetal);

    std::size_t spanCount() const { return points_.size() - 1; }
    const std::vector<Vec2>& controlPoints() const { return points_; }
    float alpha() const { return alpha_; }

    // Position on span `span` at local parameter u in [0, 1].
    Vec2 evaluate(std::size_t span, float u) const;
    // Unit tangent (direction of travel) at the same place.
    Vec2 tangent(std::size_t span, float u) const;

    // Samples every span at `subdivisionsPerSpan` evenly spaced parameter
    // values, plus the final end point. Control points are always included.
    std::vector<SplineSample> sample(int subdivisionsPerSpan) const;

private:
    struct SpanFrame {
        Vec2  p[4];
        float t[4];
    };

    // Control point with ghost points at index -1 and n.
    Vec2 pointAt(long index) const;
    SpanFrame frame(std::size_t span) const;
    // Barry-Goldman pyramid: evaluates position and its derivative d/dt.
    void evaluateWithDerivative(std::size_t span, float u, Vec2& position, Vec2& derivative) const;

    std::vector<Vec2> points_;
    float alpha_;
};
