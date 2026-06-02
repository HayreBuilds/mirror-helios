#include "helios/scene/SceneLoader.hpp"
#include "helios/platform/Log.hpp"
#include "helios/render/MeshFactory.hpp"
#include "helios/render/OBJLoader.hpp"
#include "helios/render/ResourceCache.hpp"

#include <nlohmann/json.hpp>

#include <glm/trigonometric.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <unordered_map>
#include <unordered_set>

using nlohmann::json;
namespace fs = std::filesystem;

namespace helios {
namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kEarthRadiusKm = 6371.0f;

// --- tolerant JSON field accessors (wrong type or absent → default) ----------
float getf(const json& j, const char* key, float def) {
    auto it = j.find(key);
    return (it != j.end() && it->is_number()) ? it->get<float>() : def;
}
bool getb(const json& j, const char* key, bool def) {
    auto it = j.find(key);
    return (it != j.end() && it->is_boolean()) ? it->get<bool>() : def;
}
std::string gets(const json& j, const char* key, const std::string& def) {
    auto it = j.find(key);
    return (it != j.end() && it->is_string()) ? it->get<std::string>() : def;
}
glm::vec3 getv3(const json& j, const char* key, glm::vec3 def) {
    auto it = j.find(key);
    if (it != j.end() && it->is_array() && it->size() >= 3)
        return glm::vec3((*it)[0].get<float>(), (*it)[1].get<float>(), (*it)[2].get<float>());
    return def;
}

// Tint + style for the procedural surface used when a body has no real texture.
struct ProcStyle {
    glm::vec3 tint;
    bool banded;
    float roughness;
};
ProcStyle procStyleFor(const std::string& name) {
    static const std::unordered_map<std::string, ProcStyle> table = {
        {"Mercury", {{0.55f, 0.52f, 0.48f}, false, 0.6f}},
        {"Venus", {{0.86f, 0.72f, 0.45f}, true, 0.35f}},
        {"Earth", {{0.25f, 0.45f, 0.65f}, false, 0.7f}},
        {"Moon", {{0.62f, 0.62f, 0.62f}, false, 0.6f}},
        {"Mars", {{0.72f, 0.35f, 0.20f}, false, 0.55f}},
        {"Jupiter", {{0.78f, 0.66f, 0.50f}, true, 0.5f}},
        {"Saturn", {{0.82f, 0.73f, 0.55f}, true, 0.4f}},
        {"Uranus", {{0.55f, 0.78f, 0.80f}, true, 0.3f}},
        {"Neptune", {{0.27f, 0.40f, 0.82f}, true, 0.35f}},
    };
    if (auto it = table.find(name); it != table.end()) return it->second;
    // Unknown body: derive a stable tint from the name so it is at least distinct.
    unsigned h = 2166136261u;
    for (char c : name) {
        h ^= static_cast<unsigned char>(c);
        h *= 16777619u;
    }
    return {glm::vec3(0.4f + 0.5f * ((h & 0xff) / 255.0f),
                      0.4f + 0.5f * (((h >> 8) & 0xff) / 255.0f),
                      0.4f + 0.5f * (((h >> 16) & 0xff) / 255.0f)),
            false, 0.5f};
}

const Texture* resolveTexture(const std::string& name, const json& jb, bool emissive,
                              ResourceCache& cache) {
    const std::string path = gets(jb, "texture", "");
    if (!path.empty()) {
        const fs::path full = fs::path("assets") / path;
        if (fs::exists(full))
            return cache.texture(path, [full] { return Texture::load(full, /*srgb=*/true); });
        log::warn("SceneLoader: texture '" + path + "' for " + name +
                  " not found — procedural fallback");
    }
    // Emissive bodies (the Sun) get the warm granulated surface; the Earth gets
    // its blue-marble continents; everything else a tinted procedural planet.
    // Texture resolution follows the cache's LOD setting (`--low`, NFR-06).
    const int tw = cache.proceduralTexWidth(), th = cache.proceduralTexHeight();
    if (emissive)
        return cache.texture("proc:" + name, [tw, th] { return Texture::proceduralSun(tw, th); });
    if (name == "Earth")
        return cache.texture("proc:Earth", [tw, th] { return Texture::proceduralEarth(tw, th); });
    const ProcStyle st = procStyleFor(name);
    return cache.texture("proc:" + name, [st, name, tw, th] {
        unsigned seed = 0;
        for (char c : name) seed = seed * 131u + static_cast<unsigned char>(c);
        return Texture::proceduralPlanet(st.tint, st.banded, seed, st.roughness, tw, th);
    });
}

std::unique_ptr<SceneNode> parseBody(const json& jb, const ScaleConfig& sc, ResourceCache& cache,
                                     std::unordered_set<std::string>& names) {
    if (!jb.contains("name") || !jb["name"].is_string()) {
        log::error("SceneLoader: a body is missing its 'name' — skipped");
        return nullptr;
    }
    const std::string name = jb["name"].get<std::string>();
    if (!names.insert(name).second) {
        log::error("SceneLoader: duplicate body name '" + name + "' — skipped");
        return nullptr;
    }

    auto node = std::make_unique<SceneNode>();
    CelestialBody& b = node->body;
    b.name = name;
    b.emissive = getb(jb, "emissive", false);

    // A body is normally the shared unit sphere; an optional "model" replaces it
    // with a loaded OBJ (FR-10), rendered double-sided since such meshes are open.
    const std::string model = gets(jb, "model", "");
    if (!model.empty()) {
        const fs::path full = fs::path("assets") / model;
        b.mesh = cache.mesh("model:" + model, [full] {
            if (auto m = OBJLoader::load(full)) return std::move(*m);
            return MeshFactory::makeUVSphere(1.0f, 16, 12); // fallback so it still draws
        });
        b.doubleSided = true;
    } else {
        b.mesh = cache.unitSphere();
    }

    // Radius: power-curve compression (Doc 06 §3); the Sun is capped so it
    // dominates without filling the screen.
    if (getb(jb, "deriveRadius", false)) {
        const float rkm = getf(jb, "radiusKm", kEarthRadiusKm);
        b.renderRadius = sc.radiusK * std::pow(rkm / kEarthRadiusKm, sc.radiusExp);
        if (b.emissive) b.renderRadius = std::min(b.renderRadius, sc.sunRadiusCap);
    } else {
        b.renderRadius = getf(jb, "radiusSu", 1.0f);
    }

    // Orbit radius: moons give a direct scene-unit distance; planets derive from
    // AU. Anything else is read straight as orbitSu.
    bool hasOrbit = false;
    if (jb.contains("orbitFromParentSu")) {
        b.orbit.radius = getf(jb, "orbitFromParentSu", 0.0f);
        hasOrbit = true;
    } else if (getb(jb, "deriveOrbit", false) && jb.contains("orbitAU")) {
        b.orbit.radius = sc.orbitK * std::pow(getf(jb, "orbitAU", 1.0f), sc.orbitExp);
        hasOrbit = true;
    } else if (jb.contains("orbitSu")) {
        b.orbit.radius = getf(jb, "orbitSu", 0.0f);
        hasOrbit = true;
    }
    if (!hasOrbit && !b.emissive) {
        log::error("SceneLoader: '" + name + "' has no orbit and is not emissive — skipped");
        names.erase(name);
        return nullptr;
    }

    const float period = getf(jb, "periodYears", 0.0f);
    if (period != 0.0f)
        b.orbit.angularSpeed = (2.0f * kPi / period) * sc.baseAngularRate;
    b.orbit.inclinationRad = glm::radians(getf(jb, "inclinationDeg", 0.0f));
    b.orbit.phaseRad = glm::radians(getf(jb, "phaseDeg", 0.0f));
    b.orbitAngle = b.orbit.phaseRad; // start at the offset so bodies don't line up

    if (jb.contains("spin")) {
        const json& sp = jb["spin"];
        const float rotDays = getf(sp, "rotationDays", 0.0f);
        if (rotDays != 0.0f) // sign of rotationDays carries retrograde (Venus/Uranus)
            b.spin.spinSpeed = (2.0f * kPi / rotDays) * sc.baseSpinRate;
        b.spin.axialTiltRad = glm::radians(getf(sp, "axisTiltDeg", 0.0f));
    }

    b.material.diffuse = resolveTexture(name, jb, b.emissive, cache);
    b.material.emissive = b.emissive;
    if (jb.contains("material")) {
        const json& m = jb["material"];
        b.material.ambient = getf(m, "ambient", b.material.ambient);
        b.material.specularStrength = getf(m, "specularStrength", b.material.specularStrength);
        b.material.shininess = getf(m, "shininess", b.material.shininess);
        b.emissiveStrength = getf(m, "emissiveStrength", b.emissiveStrength);
    }

    // Optional ring (Saturn). inner/outer are given in planet-radius units so the
    // band sits believably outside the surface regardless of the radius scale.
    if (jb.contains("ring") && jb["ring"].is_object()) {
        const json& rg = jb["ring"];
        const float inner = getf(rg, "innerSu", 1.4f) * b.renderRadius;
        const float outer = getf(rg, "outerSu", 2.3f) * b.renderRadius;
        b.ringMesh = cache.mesh("ring:" + name, [inner, outer] {
            return MeshFactory::makeRingAnnulus(inner, outer);
        });
        const std::string rpath = gets(rg, "texture", "");
        const Texture* rtex = nullptr;
        if (!rpath.empty()) {
            const fs::path full = fs::path("assets") / rpath;
            if (fs::exists(full))
                rtex = cache.texture(rpath, [full] { return Texture::load(full, /*srgb=*/true); });
            else
                log::warn("SceneLoader: ring texture '" + rpath + "' for " + name +
                          " not found — procedural fallback");
        }
        if (!rtex) {
            const int rw = cache.proceduralTexWidth();
            rtex = cache.texture("proc:ring:" + name,
                                 [rw] { return Texture::proceduralSaturnRing(rw); });
        }
        b.ringTexture = rtex;
    }

    if (jb.contains("children") && jb["children"].is_array()) {
        for (const auto& jc : jb["children"]) {
            if (auto child = parseBody(jc, sc, cache, names))
                node->children.push_back(std::move(child));
        }
    }
    return node;
}

void logTree(const SceneNode& node, int depth) {
    std::string line(static_cast<std::size_t>(depth) * 2, ' ');
    line += "- " + node.body.name + "  r=" + std::to_string(node.body.renderRadius) +
            "su  orbit=" + std::to_string(node.body.orbit.radius) + "su";
    if (node.body.emissive) line += "  [emissive]";
    log::info(line);
    for (const auto& c : node.children) logTree(*c, depth + 1);
}

} // namespace

namespace SceneLoader {

std::optional<Scene> load(const fs::path& path, ResourceCache& cache) {
    std::ifstream in(path);
    if (!in) {
        log::error("SceneLoader: cannot open " + path.string());
        return std::nullopt;
    }

    json root;
    try {
        in >> root;
    } catch (const std::exception& e) {
        log::error(std::string("SceneLoader: JSON parse error: ") + e.what());
        return std::nullopt;
    }

    Scene scene;

    if (root.contains("meta")) {
        const json& meta = root["meta"];
        scene.name = gets(meta, "name", scene.name);
        if (meta.contains("scale")) {
            const json& s = meta["scale"];
            ScaleConfig& sc = scene.scale;
            sc.radiusK = getf(s, "radiusK", sc.radiusK);
            sc.radiusExp = getf(s, "radiusExp", sc.radiusExp);
            sc.sunRadiusCap = getf(s, "sunRadiusCap", sc.sunRadiusCap);
            sc.orbitK = getf(s, "orbitK", sc.orbitK);
            sc.orbitExp = getf(s, "orbitExp", sc.orbitExp);
            sc.baseAngularRate = getf(s, "baseAngularRate", sc.baseAngularRate);
            sc.baseSpinRate = getf(s, "baseSpinRate", sc.baseSpinRate);
        }
        if (meta.contains("background") && meta["background"].contains("cubemap")) {
            const json& cm = meta["background"]["cubemap"];
            if (cm.is_array() && cm.size() == 6)
                for (const auto& f : cm)
                    if (f.is_string()) scene.skyboxFaces.push_back(f.get<std::string>());
            if (scene.skyboxFaces.size() != 6) {
                scene.skyboxFaces.clear(); // malformed → procedural starfield
                log::warn("SceneLoader: background.cubemap needs 6 face paths — "
                          "using procedural starfield");
            }
        }
    }

    if (root.contains("light")) {
        const json& l = root["light"];
        scene.light.position = getv3(l, "position", scene.light.position);
        scene.light.color = getv3(l, "color", scene.light.color);
        scene.light.intensity = getf(l, "intensity", scene.light.intensity);
        if (l.contains("attenuation")) {
            const json& a = l["attenuation"];
            scene.light.attenuation.constant = getf(a, "constant", scene.light.attenuation.constant);
            scene.light.attenuation.linear = getf(a, "linear", scene.light.attenuation.linear);
            scene.light.attenuation.quadratic =
                getf(a, "quadratic", scene.light.attenuation.quadratic);
        }
    }

    if (root.contains("camera")) {
        const json& c = root["camera"];
        scene.camera.position = getv3(c, "position", scene.camera.position);
        scene.camera.yaw = getf(c, "yaw", scene.camera.yaw);
        scene.camera.pitch = getf(c, "pitch", scene.camera.pitch);
        scene.camera.fovY = std::clamp(getf(c, "fovY", scene.camera.fovY), 1.0f, 120.0f);
        scene.camera.speed = getf(c, "speed", scene.camera.speed);
    }

    std::unordered_set<std::string> names;
    if (root.contains("bodies") && root["bodies"].is_array()) {
        for (const auto& jb : root["bodies"]) {
            if (auto node = parseBody(jb, scene.scale, cache, names))
                scene.roots.push_back(std::move(node));
        }
    }
    if (scene.roots.empty()) {
        log::error("SceneLoader: no valid bodies in " + path.string());
        return std::nullopt;
    }

    scene.update(0.0f); // seed world frames + light position before the first draw

    log::info("SceneLoader: '" + scene.name + "' — parsed body tree:");
    for (const auto& root_node : scene.roots) logTree(*root_node, 0);

    return scene;
}

} // namespace SceneLoader

} // namespace helios
