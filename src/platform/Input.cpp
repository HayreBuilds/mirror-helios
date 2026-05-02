#include "helios/platform/Input.hpp"
#include "helios/platform/Window.hpp"

#include <GLFW/glfw3.h>

namespace helios {

Input::Input(Window& window) : window_(window), handle_(window.handle()) {}

bool Input::poll(int key) {
    bool d = glfwGetKey(handle_, key) == GLFW_PRESS;
    down_[key] = d;
    return d;
}

void Input::beginFrame() {
    prevDown_ = down_;
    down_.clear();

    // Mouse delta.
    glm::dvec2 cur{0.0};
    glfwGetCursorPos(handle_, &cur.x, &cur.y);
    if (firstMouse_) {
        lastMouse_ = cur;
        firstMouse_ = false;
    }
    mouseDelta_ = glm::vec2(cur - lastMouse_);
    lastMouse_ = cur;

    scroll_ = window_.consumeScroll();
}

bool Input::isDown(int glfwKey) { return poll(glfwKey); }

bool Input::wasPressed(int glfwKey) {
    bool now = poll(glfwKey);
    auto it = prevDown_.find(glfwKey);
    bool before = it != prevDown_.end() && it->second;
    return now && !before;
}

void Input::setCursorCaptured(bool captured) {
    if (captured == cursorCaptured_) return;
    cursorCaptured_ = captured;
    glfwSetInputMode(handle_, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    firstMouse_ = true; // avoid a jump when (re)capturing
}

} // namespace helios
