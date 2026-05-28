#pragma once
#include "helios/render/Shader.hpp"
#include "helios/render/Texture.hpp"

namespace helios {

// Surface parameters + the diffuse map (non-owning). apply() uploads the
// `material.*` uniforms and binds the diffuse texture to `unit`. The Sun sets
// emissive=true, which the planet program ignores (it uses the sun program).
// docs/05 (Material), FR-19.
struct Material {
    const Texture* diffuse = nullptr; // not owned
    float ambient = 0.05f;            // night-side floor (FR-16)
    float specularStrength = 0.3f;    // oceans/ice high, rock low (FR-19)
    float shininess = 32.0f;
    bool emissive = false; // true only for the Sun (FR-01)

    // Sets material.ambient/specularStrength/shininess and binds the diffuse map
    // to `unit`, pointing the sampler `uDiffuse` at it.
    void apply(const Shader& shader, int unit = 0) const;
};

} // namespace helios
