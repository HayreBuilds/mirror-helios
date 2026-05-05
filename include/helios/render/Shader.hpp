#pragma once
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>

#include <glm/fwd.hpp>

namespace helios {

// Compiles + links a vertex/fragment program from files, caches uniform
// locations, and offers typed setters. In Debug builds reloadIfChanged()
// re-links when either source file's mtime advances (docs/05, FR-17/18/20).
class Shader {
public:
    Shader(std::filesystem::path vert, std::filesystem::path frag);
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    void use() const;
    bool valid() const { return program_ != 0; }

    void setBool(std::string_view name, bool value) const;
    void setInt(std::string_view name, int value) const;
    void setFloat(std::string_view name, float value) const;
    void setVec3(std::string_view name, const glm::vec3& value) const;
    void setMat3(std::string_view name, const glm::mat3& value) const;
    void setMat4(std::string_view name, const glm::mat4& value) const;

    // Debug hot-reload: returns true if it re-linked this call. No-op in Release.
    bool reloadIfChanged();

private:
    bool compileAndLink();
    int location(std::string_view name) const;

    unsigned int program_ = 0;
    std::filesystem::path vertPath_;
    std::filesystem::path fragPath_;
    std::filesystem::file_time_type vertTime_{};
    std::filesystem::file_time_type fragTime_{};
    mutable std::unordered_map<std::string, int> uniformCache_;
};

} // namespace helios
