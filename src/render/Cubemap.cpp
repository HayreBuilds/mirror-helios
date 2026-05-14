#include "helios/render/Cubemap.hpp"
#include "helios/platform/Log.hpp"

#include <glad/gl.h>
#include <stb_image.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace helios {
namespace {

// Cheap 3D hash → [0,1), used to scatter stars deterministically per texel so the
// starfield is stable across runs (no Date.now()/rand needed).
float hash3(int x, int y, int z) {
    unsigned int h = static_cast<unsigned int>(x) * 374761393u +
                     static_cast<unsigned int>(y) * 668265263u +
                     static_cast<unsigned int>(z) * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return static_cast<float>(h & 0xffffffu) / static_cast<float>(0x1000000);
}

// Smoothed value noise on a coarse lattice, for the faint nebula wash.
float vnoise(float x, float y, int z) {
    int xi = static_cast<int>(std::floor(x)), yi = static_cast<int>(std::floor(y));
    float fx = x - static_cast<float>(xi), fy = y - static_cast<float>(yi);
    fx = fx * fx * (3.0f - 2.0f * fx);
    fy = fy * fy * (3.0f - 2.0f * fy);
    float a = hash3(xi, yi, z), b = hash3(xi + 1, yi, z);
    float c = hash3(xi, yi + 1, z), d = hash3(xi + 1, yi + 1, z);
    return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy;
}

GLenum kFaceTargets[6] = {
    GL_TEXTURE_CUBE_MAP_POSITIVE_X, GL_TEXTURE_CUBE_MAP_NEGATIVE_X,
    GL_TEXTURE_CUBE_MAP_POSITIVE_Y, GL_TEXTURE_CUBE_MAP_NEGATIVE_Y,
    GL_TEXTURE_CUBE_MAP_POSITIVE_Z, GL_TEXTURE_CUBE_MAP_NEGATIVE_Z,
};

void setCubemapParams() {
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
}

} // namespace

Cubemap::~Cubemap() { release(); }

Cubemap::Cubemap(Cubemap&& other) noexcept : id_(other.id_) { other.id_ = 0; }

Cubemap& Cubemap::operator=(Cubemap&& other) noexcept {
    if (this != &other) {
        release();
        id_ = other.id_;
        other.id_ = 0;
    }
    return *this;
}

void Cubemap::release() {
    if (id_) glDeleteTextures(1, &id_);
    id_ = 0;
}

Cubemap Cubemap::load(const std::array<std::filesystem::path, 6>& faces, bool srgb) {
    Cubemap cm;
    glGenTextures(1, &cm.id_);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cm.id_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    stbi_set_flip_vertically_on_load(0); // cube faces are addressed top-left

    bool ok = true;
    for (int i = 0; i < 6 && ok; ++i) {
        int w = 0, h = 0, ch = 0;
        unsigned char* data = stbi_load(faces[i].string().c_str(), &w, &h, &ch, 0);
        if (!data) {
            log::warn("Cubemap: failed to load face " + faces[i].string());
            ok = false;
            break;
        }
        GLenum fmt = (ch == 4) ? GL_RGBA : (ch == 1 ? GL_RED : GL_RGB);
        GLint internal = srgb ? (ch == 4 ? GL_SRGB8_ALPHA8 : GL_SRGB8) : GL_RGB8;
        glTexImage2D(kFaceTargets[i], 0, internal, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
    }
    if (!ok) {
        cm.release();
        return cm; // valid()==false → caller falls back to procedural
    }
    setCubemapParams();
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    log::info("Cubemap loaded: " + faces[0].parent_path().string());
    return cm;
}

Cubemap Cubemap::proceduralStarfield(int face) {
    if (face < 4) face = 4;
    const std::size_t n = static_cast<std::size_t>(face) * face * 3;

    Cubemap cm;
    glGenTextures(1, &cm.id_);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cm.id_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    std::vector<unsigned char> px(n);
    for (int f = 0; f < 6; ++f) {
        for (int y = 0; y < face; ++y) {
            const float v = static_cast<float>(y) / static_cast<float>(face - 1);
            for (int x = 0; x < face; ++x) {
                const float u = static_cast<float>(x) / static_cast<float>(face - 1);

                // Faint, cool nebula wash so the void isn't pure black.
                float neb = 0.0f, amp = 0.6f, freq = 3.0f;
                for (int o = 0; o < 3; ++o) {
                    neb += amp * vnoise(u * freq, v * freq, f);
                    amp *= 0.5f;
                    freq *= 2.0f;
                }
                neb = std::max(0.0f, (neb - 0.55f)) * 0.10f; // mostly zero
                float r = neb * 0.5f, g = neb * 0.35f, b = neb * 0.9f;

                // Sparse stars: a tiny fraction of texels light up, with varied
                // brightness and a slight warm/cool tint.
                const float s = hash3(x, y, f + 11);
                if (s > 0.9975f) {
                    const float mag = 0.4f + 0.6f * hash3(x, y, f + 23);
                    const float warm = hash3(x, y, f + 41);
                    r += mag * (0.85f + 0.15f * warm);
                    g += mag * 0.9f;
                    b += mag * (0.85f + 0.15f * (1.0f - warm));
                }
                const std::size_t i = (static_cast<std::size_t>(y) * face + x) * 3;
                px[i + 0] = static_cast<unsigned char>(std::min(1.0f, r) * 255.0f);
                px[i + 1] = static_cast<unsigned char>(std::min(1.0f, g) * 255.0f);
                px[i + 2] = static_cast<unsigned char>(std::min(1.0f, b) * 255.0f);
            }
        }
        glTexImage2D(kFaceTargets[f], 0, GL_SRGB8, face, face, 0, GL_RGB, GL_UNSIGNED_BYTE,
                     px.data());
    }
    setCubemapParams();
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    log::info("Cubemap: generated procedural starfield (" + std::to_string(face) + " per face)");
    return cm;
}

void Cubemap::bind(unsigned int unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id_);
}

} // namespace helios
