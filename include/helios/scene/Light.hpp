#pragma once
#include <glm/vec3.hpp>

namespace helios {

// Distance falloff terms for a point light: 1/(c + l·d + q·d²). FR-17.
struct Attenuation {
    float constant = 1.0f;
    float linear = 0.007f;
    float quadratic = 0.0002f;
};

// The single point light: the Sun at the world origin (FR-14). `color` is the
// raw hue; `intensity` scales it, so the shader receives color*intensity.
struct PointLight {
    glm::vec3 position{0.0f};
    glm::vec3 color{1.0f, 0.97f, 0.92f};
    float intensity = 1.6f;
    Attenuation attenuation{};

    glm::vec3 radiance() const { return color * intensity; }
};

} // namespace helios
