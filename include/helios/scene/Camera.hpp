#pragma once
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

namespace helios {

class Input;

// A yaw/pitch free-fly camera. View is glm::lookAt(position, position+front, up);
// projection is glm::perspective with an adjustable FOV (scroll-to-zoom).
// docs/05 (Camera): FR-11, FR-27, FR-28.
class Camera {
public:
    Camera() { updateVectors(); } // derive front_/up_ from the initial yaw/pitch

    glm::mat4 GetViewMatrix() const;
    glm::mat4 GetProjectionMatrix(float aspect) const;

    void ProcessKeyboard(Input& input, float dt);       // WASD/QE (FR-27)
    void ProcessMouse(glm::vec2 delta);                 // yaw/pitch
    void ProcessScroll(float dy);                       // FOV zoom (FR-28)

    // Rotate the view by an explicit yaw/pitch in degrees. Shared by mouse-look and
    // the arrow-key / on-screen look controls so every input path behaves identically.
    void look(float dYawDeg, float dPitchDeg);

    glm::vec3 position() const { return position_; }
    void setPosition(const glm::vec3& p) { position_ = p; }

    // Apply an initial pose from scene.json → camera (FR-30); recomputes vectors.
    void configure(const glm::vec3& pos, float yawDeg, float pitchDeg, float fovDeg);

    // Place the camera at `eye` and aim it at `target`, deriving yaw/pitch from the
    // resulting direction. Used by the camera presets and the follow-cam (FR-30).
    void lookAtTarget(const glm::vec3& eye, const glm::vec3& target);

    // Beginner "Easy Controls": orbit the camera on a sphere of `distance` around
    // `target`, at the given azimuth/elevation, always looking at the target. This
    // powers the on-screen arrow-pad + zoom buttons so non-technical users can study
    // any body without touching the keyboard/mouse (FR-27/28/30).
    void orbitAroundTarget(const glm::vec3& target, float azimuthDeg, float elevationDeg,
                           float distance);

    // Free-fly nudge for the on-screen move buttons: shift the camera by a delta
    // expressed in its own basis (x=right, y=up, z=forward), in scene units.
    void moveLocal(const glm::vec3& localDelta);

    // Directly set the field of view (degrees); used by the on-screen zoom buttons.
    void setFov(float fovDeg);

    float fov() const { return fovY_; }
    float moveSpeed = 30.0f; // scene units/sec (FR-27); boosted with Shift

private:
    void updateVectors();

    glm::vec3 position_{0.0f, 8.0f, 28.0f};
    glm::vec3 front_{0.0f, 0.0f, -1.0f};
    glm::vec3 up_{0.0f, 1.0f, 0.0f};
    glm::vec3 worldUp_{0.0f, 1.0f, 0.0f};

    float yaw_ = -90.0f;   // looking down -Z
    float pitch_ = -15.0f; // slightly downward at the origin
    float fovY_ = 45.0f;   // degrees (FR-11)
    float near_ = 0.1f;
    float far_ = 10000.0f;
    float mouseSensitivity_ = 0.1f;
};

} // namespace helios
