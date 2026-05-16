#pragma once
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

namespace helios {

// Owns global OpenGL render state and the per-frame setup.
// M0 scope: clear color+depth, enable depth test (FR-31/FR-32), MSAA (FR-33).
// Later milestones add the draw passes (Doc 03 §5, Doc 04 §8).
class Renderer {
public:
    // One-time GL state + debug output (Debug builds).
    void init();

    // Per-frame: set viewport to the framebuffer, clear color+depth, depth test on.
    void beginFrame(glm::ivec2 framebufferSize);

    glm::vec3 clearColor{0.0f, 0.0f, 0.0f}; // the void
    bool depthTest = true;
    bool msaa = true;
};

} // namespace helios
