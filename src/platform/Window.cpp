#include "helios/platform/Window.hpp"
#include "helios/platform/Log.hpp"

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <cstdlib>
#include <stdexcept>
#include <string>

namespace helios {
namespace {
int g_glfwRefCount = 0;

void glfwErrorCallback(int code, const char* desc) {
    log::error("GLFW error " + std::to_string(code) + ": " + (desc ? desc : "?"));
}
} // namespace

Window::Window(const WindowConfig& cfg) {
    if (g_glfwRefCount++ == 0) {
        glfwSetErrorCallback(glfwErrorCallback);
        if (!glfwInit()) {
            throw std::runtime_error("Failed to initialise GLFW");
        }
    }

    // Request an OpenGL 4.6 core-profile context (FR-31..FR-34 depend on modern GL).
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, cfg.samples);                          // MSAA (FR-33)
    glfwWindowHint(GLFW_VISIBLE, cfg.visible ? GLFW_TRUE : GLFW_FALSE); // headless smoke
#ifndef NDEBUG
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
#endif

    window_ = glfwCreateWindow(cfg.width, cfg.height, cfg.title.c_str(), nullptr, nullptr);
    if (!window_) {
        // Fall back to 3.3 core if 4.6 is unavailable, so the app still runs.
        log::warn("4.6 core context unavailable; retrying with 3.3 core");
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        window_ = glfwCreateWindow(cfg.width, cfg.height, cfg.title.c_str(), nullptr, nullptr);
    }
    if (!window_) {
        if (--g_glfwRefCount == 0) glfwTerminate();
        throw std::runtime_error("Failed to create GLFW window");
    }

    glfwMakeContextCurrent(window_);
    glfwSwapInterval(cfg.vsync ? 1 : 0);

    const int version = gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress));
    if (version == 0) {
        glfwDestroyWindow(window_);
        if (--g_glfwRefCount == 0) glfwTerminate();
        throw std::runtime_error("Failed to load OpenGL via GLAD");
    }

    log::info(std::string("OpenGL ") + reinterpret_cast<const char*>(glGetString(GL_VERSION)));
    log::info(std::string("Renderer ") + reinterpret_cast<const char*>(glGetString(GL_RENDERER)));

    glfwSetWindowUserPointer(window_, this);
    glfwSetFramebufferSizeCallback(window_, framebufferSizeCallback);
    glfwSetScrollCallback(window_, scrollCallback);

    glm::ivec2 fb = framebufferSize();
    glViewport(0, 0, fb.x, fb.y);
}

Window::~Window() {
    if (window_) glfwDestroyWindow(window_);
    if (--g_glfwRefCount == 0) glfwTerminate();
}

void Window::framebufferSizeCallback(GLFWwindow* w, int width, int height) {
    glViewport(0, 0, width, height); // FR-34
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(w));
    if (self && self->resizeCb_) self->resizeCb_(width, height);
}

void Window::scrollCallback(GLFWwindow* w, double dx, double dy) {
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(w));
    if (self) self->scrollAccum_ += glm::dvec2(dx, dy); // touchpad reports both axes
}

bool Window::shouldClose() const { return glfwWindowShouldClose(window_); }
void Window::requestClose() { glfwSetWindowShouldClose(window_, GLFW_TRUE); }
void Window::pollEvents() { glfwPollEvents(); }
void Window::swapBuffers() { glfwSwapBuffers(window_); }

glm::ivec2 Window::framebufferSize() const {
    int w = 0, h = 0;
    glfwGetFramebufferSize(window_, &w, &h);
    return {w, h};
}

float Window::aspect() const {
    glm::ivec2 fb = framebufferSize();
    return fb.y > 0 ? static_cast<float>(fb.x) / static_cast<float>(fb.y) : 1.0f;
}

glm::vec2 Window::consumeScroll() {
    glm::vec2 d = glm::vec2(scrollAccum_);
    scrollAccum_ = glm::dvec2(0.0);
    return d;
}

} // namespace helios
