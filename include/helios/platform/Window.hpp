#pragma once
#include <functional>
#include <glm/vec2.hpp>
#include <string>

struct GLFWwindow;

namespace helios {

struct WindowConfig {
    int width = 1280;
    int height = 720;
    int samples = 4; // MSAA (FR-33)
    std::string title = "Helios — Solar System Simulation";
    bool vsync = true;
    bool visible = true; // false → hidden window (headless smoke test / CI)
};

// Owns the GLFW window + OpenGL 4.6 core context and all GLFW callbacks.
// See docs/05 (Window): FR-33 (MSAA hint), FR-34 (resize -> glViewport).
class Window {
public:
    explicit Window(const WindowConfig& cfg);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool shouldClose() const;
    void requestClose();
    void pollEvents();
    void swapBuffers();

    glm::ivec2 framebufferSize() const;
    float aspect() const;
    GLFWwindow* handle() const { return window_; }

    // Consumes (reads and resets) accumulated scroll since the last call. Both axes
    // are tracked so a touchpad's two-finger scroll (x = horizontal, y = vertical)
    // can drive zoom and strafe, not just a mouse wheel's vertical notch.
    glm::vec2 consumeScroll();

    // Invoked on framebuffer resize, after glViewport has been updated.
    void setResizeCallback(std::function<void(int, int)> cb) { resizeCb_ = std::move(cb); }

private:
    static void framebufferSizeCallback(GLFWwindow*, int w, int h);
    static void scrollCallback(GLFWwindow*, double dx, double dy);

    GLFWwindow* window_ = nullptr;
    std::function<void(int, int)> resizeCb_;
    glm::dvec2 scrollAccum_{0.0};
};

} // namespace helios
