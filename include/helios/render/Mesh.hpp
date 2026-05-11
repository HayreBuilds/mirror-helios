#pragma once
#include <cstdint>
#include <vector>

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

namespace helios {

// One interleaved vertex: position / normal / texcoord. Attribute layout is the
// contract shared with every shader (location 0/1/2). See docs/05 (Mesh), FR-09.
struct Vertex {
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f};
    glm::vec2 uv{0.0f};
};

// Owns a VAO/VBO/EBO and issues the draw call. Move-only: the GL object handles
// are a unique resource and must not be double-freed.
class Mesh {
public:
    // GL primitive type literals (avoid pulling <glad/gl.h> into the header).
    enum Primitive : unsigned int {
        Triangles = 0x0004, // GL_TRIANGLES
        Lines = 0x0001,     // GL_LINES
        LineLoop = 0x0002,  // GL_LINE_LOOP
    };

    Mesh(std::vector<Vertex> vertices, std::vector<std::uint32_t> indices,
         unsigned int primitive = Triangles);
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void draw() const;                                // glDrawElements (FR-09)
    void drawInstanced(int instanceCount) const;      // asteroid belt (FR-08 stretch)

    int indexCount() const { return indexCount_; }

private:
    void setupMesh(const std::vector<Vertex>& vertices,
                   const std::vector<std::uint32_t>& indices);
    void release();

    unsigned int vao_ = 0;
    unsigned int vbo_ = 0;
    unsigned int ebo_ = 0;
    int indexCount_ = 0;
    unsigned int primitive_ = Triangles;
};

} // namespace helios
