#pragma once
#include "helios/render/Mesh.hpp"

#include <filesystem>
#include <optional>

namespace helios::OBJLoader {

// Loads a Wavefront .obj into a Mesh: parses v / vt / vn and triangulates n-gon
// faces by a fan. Vertices are de-duplicated by their position/uv/normal triple
// (the standard OBJ index model). If the file carries no vn, smooth per-vertex
// normals are computed so lighting still works. Returns std::nullopt if the file
// is missing/unreadable or has no faces — the caller then falls back to a sphere.
//
// This is a dependency-free reader so the showcase model (FR-10) works in the
// default build; the optional Assimp path (HELIOS_WITH_ASSIMP) can supersede it
// for richer formats later.
std::optional<Mesh> load(const std::filesystem::path& path);

} // namespace helios::OBJLoader
