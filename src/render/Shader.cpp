#include "helios/render/Shader.hpp"
#include "helios/platform/Log.hpp"

#include <glad/gl.h>

#include <glm/gtc/type_ptr.hpp>
#include <glm/mat3x3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <fstream>
#include <sstream>
#include <utility>

namespace helios {
namespace {

bool readFile(const std::filesystem::path& path, std::string& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        log::error("Shader: cannot open " + path.string());
        return false;
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    out = ss.str();
    return true;
}

// Compiles one stage; logs the GLSL error and returns 0 on failure.
GLuint compileStage(GLenum type, const std::string& src, const std::string& label) {
    GLuint shader = glCreateShader(type);
    const char* csrc = src.c_str();
    glShaderSource(shader, 1, &csrc, nullptr);
    glCompileShader(shader);

    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        helios::log::error("Shader compile (" + label + "): " + log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

std::filesystem::file_time_type mtimeOr(const std::filesystem::path& p,
                                        std::filesystem::file_time_type fallback) {
    std::error_code ec;
    auto t = std::filesystem::last_write_time(p, ec);
    return ec ? fallback : t;
}

} // namespace

Shader::Shader(std::filesystem::path vert, std::filesystem::path frag)
    : vertPath_(std::move(vert)), fragPath_(std::move(frag)) {
    compileAndLink();
}

Shader::~Shader() {
    if (program_) glDeleteProgram(program_);
}

Shader::Shader(Shader&& other) noexcept
    : program_(other.program_), vertPath_(std::move(other.vertPath_)),
      fragPath_(std::move(other.fragPath_)), vertTime_(other.vertTime_),
      fragTime_(other.fragTime_), uniformCache_(std::move(other.uniformCache_)) {
    other.program_ = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        if (program_) glDeleteProgram(program_);
        program_ = other.program_;
        vertPath_ = std::move(other.vertPath_);
        fragPath_ = std::move(other.fragPath_);
        vertTime_ = other.vertTime_;
        fragTime_ = other.fragTime_;
        uniformCache_ = std::move(other.uniformCache_);
        other.program_ = 0;
    }
    return *this;
}

bool Shader::compileAndLink() {
    std::string vsrc, fsrc;
    if (!readFile(vertPath_, vsrc) || !readFile(fragPath_, fsrc)) return false;

    GLuint vs = compileStage(GL_VERTEX_SHADER, vsrc, vertPath_.filename().string());
    GLuint fs = compileStage(GL_FRAGMENT_SHADER, fsrc, fragPath_.filename().string());
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return false;
    }

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = GL_FALSE;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
        helios::log::error("Shader link: " + std::string(log));
        glDeleteProgram(prog);
        return false;
    }

    // Swap in the freshly linked program (supports hot-reload).
    if (program_) glDeleteProgram(program_);
    program_ = prog;
    uniformCache_.clear();
    vertTime_ = mtimeOr(vertPath_, vertTime_);
    fragTime_ = mtimeOr(fragPath_, fragTime_);
    return true;
}

bool Shader::reloadIfChanged() {
#ifndef NDEBUG
    auto vt = mtimeOr(vertPath_, vertTime_);
    auto ft = mtimeOr(fragPath_, fragTime_);
    if (vt != vertTime_ || ft != fragTime_) {
        if (compileAndLink()) {
            log::info("Shader reloaded: " + fragPath_.filename().string());
            return true;
        }
    }
#endif
    return false;
}

void Shader::use() const { glUseProgram(program_); }

int Shader::location(std::string_view name) const {
    std::string key(name);
    auto it = uniformCache_.find(key);
    if (it != uniformCache_.end()) return it->second;
    int loc = glGetUniformLocation(program_, key.c_str());
    uniformCache_.emplace(std::move(key), loc);
    return loc;
}

void Shader::setBool(std::string_view name, bool value) const {
    glUniform1i(location(name), value ? 1 : 0);
}
void Shader::setInt(std::string_view name, int value) const {
    glUniform1i(location(name), value);
}
void Shader::setFloat(std::string_view name, float value) const {
    glUniform1f(location(name), value);
}
void Shader::setVec3(std::string_view name, const glm::vec3& value) const {
    glUniform3fv(location(name), 1, glm::value_ptr(value));
}
void Shader::setMat3(std::string_view name, const glm::mat3& value) const {
    glUniformMatrix3fv(location(name), 1, GL_FALSE, glm::value_ptr(value));
}
void Shader::setMat4(std::string_view name, const glm::mat4& value) const {
    glUniformMatrix4fv(location(name), 1, GL_FALSE, glm::value_ptr(value));
}

} // namespace helios
