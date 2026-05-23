#include "helios/scene/Camera.hpp"
#include "helios/platform/Input.hpp"

#include <GLFW/glfw3.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/trigonometric.hpp>

#include <algorithm>
#include <cmath>

namespace helios {

void Camera::updateVectors() {
    const float yawRad = glm::radians(yaw_);
    const float pitchRad = glm::radians(pitch_);
    glm::vec3 f;
    f.x = std::cos(yawRad) * std::cos(pitchRad);
    f.y = std::sin(pitchRad);
    f.z = std::sin(yawRad) * std::cos(pitchRad);
    front_ = glm::normalize(f);
    glm::vec3 right = glm::normalize(glm::cross(front_, worldUp_));
    up_ = glm::normalize(glm::cross(right, front_));
}

void Camera::configure(const glm::vec3& pos, float yawDeg, float pitchDeg, float fovDeg) {
    position_ = pos;
    yaw_ = yawDeg;
    pitch_ = std::clamp(pitchDeg, -89.0f, 89.0f);
    fovY_ = std::clamp(fovDeg, 1.0f, 90.0f);
    updateVectors();
}

void Camera::lookAtTarget(const glm::vec3& eye, const glm::vec3& target) {
    position_ = eye;
    glm::vec3 dir = target - eye;
    const float len = glm::length(dir);
    if (len > 1e-5f) {
        dir /= len;
        pitch_ = std::clamp(glm::degrees(std::asin(std::clamp(dir.y, -1.0f, 1.0f))), -89.0f, 89.0f);
        yaw_ = glm::degrees(std::atan2(dir.z, dir.x));
    }
    updateVectors();
}

void Camera::orbitAroundTarget(const glm::vec3& target, float azimuthDeg, float elevationDeg,
                               float distance) {
    // Spherical placement around the target: azimuth sweeps the horizon, elevation
    // lifts toward straight-down. Kept just shy of the poles to avoid a degenerate
    // look-up vector, and at a sane minimum distance so the body never clips.
    const float az = glm::radians(azimuthDeg);
    const float el = glm::radians(std::clamp(elevationDeg, -85.0f, 85.0f));
    const float d = std::max(distance, 0.05f);
    const glm::vec3 dir{std::cos(el) * std::cos(az), std::sin(el), std::cos(el) * std::sin(az)};
    lookAtTarget(target + dir * d, target);
}

void Camera::moveLocal(const glm::vec3& localDelta) {
    const glm::vec3 right = glm::normalize(glm::cross(front_, worldUp_));
    position_ += right * localDelta.x + worldUp_ * localDelta.y + front_ * localDelta.z;
}

void Camera::setFov(float fovDeg) {
    fovY_ = std::clamp(fovDeg, 1.0f, 90.0f);
}

glm::mat4 Camera::GetViewMatrix() const {
    return glm::lookAt(position_, position_ + front_, up_);
}

glm::mat4 Camera::GetProjectionMatrix(float aspect) const {
    if (aspect <= 0.0f) aspect = 1.0f;
    return glm::perspective(glm::radians(fovY_), aspect, near_, far_);
}

void Camera::ProcessKeyboard(Input& in, float dt) {
    float velocity = moveSpeed * dt;
    if (in.isDown(GLFW_KEY_LEFT_SHIFT) || in.isDown(GLFW_KEY_RIGHT_SHIFT)) velocity *= 4.0f;

    const glm::vec3 right = glm::normalize(glm::cross(front_, worldUp_));

    if (in.isDown(GLFW_KEY_W)) position_ += front_ * velocity;
    if (in.isDown(GLFW_KEY_S)) position_ -= front_ * velocity;
    if (in.isDown(GLFW_KEY_A)) position_ -= right * velocity;
    if (in.isDown(GLFW_KEY_D)) position_ += right * velocity;
    if (in.isDown(GLFW_KEY_E)) position_ += worldUp_ * velocity; // up (FR-27)
    if (in.isDown(GLFW_KEY_Q)) position_ -= worldUp_ * velocity; // down
}

void Camera::look(float dYawDeg, float dPitchDeg) {
    yaw_ += dYawDeg;
    pitch_ = std::clamp(pitch_ + dPitchDeg, -89.0f, 89.0f);
    updateVectors();
}

void Camera::ProcessMouse(glm::vec2 delta) {
    // screen-y grows downward, so a downward drag should pitch the view down.
    look(delta.x * mouseSensitivity_, -delta.y * mouseSensitivity_);
}

void Camera::ProcessScroll(float dy) {
    fovY_ = std::clamp(fovY_ - dy, 1.0f, 90.0f); // FR-28
}

} // namespace helios
