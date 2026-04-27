#include "helios/platform/Clock.hpp"

#include <GLFW/glfw3.h>

namespace helios {

Clock::Clock() : last_(glfwGetTime()) {}

double Clock::now() const { return glfwGetTime(); }

float Clock::tick() {
    const double t = glfwGetTime();
    dt_ = static_cast<float>(t - last_);
    last_ = t;

    // Clamp pathological spikes (e.g. after a breakpoint or window drag) so a
    // single huge frame never teleports the simulation.
    if (dt_ > 0.1f) dt_ = 0.1f;

    // Exponential moving average for a readable FPS number.
    const float inst = dt_ > 0.0f ? 1.0f / dt_ : 0.0f;
    smoothedFps_ = smoothedFps_ == 0.0f ? inst : smoothedFps_ * 0.9f + inst * 0.1f;
    return dt_;
}

} // namespace helios
