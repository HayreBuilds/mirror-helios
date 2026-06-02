#include "helios/scene/Scene.hpp"

namespace helios {

void Scene::updateNode(SceneNode& node, const glm::mat4& parentFrame, float simDt) {
    node.body.update(simDt);
    node.worldFrame = parentFrame * node.body.orbitFrame();
    for (auto& child : node.children)
        updateNode(*child, node.worldFrame, simDt);
}

void Scene::propagate(SceneNode& node, const glm::mat4& parentFrame) {
    node.worldFrame = parentFrame * node.body.orbitFrame();
    for (auto& child : node.children)
        propagate(*child, node.worldFrame);
}

void Scene::update(float simDt) {
    const glm::mat4 identity(1.0f);
    for (auto& root : roots)
        updateNode(*root, identity, simDt);

    // The single point light rides the emissive root (the Sun) — usually the
    // origin, but tracking the world frame keeps the contract honest if it moves.
    for (const auto& root : roots) {
        if (root->body.emissive) {
            light.position = root->worldPosition();
            break;
        }
    }
}

const SceneNode* Scene::find(const std::string& name) const {
    struct S {
        static const SceneNode* go(const SceneNode& n, const std::string& target) {
            if (n.body.name == target) return &n;
            for (const auto& c : n.children)
                if (const SceneNode* hit = go(*c, target)) return hit;
            return nullptr;
        }
    };
    for (const auto& root : roots)
        if (const SceneNode* hit = S::go(*root, name)) return hit;
    return nullptr;
}

void Scene::reset() {
    // Snap every body back to its starting phase (orbitAngle = phaseRad) and zero
    // its spin, then re-propagate frames so a paused reset shows immediately.
    struct Z {
        static void go(SceneNode& n) {
            n.body.orbitAngle = n.body.orbit.phaseRad;
            n.body.spinAngle = 0.0f;
            for (auto& c : n.children) go(*c);
        }
    };
    const glm::mat4 identity(1.0f);
    for (auto& root : roots) {
        Z::go(*root);
        propagate(*root, identity);
    }
}

} // namespace helios
