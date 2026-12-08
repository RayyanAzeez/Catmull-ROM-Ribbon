#pragma once

#include "CatmullRomSpline.h"
#include "VecMath.h"

#include <cstdint>
#include <string>
#include <vector>

struct Vertex {
    float x, y, z;
    float u, v;
};

struct MeshData {
    std::vector<Vertex>        vertices;
    std::vector<std::uint32_t> indices; // triangle list
    Vec2 boundsMin;
    Vec2 boundsMax;
};

// Extrudes a flat strip of constant width along sampled spline points.
//
// Each sample becomes a cross-section of three vertices, left edge, centre and
// right edge, offset along the curve's normal (the tangent turned 90 degrees).
// Neighbouring cross-sections are joined by two quads, each split into two
// triangles, which gives the wireframe pattern in the reference image.
//
// Texture coordinates: u runs across the strip (0 left, 0.5 centre, 1 right);
// v is the distance travelled divided by the width, so one copy of the texture
// covers a width x width square and the image is never stretched along the
// curve, whatever the spacing of the samples.
//
// Tight bends: where the curve turns more sharply than half the width, the
// inside edge would run backwards and the strip would fold over itself. With
// `trimFolds` on, an edge vertex that would move backwards is held at the last
// good position until the edge is moving forwards again, which cuts the inside
// corner off instead of overlapping it.
class RibbonBuilder {
public:
    static MeshData build(const std::vector<SplineSample>& samples, float width,
                          bool trimFolds = true);
};

// Writes the mesh as a Wavefront OBJ (positions, UVs, triangles), so it can be
// opened in Blender or any other modelling tool.
void writeObj(const MeshData& mesh, const std::string& path, const std::string& textureName);
