#include "helios_test.hpp"

#include "helios/render/ResourceCache.hpp"
#include "helios/scene/Scene.hpp"
#include "helios/scene/SceneLoader.hpp"

#include <filesystem>
#include <fstream>

#ifndef HELIOS_SOURCE_DIR
#define HELIOS_SOURCE_DIR "."
#endif

using namespace helios;
namespace fs = std::filesystem;

// The shipped scene.json parses into the expected body tree: 9 roots (Sun + 8
// planets), Earth carrying the Moon + Probe, the Sun emissive. FR-26/36.
TEST_GL(scene_load_valid) {
    ResourceCache cache;
    const fs::path path = fs::path(HELIOS_SOURCE_DIR) / "assets" / "scene.json";
    auto scene = SceneLoader::load(path, cache);
    CHECK(scene.has_value());
    if (!scene) return;

    CHECK(scene->roots.size() == 9);
    CHECK(scene->find("Sun") != nullptr);
    CHECK(scene->find("Earth") != nullptr);
    CHECK(scene->find("Moon") != nullptr);
    CHECK(scene->find("Probe") != nullptr);
    CHECK(scene->find("Pluto") == nullptr); // not in the scene

    const SceneNode* earth = scene->find("Earth");
    CHECK(earth != nullptr && earth->children.size() == 2); // Moon + Probe
    const SceneNode* sun = scene->find("Sun");
    CHECK(sun != nullptr && sun->body.emissive);
}

// Malformed bodies are skipped (not fatal): a duplicate name, an orbit-less
// non-emissive body, and a missing texture must all be tolerated. FR-37.
TEST_GL(scene_load_invalid) {
    const char* json = R"({
        "bodies": [
            { "name": "Sun", "emissive": true, "radiusSu": 2.0 },
            { "name": "Sun", "emissive": true, "radiusSu": 2.0 },
            { "name": "Lost", "radiusSu": 1.0 },
            { "name": "Mars", "orbitSu": 10.0, "radiusSu": 1.0,
              "texture": "textures/does_not_exist.png" }
        ]
    })";
    const fs::path tmp = fs::temp_directory_path() / "helios_invalid_scene.json";
    {
        std::ofstream out(tmp);
        out << json;
    }

    ResourceCache cache;
    auto scene = SceneLoader::load(tmp, cache);
    fs::remove(tmp);

    CHECK(scene.has_value()); // valid JSON → a Scene is still produced
    if (!scene) return;

    // Kept: first "Sun" + "Mars". Skipped: duplicate "Sun", orbit-less "Lost".
    CHECK(scene->roots.size() == 2);
    CHECK(scene->find("Lost") == nullptr);
    CHECK(scene->find("Mars") != nullptr); // bogus texture → placeholder, not a crash
}
