#pragma once
#include <filesystem>

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

namespace helios {

// A 2D OpenGL texture loaded via stb_image. sRGB diffuse maps are stored in an
// sRGB internal format so sampling linearises them; mipmaps + trilinear
// filtering are on by default. If the file is missing/unreadable, load() returns
// a magenta/black checker placeholder so the scene still renders (FR-13, FR-37).
class Texture {
public:
    Texture() = default;
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    static Texture load(const std::filesystem::path& path, bool srgb = true, bool mipmaps = true);

    // Procedural blue-marble approximation: oceans + value-noise continents +
    // polar ice. Used as a stand-in until a real 2K Earth map is in assets/.
    static Texture proceduralEarth(int width = 1024, int height = 512);

    // Procedural Sun: warm yellow/orange with granulation. Stand-in until a real
    // sun map is in assets/.
    static Texture proceduralSun(int width = 1024, int height = 512);

    // Generic procedural planet, used when a real surface map is absent. `tint`
    // is the dominant hue; `banded` paints horizontal cloud bands (gas giants)
    // instead of mottled terrain (rocky worlds); `seed` decorrelates the noise so
    // every planet looks different. Mottle/band contrast is `roughness`.
    static Texture proceduralPlanet(const glm::vec3& tint, bool banded = false,
                                    unsigned int seed = 0, float roughness = 0.5f,
                                    int width = 1024, int height = 512);

    // Procedural Saturn ring strip (RGBA): concentric bands of varying brightness
    // with a transparent Cassini division and fading inner/outer edges. The image
    // is 1-D in spirit (radial), sampled across the annulus's uv.x. Stand-in until
    // a real ring map is dropped in assets/textures/.
    static Texture proceduralSaturnRing(int width = 1024, int height = 16);

    void bind(unsigned int unit) const;
    glm::ivec2 size() const { return size_; }
    unsigned int id() const { return id_; }

private:
    static Texture fromPixels(const unsigned char* pixels, int w, int h, int channels,
                              bool srgb, bool mipmaps);
    static Texture makePlaceholder();
    void release();

    unsigned int id_ = 0;
    glm::ivec2 size_{0, 0};
};

} // namespace helios
