#include "RibbonMesh.h"

#include <fstream>
#include <limits>
#include <stdexcept>

namespace {

// Holds an edge vertex in place while the edge would move against the
// direction of travel (the inside of a bend tighter than the half width).
void removeEdgeFolds(std::vector<Vec2>& edge, const std::vector<SplineSample>& samples)
{
    Vec2 held = edge[0];
    for (std::size_t i = 1; i < edge.size(); ++i) {
        if (dot(edge[i] - held, samples[i].tangent) <= 0.0f)
            edge[i] = held;
        else
            held = edge[i];
    }
}

} // namespace

MeshData RibbonBuilder::build(const std::vector<SplineSample>& samples, float width, bool trimFolds)
{
    if (samples.size() < 2) throw std::invalid_argument("need at least two samples");
    if (!(width > 0.0f)) throw std::invalid_argument("width must be positive");

    // Offset each sample sideways along the normal (tangent turned left).
    const float halfWidth = width * 0.5f;
    std::vector<Vec2> left(samples.size()), right(samples.size());
    for (std::size_t i = 0; i < samples.size(); ++i) {
        const Vec2 side = perpendicular(samples[i].tangent) * halfWidth;
        left[i] = samples[i].position + side;
        right[i] = samples[i].position - side;
    }
    if (trimFolds) {
        removeEdgeFolds(left, samples);
        removeEdgeFolds(right, samples);
    }

    MeshData mesh;
    mesh.vertices.reserve(samples.size() * 3);
    mesh.indices.reserve((samples.size() - 1) * 12);

    const float inf = std::numeric_limits<float>::infinity();
    mesh.boundsMin = {inf, inf};
    mesh.boundsMax = {-inf, -inf};

    for (std::size_t i = 0; i < samples.size(); ++i) {
        const Vec2 c = samples[i].position;
        const float v = samples[i].distance / width;

        mesh.vertices.push_back({left[i].x, left[i].y, 0.0f, 0.0f, v});
        mesh.vertices.push_back({c.x, c.y, 0.0f, 0.5f, v});
        mesh.vertices.push_back({right[i].x, right[i].y, 0.0f, 1.0f, v});

        mesh.boundsMin = componentMin(mesh.boundsMin, componentMin(left[i], right[i]));
        mesh.boundsMax = componentMax(mesh.boundsMax, componentMax(left[i], right[i]));
    }

    // Cross-section i owns vertices 3i (left), 3i+1 (centre), 3i+2 (right).
    // Triangles are wound counter-clockwise when seen from +z (from above).
    for (std::uint32_t i = 0; i + 1 < samples.size(); ++i) {
        const std::uint32_t l0 = 3 * i, c0 = l0 + 1, r0 = l0 + 2;
        const std::uint32_t l1 = l0 + 3, c1 = l0 + 4, r1 = l0 + 5;
        // left half, diagonal l0-c1
        mesh.indices.insert(mesh.indices.end(), {l0, c0, c1, l0, c1, l1});
        // right half, diagonal r0-c1
        mesh.indices.insert(mesh.indices.end(), {c0, r0, c1, r0, r1, c1});
    }
    return mesh;
}

void writeObj(const MeshData& mesh, const std::string& path, const std::string& textureName)
{
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write '" + path + "'");

    out << "# Catmull-Rom ribbon, " << mesh.vertices.size() << " vertices, "
        << mesh.indices.size() / 3 << " triangles\n";
    if (!textureName.empty()) out << "# texture: " << textureName << "\n";
    out << "o ribbon\n";
    for (const Vertex& v : mesh.vertices) out << "v " << v.x << ' ' << v.y << ' ' << v.z << '\n';
    for (const Vertex& v : mesh.vertices) out << "vt " << v.u << ' ' << v.v << '\n';
    out << "vn 0 0 1\n";
    for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
        out << 'f';
        for (std::size_t k = 0; k < 3; ++k) {
            const std::uint32_t idx = mesh.indices[i + k] + 1; // OBJ is 1-based
            out << ' ' << idx << '/' << idx << "/1";
        }
        out << '\n';
    }
}
