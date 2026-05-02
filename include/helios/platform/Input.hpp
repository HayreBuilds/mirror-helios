#pragma once
#include <glm/vec2.hpp>
#include <unordered_map>

struct GLFWwindow;

namespace helios {

class Window;

// Per-frame snapshot of keyboard/mouse. Keys are GLFW key codes (e.g. GLFW_KEY_W)
// so callers don't depend on a parallel enum. See docs/05 (Input), FR-27/28.
class Input {
public:
    Input(Window& window);

    // Call once at the top of each frame, before querying.
    void beginFrame();

    bool isDown(int glfwKey);      // held this frame
    bool wasPressed(int glfwKey);  // transitioned up -> down this frame (edge)

    glm::vec2 mouseDelta() const { return mouseDelta_; }
    glm::vec2 scroll() const { return scroll_; }     // x = horizontal, y = vertical
    float scrollDelta() const { return scroll_.y; }  // vertical only (wheel / zoom)

    // Mouse-look capture: hides/locks the cursor while held.
    void setCursorCaptured(bool captured);
    bool cursorCaptured() const { return cursorCaptured_; }

private:
    bool poll(int key);

    Window& window_;
    GLFWwindow* handle_ = nullptr;

    std::unordered_map<int, bool> down_;
    std::unordered_map<int, bool> prevDown_;

    glm::dvec2 lastMouse_{0.0};
    glm::vec2 mouseDelta_{0.0f};
    glm::vec2 scroll_{0.0f};
    bool firstMouse_ = true;
    bool cursorCaptured_ = false;
};

} // namespace helios
