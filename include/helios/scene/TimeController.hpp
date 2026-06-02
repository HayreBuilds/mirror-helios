#pragma once
#include <algorithm>

namespace helios {

// Converts real frame `dt` into simulation `dt`: scaled, or zero when paused.
// Reset is handled by the Scene (zeroing body angles). FR-21/25.
struct TimeController {
    float timeScale = 1.0f; // 0.1×…1000× via ImGui
    bool paused = false;
    double simTime = 0.0; // accumulated simulated seconds

    float apply(float dt) {
        const float simDt = paused ? 0.0f : dt * timeScale;
        simTime += simDt;
        return simDt;
    }

    void clampScale(float lo = 0.0f, float hi = 1000.0f) {
        timeScale = std::clamp(timeScale, lo, hi);
    }
};

} // namespace helios
