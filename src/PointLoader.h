#pragma once

#include "VecMath.h"

#include <stdexcept>
#include <string>
#include <vector>

class PointFileError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Reads control points from a text file, one point per line.
//
// Accepted per line: "x,y", "x y", "x;y" or a tab-separated pair. A third
// value (z) is accepted and ignored, since the geometry is built in the plane.
// Blank lines and anything after '#' or "//" are ignored.
// Consecutive duplicate points are dropped (they would create a zero-length
// span). Throws PointFileError with the line number on malformed input, or if
// fewer than two distinct points remain.
std::vector<Vec2> loadControlPoints(const std::string& path);
