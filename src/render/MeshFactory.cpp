#include "helios/render/MeshFactory.hpp"

#include <cmath>

namespace helios::MeshFactory {
namespace {
constexpr float kPi = 3.14159265358979323846f;
} // namespace

// Classic latitude/longitude tessellation. Stacks run pole-to-pole (latitude),
// sectors run around the equator (longitude). Each grid cell becomes two
// triangles; the seam vertices are duplicated so UVs wrap cleanly.
Mesh makeUVSphere(float radius, int sectors, int stacks) {
    if (sectors < 3) sectors = 3;
    if (stacks < 2) stacks = 2;

    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    vertices.reserve(static_cast<std::size_t>((sectors + 1) * (stacks + 1)));
    indices.reserve(static_cast<std::size_t>(sectors * stacks * 6));

    const float sectorStep = 2.0f * kPi / static_cast<float>(sectors);
    const float stackStep = kPi / static_cast<float>(stacks);

    for (int i = 0; i <= stacks; ++i) {
        const float stackAngle = kPi / 2.0f - static_cast<float>(i) * stackStep; // +pi/2 -> -pi/2
        const float xy = std::cos(stackAngle);
        const float z = std::sin(stackAngle);

        for (int j = 0; j <= sectors; ++j) {
            const float sectorAngle = static_cast<float>(j) * sectorStep;

            Vertex v;
            const glm::vec3 unit{xy * std::cos(sectorAngle), z, xy * std::sin(sectorAngle)};
            v.position = unit * radius;
            v.normal = unit; // unit sphere normal
            v.uv = glm::vec2(static_cast<float>(j) / static_cast<float>(sectors),
                             static_cast<float>(i) / static_cast<float>(stacks));
            vertices.push_back(v);
        }
    }

    // Two triangles per quad, except the pole rows which have one. Winding is
    // CCW as seen from *outside* the sphere, so the default GL_CCW front face +
    // back-face culling keeps the outward surface (verified against the radial
    // normal at the equator).
    for (int i = 0; i < stacks; ++i) {
        std::uint32_t k1 = static_cast<std::uint32_t>(i * (sectors + 1));
        std::uint32_t k2 = k1 + static_cast<std::uint32_t>(sectors + 1);
        for (int j = 0; j < sectors; ++j, ++k1, ++k2) {
            if (i != 0) {
                indices.push_back(k1);
                indices.push_back(k1 + 1);
                indices.push_back(k2);
            }
            if (i != (stacks - 1)) {
                indices.push_back(k1 + 1);
                indices.push_back(k2 + 1);
                indices.push_back(k2);
            }
        }
    }

    return Mesh(std::move(vertices), std::move(indices));
}

Mesh makeOrbitRing(float radius, int segments) {
    if (segments < 3) segments = 3;

    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    vertices.reserve(static_cast<std::size_t>(segments));
    indices.reserve(static_cast<std::size_t>(segments));

    for (int i = 0; i < segments; ++i) {
        const float a = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(segments);
        Vertex v;
        v.position = glm::vec3(radius * std::cos(a), 0.0f, radius * std::sin(a));
        v.normal = glm::vec3(0.0f, 1.0f, 0.0f);
        v.uv = glm::vec2(static_cast<float>(i) / static_cast<float>(segments), 0.0f);
        vertices.push_back(v);
        indices.push_back(static_cast<std::uint32_t>(i));
    }

    return Mesh(std::move(vertices), std::move(indices), Mesh::LineLoop);
}

Mesh makeSkyboxCube() {
    // 8 corners of the unit cube; positions are all that the skybox shader reads.
    const glm::vec3 c[8] = {
        {-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
        {-1, -1, 1},  {1, -1, 1},  {1, 1, 1},  {-1, 1, 1},
    };
    // 12 triangles (6 faces). Winding is irrelevant: drawn with GL_CULL_FACE off.
    const int idx[36] = {
        0, 1, 2, 2, 3, 0, // back
        4, 5, 6, 6, 7, 4, // front
        0, 4, 7, 7, 3, 0, // left
        1, 5, 6, 6, 2, 1, // right
        3, 2, 6, 6, 7, 3, // top
        0, 1, 5, 5, 4, 0, // bottom
    };

    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    vertices.reserve(36);
    indices.reserve(36);
    for (int i = 0; i < 36; ++i) {
        Vertex v;
        v.position = c[idx[i]];
        vertices.push_back(v);
        indices.push_back(static_cast<std::uint32_t>(i));
    }
    return Mesh(std::move(vertices), std::move(indices));
}

Mesh makeRingAnnulus(float inner, float outer, int segments) {
    if (segments < 3) segments = 3;
    if (inner < 0.0f) inner = 0.0f;
    if (outer <= inner) outer = inner + 1.0f;

    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    vertices.reserve(static_cast<std::size_t>((segments + 1) * 2));
    indices.reserve(static_cast<std::size_t>(segments * 6));

    const glm::vec3 up{0.0f, 1.0f, 0.0f};
    for (int i = 0; i <= segments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        const float a = 2.0f * kPi * t;
        const float ca = std::cos(a), sa = std::sin(a);

        Vertex vi; // inner edge (uv.x = 0)
        vi.position = glm::vec3(inner * ca, 0.0f, inner * sa);
        vi.normal = up;
        vi.uv = glm::vec2(0.0f, t);
        vertices.push_back(vi);

        Vertex vo; // outer edge (uv.x = 1)
        vo.position = glm::vec3(outer * ca, 0.0f, outer * sa);
        vo.normal = up;
        vo.uv = glm::vec2(1.0f, t);
        vertices.push_back(vo);
    }
    for (int i = 0; i < segments; ++i) {
        const std::uint32_t in0 = static_cast<std::uint32_t>(i * 2);
        const std::uint32_t out0 = in0 + 1;
        const std::uint32_t in1 = in0 + 2;
        const std::uint32_t out1 = in0 + 3;
        indices.push_back(in0);
        indices.push_back(out0);
        indices.push_back(out1);
        indices.push_back(in0);
        indices.push_back(out1);
        indices.push_back(in1);
    }
    return Mesh(std::move(vertices), std::move(indices));
}

} // namespace helios::MeshFactory
