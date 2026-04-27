#pragma once

namespace helios {

// Wall-clock based frame timing. tick() returns deltaTime in seconds and is the
// single source of frame-rate-independent animation (FR-21).
class Clock {
public:
    Clock();

    // Advances the clock; returns seconds since the previous tick().
    float tick();

    float deltaTime() const { return dt_; }
    float fps() const { return smoothedFps_; }
    double now() const; // seconds since GLFW init

private:
    double last_ = 0.0;
    float dt_ = 0.0f;
    float smoothedFps_ = 0.0f;
};

} // namespace helios
