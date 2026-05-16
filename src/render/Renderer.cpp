#include "helios/render/Renderer.hpp"
#include "helios/platform/Log.hpp"

#include <glad/gl.h>

#include <string>

namespace helios {
namespace {

void GLAD_API_PTR glDebugCallback(GLenum /*source*/, GLenum type, GLuint id, GLenum severity,
                                  GLsizei /*length*/, const GLchar* message, const void* /*user*/) {
    // Filter out chatty notification-level messages.
    if (severity == GL_DEBUG_SEVERITY_NOTIFICATION) return;
    std::string msg = "GL[" + std::to_string(id) + "] " + message;
    if (type == GL_DEBUG_TYPE_ERROR || severity == GL_DEBUG_SEVERITY_HIGH)
        log::error(msg);
    else
        log::warn(msg);
}

} // namespace

void Renderer::init() {
#ifndef NDEBUG
    GLint flags = 0;
    glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
    if (flags & GL_CONTEXT_FLAG_DEBUG_BIT) {
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageCallback(glDebugCallback, nullptr);
        glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
        log::info("GL debug output enabled");
    }
#endif
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);     // FR-31
    glEnable(GL_MULTISAMPLE); // FR-33
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
}

void Renderer::beginFrame(glm::ivec2 fb) {
    glViewport(0, 0, fb.x, fb.y); // FR-34

    if (depthTest)
        glEnable(GL_DEPTH_TEST);
    else
        glDisable(GL_DEPTH_TEST);

    if (msaa)
        glEnable(GL_MULTISAMPLE);
    else
        glDisable(GL_MULTISAMPLE);

    glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // FR-32
}

} // namespace helios
