#pragma once
#include "helios/render/Mesh.hpp"
#include "helios/render/Texture.hpp"

#include <functional>
#include <optional>
#include <string>
#include <unordered_map>

namespace helios {

// Owns GPU resources shared across the scene so identical assets are uploaded
// once (FR-13 dedup). Bodies hold non-owning pointers into here; the cache must
// outlive the Scene. Requires a live GL context (construct after Renderer::init).
class ResourceCache {
public:
    // Switches to the low-detail asset path (NFR-06, `--low`): coarser sphere
    // tessellation and smaller procedural textures for weak GPUs. Must be called
    // before unitSphere()/procedural textures are first requested.
    void setLowDetail(bool low) { lowDetail_ = low; }
    bool lowDetail() const { return lowDetail_; }
    int proceduralTexWidth() const { return lowDetail_ ? 512 : 1024; }
    int proceduralTexHeight() const { return lowDetail_ ? 256 : 512; }

    // Returns a cached texture for `key`, creating it via `make` on first request
    // and reusing it thereafter. `key` is typically the asset path, or a synthetic
    // tag like "proc:Mars" for procedural fallbacks.
    const Texture* texture(const std::string& key, const std::function<Texture()>& make);

    // The shared unit sphere every body is drawn with (scaled per body). Built
    // once on first call. High tessellation so planets look round (G4, FR-09).
    const Mesh* unitSphere();

    // A LINE_LOOP ring of unit radius on the ecliptic, scaled per orbit when drawn.
    const Mesh* orbitRing();

    // The unit cube the skybox is drawn with (built once on first call). FR-05.
    const Mesh* skyboxCube();

    // A general keyed mesh, built via `make` on first request and reused after
    // (e.g. Saturn's ring annulus, or a loaded OBJ model). Mirrors texture().
    const Mesh* mesh(const std::string& key, const std::function<Mesh()>& make);

private:
    std::unordered_map<std::string, Texture> textures_;
    std::unordered_map<std::string, Mesh> meshes_;
    std::optional<Mesh> sphere_;
    std::optional<Mesh> ring_;
    std::optional<Mesh> skybox_;
    bool lowDetail_ = false;
};

} // namespace helios
