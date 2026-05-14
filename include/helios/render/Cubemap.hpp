#pragma once
#include <array>
#include <filesystem>

#include <glm/vec2.hpp>

namespace helios {

// A GL_TEXTURE_CUBE_MAP, sampled by the skybox program as the starfield
// background (FR-05). Faces are uploaded in GL order: +X, -X, +Y, -Y, +Z, -Z.
// Like Texture, this is move-only and owns its GL handle. When real face images
// are absent it falls back to a generated starfield so the scene always has a
// backdrop (mirrors the procedural-texture policy used elsewhere).
class Cubemap {
public:
    Cubemap() = default;
    ~Cubemap();

    Cubemap(const Cubemap&) = delete;
    Cubemap& operator=(const Cubemap&) = delete;
    Cubemap(Cubemap&& other) noexcept;
    Cubemap& operator=(Cubemap&& other) noexcept;

    // Load six face images (order +X,-X,+Y,-Y,+Z,-Z). If any face is missing or
    // unreadable, returns std::nullopt-style empty (valid()==false); the caller
    // then falls back to proceduralStarfield().
    static Cubemap load(const std::array<std::filesystem::path, 6>& faces, bool srgb = true);

    // Procedural deep-space backdrop: near-black with a faint nebula tint and
    // scattered stars. `face` is the per-face edge length in texels.
    static Cubemap proceduralStarfield(int face = 1024);

    void bind(unsigned int unit) const;
    bool valid() const { return id_ != 0; }
    unsigned int id() const { return id_; }

private:
    void release();

    unsigned int id_ = 0;
};

} // namespace helios
