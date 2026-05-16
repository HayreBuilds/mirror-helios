#include "helios/render/ResourceCache.hpp"
#include "helios/render/MeshFactory.hpp"

namespace helios {

const Texture* ResourceCache::texture(const std::string& key,
                                      const std::function<Texture()>& make) {
    auto it = textures_.find(key);
    if (it == textures_.end())
        it = textures_.emplace(key, make()).first;
    return &it->second;
}

const Mesh* ResourceCache::unitSphere() {
    if (!sphere_) {
        // Low-detail halves the tessellation (still round enough at default zoom).
        const int sectors = lowDetail_ ? 48 : 96;
        const int stacks = lowDetail_ ? 32 : 64;
        sphere_.emplace(MeshFactory::makeUVSphere(1.0f, sectors, stacks));
    }
    return &*sphere_;
}

const Mesh* ResourceCache::orbitRing() {
    if (!ring_) ring_.emplace(MeshFactory::makeOrbitRing(1.0f, 256));
    return &*ring_;
}

const Mesh* ResourceCache::skyboxCube() {
    if (!skybox_) skybox_.emplace(MeshFactory::makeSkyboxCube());
    return &*skybox_;
}

const Mesh* ResourceCache::mesh(const std::string& key, const std::function<Mesh()>& make) {
    auto it = meshes_.find(key);
    if (it == meshes_.end())
        it = meshes_.emplace(key, make()).first;
    return &it->second;
}

} // namespace helios
