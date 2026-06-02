#pragma once
#include "helios/scene/Camera.hpp"
#include "helios/scene/CelestialBody.hpp"
#include "helios/scene/Light.hpp"

#include <glm/mat4x4.hpp>

#include <memory>
#include <string>
#include <vector>

namespace helios {

// A node in the scene graph: one body plus its orbital children (e.g. the Moon
// under Earth, FR-06). `worldFrame` is the body's *orbital* frame in world space
// (translation only — no spin or scale) so children inherit a clean centre to
// orbit around at a true scene-unit distance (Doc 06 §4).
struct SceneNode {
    CelestialBody body;
    std::vector<std::unique_ptr<SceneNode>> children;
    glm::mat4 worldFrame{1.0f};

    // The render matrix for this body: worldFrame · (tilt·spin·scale).
    glm::mat4 modelMatrix() const { return worldFrame * body.selfTransform(); }
    // The body's centre in world space (for the light, follow-cam, ring origin).
    glm::vec3 worldPosition() const { return glm::vec3(worldFrame[3]); }
};

// The §3 render-scale constants, parsed from scene.json → meta.scale. Kept so the
// loader and UI can show/tune how real values map to scene units.
struct ScaleConfig {
    float radiusK = 1.0f;
    float radiusExp = 0.4f;
    float sunRadiusCap = 12.0f;
    float orbitK = 30.0f;
    float orbitExp = 0.8f;
    float baseAngularRate = 0.2f;
    float baseSpinRate = 0.05f;
};

// Initial camera placement + projection params parsed from scene.json → camera.
struct CameraConfig {
    glm::vec3 position{0.0f, 40.0f, 120.0f};
    float yaw = -90.0f;
    float pitch = -15.0f;
    float fovY = 45.0f;
    float speed = 30.0f;
};

// The whole loaded world: the body tree, the single point light (Sun), the scale
// constants, and the camera start. Owns no GL resources directly — meshes and
// textures live in the ResourceCache and are referenced by the bodies.
class Scene {
public:
    std::string name = "Helios Scene";
    std::vector<std::unique_ptr<SceneNode>> roots; // normally just the Sun
    PointLight light;
    ScaleConfig scale;
    CameraConfig camera;
    std::vector<std::string> skyboxFaces; // meta.background.cubemap (6 paths) — FR-05

    // Advance every body's orbit + spin by simDt, then propagate world frames
    // top-down. After this, light.position tracks the emissive root (the Sun).
    void update(float simDt);

    // Zero all orbit/spin angles so the system snaps back to its phase offsets
    // (FR-25). Re-propagates frames so a paused reset is visible immediately.
    void reset();

    // Depth-first visit of every node with its already-propagated world frame.
    // `fn` receives (const SceneNode&). Call after update()/reset().
    template <class Fn>
    void forEach(Fn&& fn) const {
        for (const auto& root : roots) visit(*root, std::forward<Fn>(fn));
    }

    // Depth-first lookup of a node by body name (e.g. "Earth" for follow-cam).
    // Returns nullptr if absent. FR-30.
    const SceneNode* find(const std::string& name) const;

private:
    void updateNode(SceneNode& node, const glm::mat4& parentFrame, float simDt);
    void propagate(SceneNode& node, const glm::mat4& parentFrame);

    template <class Fn>
    static void visit(const SceneNode& node, Fn&& fn) {
        fn(node);
        for (const auto& child : node.children) visit(*child, std::forward<Fn>(fn));
    }
};

} // namespace helios
