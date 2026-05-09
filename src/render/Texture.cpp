#include "helios/render/Texture.hpp"
#include "helios/platform/Log.hpp"

#include <glad/gl.h>
#include <stb_image.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include <vector>

namespace helios {

Texture::~Texture() { release(); }

Texture::Texture(Texture&& other) noexcept : id_(other.id_), size_(other.size_) {
    other.id_ = 0;
    other.size_ = {0, 0};
}

Texture& Texture::operator=(Texture&& other) noexcept {
    if (this != &other) {
        release();
        id_ = other.id_;
        size_ = other.size_;
        other.id_ = 0;
        other.size_ = {0, 0};
    }
    return *this;
}

void Texture::release() {
    if (id_) glDeleteTextures(1, &id_);
    id_ = 0;
}

Texture Texture::fromPixels(const unsigned char* pixels, int w, int h, int channels,
                            bool srgb, bool mipmaps) {
    GLenum dataFormat = GL_RGB;
    GLint internalFormat = srgb ? GL_SRGB8 : GL_RGB8;
    if (channels == 1) {
        dataFormat = GL_RED;
        internalFormat = GL_R8;
    } else if (channels == 4) {
        dataFormat = GL_RGBA;
        internalFormat = srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;
    }

    Texture tex;
    tex.size_ = {w, h};
    glGenTextures(1, &tex.id_);
    glBindTexture(GL_TEXTURE_2D, tex.id_);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, w, h, 0, dataFormat, GL_UNSIGNED_BYTE, pixels);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    if (mipmaps) {
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        // Anisotropic filtering if the driver exposes it (core since 4.6).
        GLfloat maxAniso = 1.0f;
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY, &maxAniso);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY, maxAniso);
    } else {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}

Texture Texture::makePlaceholder() {
    // 8x8 magenta/black checker — unmistakable "missing texture" marker.
    constexpr int N = 8;
    std::array<unsigned char, N * N * 3> px{};
    for (int y = 0; y < N; ++y) {
        for (int x = 0; x < N; ++x) {
            const bool on = ((x ^ y) & 1) != 0;
            const std::size_t i = static_cast<std::size_t>(y * N + x) * 3;
            px[i + 0] = on ? 255 : 0;
            px[i + 1] = 0;
            px[i + 2] = on ? 255 : 0;
        }
    }
    return fromPixels(px.data(), N, N, 3, /*srgb=*/false, /*mipmaps=*/false);
}

Texture Texture::load(const std::filesystem::path& path, bool srgb, bool mipmaps) {
    stbi_set_flip_vertically_on_load(1); // GL expects origin at bottom-left

    int w = 0, h = 0, channels = 0;
    unsigned char* data = stbi_load(path.string().c_str(), &w, &h, &channels, 0);
    if (!data) {
        log::warn("Texture: failed to load " + path.string() + " — using placeholder");
        return makePlaceholder();
    }

    Texture tex = fromPixels(data, w, h, channels, srgb, mipmaps);
    stbi_image_free(data);
    log::info("Texture loaded: " + path.filename().string() + " (" + std::to_string(w) + "x" +
              std::to_string(h) + ", " + std::to_string(channels) + "ch)");
    return tex;
}

namespace {
// Cheap deterministic value noise in [0,1], smoothed by bilinear interpolation
// over a coarse integer lattice. Good enough to suggest continents.
float hash2(int x, int y) {
    unsigned int h = static_cast<unsigned int>(x) * 374761393u +
                     static_cast<unsigned int>(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return static_cast<float>(h & 0xffffffu) / static_cast<float>(0xffffff);
}
float smoothstep01(float t) { return t * t * (3.0f - 2.0f * t); }
float valueNoise(float x, float y) {
    int xi = static_cast<int>(std::floor(x));
    int yi = static_cast<int>(std::floor(y));
    float fx = smoothstep01(x - static_cast<float>(xi));
    float fy = smoothstep01(y - static_cast<float>(yi));
    float a = hash2(xi, yi), b = hash2(xi + 1, yi);
    float c = hash2(xi, yi + 1), d = hash2(xi + 1, yi + 1);
    return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy;
}
} // namespace

Texture Texture::proceduralEarth(int width, int height) {
    if (width < 2) width = 2;
    if (height < 2) height = 2;
    std::vector<unsigned char> px(static_cast<std::size_t>(width) * height * 3);

    for (int y = 0; y < height; ++y) {
        const float v = static_cast<float>(y) / static_cast<float>(height - 1); // 0=top
        const float lat = (v - 0.5f) * 2.0f;                                     // -1..1
        for (int x = 0; x < width; ++x) {
            const float u = static_cast<float>(x) / static_cast<float>(width - 1);

            // Fractal land mask; bias toward ocean.
            float n = 0.0f, amp = 0.6f, freq = 6.0f;
            for (int o = 0; o < 4; ++o) {
                n += amp * valueNoise(u * freq, v * freq * 0.5f);
                amp *= 0.5f;
                freq *= 2.0f;
            }
            const bool land = n > 0.62f;

            float r, g, b;
            if (std::abs(lat) > 0.86f) { // polar ice
                r = g = b = 0.92f;
            } else if (land) {
                const float h = (n - 0.62f) * 3.0f;
                r = 0.20f + 0.35f * h;     // greens -> tan as "elevation" rises
                g = 0.45f + 0.20f * h;
                b = 0.18f;
            } else {
                const float depth = 0.5f + 0.5f * n;
                r = 0.02f;
                g = 0.10f + 0.20f * depth; // deep -> shallow ocean
                b = 0.35f + 0.35f * depth;
            }
            const std::size_t i = (static_cast<std::size_t>(y) * width + x) * 3;
            px[i + 0] = static_cast<unsigned char>(std::min(1.0f, r) * 255.0f);
            px[i + 1] = static_cast<unsigned char>(std::min(1.0f, g) * 255.0f);
            px[i + 2] = static_cast<unsigned char>(std::min(1.0f, b) * 255.0f);
        }
    }
    log::info("Texture: generated procedural Earth (" + std::to_string(width) + "x" +
              std::to_string(height) + ")");
    return fromPixels(px.data(), width, height, 3, /*srgb=*/true, /*mipmaps=*/true);
}

Texture Texture::proceduralSun(int width, int height) {
    if (width < 2) width = 2;
    if (height < 2) height = 2;
    std::vector<unsigned char> px(static_cast<std::size_t>(width) * height * 3);

    for (int y = 0; y < height; ++y) {
        const float v = static_cast<float>(y) / static_cast<float>(height - 1);
        for (int x = 0; x < width; ++x) {
            const float u = static_cast<float>(x) / static_cast<float>(width - 1);

            // Multi-octave granulation, biased bright.
            float n = 0.0f, amp = 0.55f, freq = 12.0f;
            for (int o = 0; o < 4; ++o) {
                n += amp * valueNoise(u * freq, v * freq * 0.5f);
                amp *= 0.5f;
                freq *= 2.0f;
            }
            const float g = 0.6f + 0.5f * n; // brightness modulation

            // Warm ramp: deep orange -> bright yellow-white in hot cells.
            float r = std::min(1.0f, 0.95f * g + 0.25f);
            float gch = std::min(1.0f, 0.55f * g + 0.10f);
            float b = std::min(1.0f, 0.12f * g);
            const std::size_t i = (static_cast<std::size_t>(y) * width + x) * 3;
            px[i + 0] = static_cast<unsigned char>(r * 255.0f);
            px[i + 1] = static_cast<unsigned char>(gch * 255.0f);
            px[i + 2] = static_cast<unsigned char>(b * 255.0f);
        }
    }
    log::info("Texture: generated procedural Sun (" + std::to_string(width) + "x" +
              std::to_string(height) + ")");
    return fromPixels(px.data(), width, height, 3, /*srgb=*/true, /*mipmaps=*/true);
}

Texture Texture::proceduralPlanet(const glm::vec3& tint, bool banded, unsigned int seed,
                                  float roughness, int width, int height) {
    if (width < 2) width = 2;
    if (height < 2) height = 2;
    std::vector<unsigned char> px(static_cast<std::size_t>(width) * height * 3);

    // Decorrelate each planet's noise lattice by shifting sample coords per seed.
    const float ox = static_cast<float>(seed % 97u) * 13.0f + 3.0f;
    const float oy = static_cast<float>(seed % 53u) * 7.0f + 5.0f;
    const float contrast = std::clamp(roughness, 0.0f, 1.0f);

    for (int y = 0; y < height; ++y) {
        const float v = static_cast<float>(y) / static_cast<float>(height - 1);
        const float lat = (v - 0.5f) * 2.0f; // -1 (south) .. 1 (north)
        for (int x = 0; x < width; ++x) {
            const float u = static_cast<float>(x) / static_cast<float>(width - 1);

            float shade;
            if (banded) {
                // Horizontal cloud bands with a little wavy turbulence so they
                // don't look like a flat gradient. Latitude drives the bands.
                const float turb = 0.12f * valueNoise(u * 10.0f + ox, v * 4.0f + oy);
                shade = 0.5f + 0.5f * std::sin((lat + turb) * 9.0f);
            } else {
                // Fractal mottling for rocky/icy terrain.
                float n = 0.0f, amp = 0.6f, freq = 6.0f;
                for (int o = 0; o < 4; ++o) {
                    n += amp * valueNoise(u * freq + ox, v * freq * 0.5f + oy);
                    amp *= 0.5f;
                    freq *= 2.0f;
                }
                shade = n;
            }
            // Modulate the tint around 1.0 by the (contrast-scaled) noise.
            const float m = 1.0f + contrast * (shade - 0.5f) * 1.4f;
            const float r = std::clamp(tint.x * m, 0.0f, 1.0f);
            const float g = std::clamp(tint.y * m, 0.0f, 1.0f);
            const float b = std::clamp(tint.z * m, 0.0f, 1.0f);

            const std::size_t i = (static_cast<std::size_t>(y) * width + x) * 3;
            px[i + 0] = static_cast<unsigned char>(r * 255.0f);
            px[i + 1] = static_cast<unsigned char>(g * 255.0f);
            px[i + 2] = static_cast<unsigned char>(b * 255.0f);
        }
    }
    return fromPixels(px.data(), width, height, 3, /*srgb=*/true, /*mipmaps=*/true);
}

Texture Texture::proceduralSaturnRing(int width, int height) {
    if (width < 2) width = 2;
    if (height < 1) height = 1;
    std::vector<unsigned char> px(static_cast<std::size_t>(width) * height * 4);

    // Tan/grey ice tint; alpha encodes the gap structure across the radial axis.
    const glm::vec3 tint{0.80f, 0.74f, 0.62f};
    for (int x = 0; x < width; ++x) {
        const float t = static_cast<float>(x) / static_cast<float>(width - 1); // inner→outer

        // Fine radial striations + a couple of coarse bands.
        float fine = valueNoise(t * 120.0f, 0.5f);
        float band = 0.5f + 0.5f * std::sin(t * 38.0f);
        float lum = 0.55f + 0.30f * band + 0.20f * (fine - 0.5f);

        // Alpha: opaque body, with the Cassini division (a near-transparent gap)
        // and soft inner/outer edges so the ring fades into space.
        float alpha = 0.55f + 0.35f * band;
        const float cassini = std::abs(t - 0.62f);
        if (cassini < 0.03f) alpha *= 0.10f + 3.0f * cassini; // dark gap
        const float edge = std::min(t / 0.06f, (1.0f - t) / 0.06f);
        alpha *= std::clamp(edge, 0.0f, 1.0f); // fade both rims
        alpha *= 0.5f + 0.5f * fine;           // a little dusty variation

        const float r = std::clamp(tint.x * lum, 0.0f, 1.0f);
        const float g = std::clamp(tint.y * lum, 0.0f, 1.0f);
        const float b = std::clamp(tint.z * lum, 0.0f, 1.0f);
        const float a = std::clamp(alpha, 0.0f, 1.0f);

        for (int y = 0; y < height; ++y) {
            const std::size_t i = (static_cast<std::size_t>(y) * width + x) * 4;
            px[i + 0] = static_cast<unsigned char>(r * 255.0f);
            px[i + 1] = static_cast<unsigned char>(g * 255.0f);
            px[i + 2] = static_cast<unsigned char>(b * 255.0f);
            px[i + 3] = static_cast<unsigned char>(a * 255.0f);
        }
    }
    log::info("Texture: generated procedural Saturn ring (" + std::to_string(width) + "x" +
              std::to_string(height) + ")");
    return fromPixels(px.data(), width, height, 4, /*srgb=*/true, /*mipmaps=*/true);
}

void Texture::bind(unsigned int unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, id_);
}

} // namespace helios
