#include "helios/render/OBJLoader.hpp"
#include "helios/platform/Log.hpp"

#include <glm/geometric.hpp>

#include <cstddef>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace helios::OBJLoader {
namespace {

// Resolve a 1-based (possibly negative/relative) OBJ index against a list size.
// Returns -1 when the index is absent (0) or out of range.
int resolveIndex(int raw, std::size_t count) {
    if (raw == 0) return -1;
    const int idx = (raw > 0) ? (raw - 1) : (static_cast<int>(count) + raw);
    return (idx >= 0 && idx < static_cast<int>(count)) ? idx : -1;
}

// Parse one "f" token: "v", "v/vt", "v//vn", or "v/vt/vn". Missing fields → 0.
void parseFaceToken(const std::string& tok, int& vi, int& ti, int& ni) {
    vi = ti = ni = 0;
    std::size_t a = tok.find('/');
    if (a == std::string::npos) {
        vi = std::stoi(tok);
        return;
    }
    vi = std::stoi(tok.substr(0, a));
    std::size_t b = tok.find('/', a + 1);
    if (b == std::string::npos) {
        if (a + 1 < tok.size()) ti = std::stoi(tok.substr(a + 1));
        return;
    }
    if (b > a + 1) ti = std::stoi(tok.substr(a + 1, b - a - 1));
    if (b + 1 < tok.size()) ni = std::stoi(tok.substr(b + 1));
}

} // namespace

std::optional<Mesh> load(const std::filesystem::path& path) {
    std::ifstream in(path);
    if (!in) {
        log::warn("OBJLoader: cannot open " + path.string());
        return std::nullopt;
    }

    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> uvs;
    std::vector<glm::vec3> normals;

    std::vector<Vertex> outVerts;
    std::vector<std::uint32_t> outIndices;
    std::unordered_map<std::string, std::uint32_t> uniqueMap;
    bool hadNormals = false;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        std::string tag;
        ss >> tag;

        if (tag == "v") {
            glm::vec3 p{};
            ss >> p.x >> p.y >> p.z;
            positions.push_back(p);
        } else if (tag == "vt") {
            glm::vec2 t{};
            ss >> t.x >> t.y;
            uvs.push_back(t);
        } else if (tag == "vn") {
            glm::vec3 n{};
            ss >> n.x >> n.y >> n.z;
            normals.push_back(n);
            hadNormals = true;
        } else if (tag == "f") {
            // Gather the polygon's corners, then fan-triangulate.
            std::vector<std::uint32_t> face;
            std::string tok;
            while (ss >> tok) {
                int vi, ti, ni;
                parseFaceToken(tok, vi, ti, ni);
                const int pi = resolveIndex(vi, positions.size());
                if (pi < 0) continue; // malformed corner
                const int tIdx = resolveIndex(ti, uvs.size());
                const int nIdx = resolveIndex(ni, normals.size());

                const std::string key = std::to_string(pi) + '/' + std::to_string(tIdx) + '/' +
                                        std::to_string(nIdx);
                auto it = uniqueMap.find(key);
                std::uint32_t index;
                if (it != uniqueMap.end()) {
                    index = it->second;
                } else {
                    Vertex v;
                    v.position = positions[static_cast<std::size_t>(pi)];
                    if (tIdx >= 0) v.uv = uvs[static_cast<std::size_t>(tIdx)];
                    if (nIdx >= 0) v.normal = normals[static_cast<std::size_t>(nIdx)];
                    index = static_cast<std::uint32_t>(outVerts.size());
                    outVerts.push_back(v);
                    uniqueMap.emplace(key, index);
                }
                face.push_back(index);
            }
            for (std::size_t i = 1; i + 1 < face.size(); ++i) {
                outIndices.push_back(face[0]);
                outIndices.push_back(face[i]);
                outIndices.push_back(face[i + 1]);
            }
        }
        // (Other tags — usemtl, o, g, s — are ignored: geometry only.)
    }

    if (outVerts.empty() || outIndices.empty()) {
        log::warn("OBJLoader: no geometry in " + path.string());
        return std::nullopt;
    }

    // No shading normals in the file → derive smooth per-vertex normals so the
    // model still responds to the Sun.
    if (!hadNormals) {
        for (auto& v : outVerts) v.normal = glm::vec3(0.0f);
        for (std::size_t i = 0; i + 2 < outIndices.size(); i += 3) {
            Vertex& a = outVerts[outIndices[i]];
            Vertex& b = outVerts[outIndices[i + 1]];
            Vertex& c = outVerts[outIndices[i + 2]];
            const glm::vec3 fn = glm::cross(b.position - a.position, c.position - a.position);
            a.normal += fn;
            b.normal += fn;
            c.normal += fn;
        }
        for (auto& v : outVerts) {
            const float len = glm::length(v.normal);
            v.normal = (len > 1e-8f) ? v.normal / len : glm::vec3(0.0f, 1.0f, 0.0f);
        }
    }

    log::info("OBJLoader: " + path.filename().string() + " — " +
              std::to_string(outVerts.size()) + " verts, " +
              std::to_string(outIndices.size() / 3) + " tris");
    return Mesh(std::move(outVerts), std::move(outIndices));
}

} // namespace helios::OBJLoader
