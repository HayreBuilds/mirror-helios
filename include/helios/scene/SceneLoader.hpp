#pragma once
#include "helios/scene/Scene.hpp"

#include <filesystem>
#include <optional>

namespace helios {

class ResourceCache;

// Parses scene.json (Doc 06 schema) into a Scene, pulling meshes/textures from
// `cache`. Real `radiusKm`/`orbitAU`/`periodYears` are converted to scene units
// via the §3 formulas when the matching `derive*` flag is set. Missing textures
// fall back to a procedural surface so the scene always renders (FR-37).
//
// Returns std::nullopt only if the file is unreadable or not valid JSON; per-body
// problems are logged and the offending body is skipped so the demo still runs.
namespace SceneLoader {

std::optional<Scene> load(const std::filesystem::path& path, ResourceCache& cache);

} // namespace SceneLoader

} // namespace helios
