#pragma once
#include "helios/scene/Material.hpp"

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <string>

namespace helios {

class Mesh;

// Circular-orbit parameters in *scene units / radians*. The loader derives these
// from real planetary data via the Doc 06 §3 formulas. FR-22/26.
struct OrbitParams {
    float radius = 0.0f;       // distance from parent (su); 0 = no orbit (the Sun)
    float angularSpeed = 0.0f; // rad/s at timeScale 1
    float inclinationRad = 0.0f;
    float phaseRad = 0.0f; // starting angle so bodies don't all line up
};

// Axial spin. `spinSpeed` sign carries prograde/retrograde (Venus/Uranus). FR-23.
struct SpinParams {
    float axialTiltRad = 0.0f;
    float spinSpeed = 0.0f; // rad/s
};

// A renderable body. Holds its parameters + per-frame angle state. The matrices
// are split so children inherit only the orbital *frame* (position), never the
// parent's spin or scale — which keeps a moon orbiting the planet's centre at a
// true scene-unit distance (Doc 06 §4).
class CelestialBody {
public:
    std::string name;
    const Mesh* mesh = nullptr;
    Material material;
    float renderRadius = 1.0f;
    bool emissive = false;
    bool doubleSided = false; // loaded models render with culling off (open meshes)
    float emissiveStrength = 1.6f; // sun.frag uEmissiveStrength (emissive bodies)

    OrbitParams orbit;
    SpinParams spin;

    // Optional planetary ring (Saturn). When `ringMesh` is set it is drawn as a
    // textured, transparent annulus in the body's tilted equatorial plane (FR-07).
    const Mesh* ringMesh = nullptr;
    const Texture* ringTexture = nullptr;
    bool hasRing() const { return ringMesh != nullptr; }

    float orbitAngle = 0.0f;
    float spinAngle = 0.0f;

    // Advance orbital + spin angles (simDt already includes time-scale/pause).
    void update(float simDt);

    glm::vec3 orbitPosition() const;   // local position on the orbit (parent space)
    glm::mat4 orbitFrame() const;      // T(orbitPosition) — inherited by children
    glm::mat4 selfTransform() const;   // Rz(tilt)·Ry(spin)·S(radius) — render only
};

} // namespace helios
