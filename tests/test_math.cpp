#include "helios_test.hpp"

#include "helios/scene/Camera.hpp"
#include "helios/scene/CelestialBody.hpp"
#include "helios/scene/Light.hpp"
#include "helios/scene/Scene.hpp"
#include "helios/scene/TimeController.hpp"
#include "helios/scene/Transform.hpp"

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/geometric.hpp>

#include <cmath>
#include <memory>

using namespace helios;

namespace {
bool matNear(const glm::mat4& a, const glm::mat4& b, float eps = 1e-4f) {
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
            if (std::abs(a[c][r] - b[c][r]) > eps) return false;
    return true;
}
} // namespace

// getModelMatrix() == T * R * S for a known TRS (R = identity here). FR-12.
TEST(transform_trs) {
    Transform t;
    t.position = {1.0f, 2.0f, 3.0f};
    t.scale = {2.0f, 2.0f, 2.0f};
    const glm::mat4 expected = glm::translate(glm::mat4(1.0f), t.position) *
                               glm::scale(glm::mat4(1.0f), t.scale);
    CHECK(matNear(t.getModelMatrix(), expected));
}

// world = parent * local: a Moon at angle pi/2 around an Earth at (30,0,0)
// resolves to (30,0,4) in world space. FR-06.
TEST(transform_hierarchy) {
    Scene s;
    auto earth = std::make_unique<SceneNode>();
    earth->body.name = "Earth";
    earth->body.orbit.radius = 30.0f;
    earth->body.orbitAngle = 0.0f;

    auto moon = std::make_unique<SceneNode>();
    moon->body.name = "Moon";
    moon->body.orbit.radius = 4.0f;
    moon->body.orbitAngle = glm::half_pi<float>();

    earth->children.push_back(std::move(moon));
    s.roots.push_back(std::move(earth));
    s.update(0.0f);

    const SceneNode* m = s.find("Moon");
    CHECK(m != nullptr);
    if (m) {
        const glm::vec3 wp = m->worldPosition();
        CHECK_NEAR(wp.x, 30.0f, 1e-3f);
        CHECK_NEAR(wp.y, 0.0f, 1e-3f);
        CHECK_NEAR(wp.z, 4.0f, 1e-3f);
    }
}

// GetProjectionMatrix matches glm::perspective with the camera's fov/near/far. FR-11.
TEST(projection_matrix) {
    Camera cam; // defaults: fovY 45, near 0.1, far 10000
    const float aspect = 16.0f / 9.0f;
    const glm::mat4 expected = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 10000.0f);
    CHECK(matNear(cam.GetProjectionMatrix(aspect), expected));
}

// transpose(inverse(mat3(M))) keeps a normal perpendicular to a surface tangent
// under non-uniform scale, and unit-length after renormalisation. FR-15.
TEST(normal_matrix) {
    const glm::mat4 M = glm::scale(glm::mat4(1.0f), glm::vec3(2.0f, 1.0f, 1.0f));
    const glm::mat3 N = Transform::normalMatrix(M);

    const glm::vec3 normal{1.0f, 0.0f, 0.0f};  // face normal
    const glm::vec3 tangent{0.0f, 1.0f, 0.0f}; // in-surface direction

    const glm::vec3 tN = glm::normalize(N * normal);
    const glm::vec3 tT = glm::mat3(M) * tangent;
    CHECK_NEAR(glm::dot(tN, tT), 0.0f, 1e-4f); // stays perpendicular
    CHECK_NEAR(glm::length(tN), 1.0f, 1e-4f);  // stays unit
}

// orbitAngle/spinAngle advance by speed*dt; position magnitude == orbit radius
// for a non-inclined orbit. FR-22.
TEST(orbit_step) {
    CelestialBody b;
    b.orbit.radius = 10.0f;
    b.orbit.angularSpeed = 2.0f;
    b.spin.spinSpeed = 1.0f;

    b.update(0.5f);
    CHECK_NEAR(b.orbitAngle, 1.0f, 1e-5f);
    CHECK_NEAR(b.spinAngle, 0.5f, 1e-5f);
    b.update(0.5f);
    CHECK_NEAR(b.orbitAngle, 2.0f, 1e-5f); // linear in dt

    CHECK_NEAR(glm::length(b.orbitPosition()), 10.0f, 1e-3f);
}

// apply() scales dt, returns 0 when paused; Scene::reset snaps angles to phase. FR-21/25.
TEST(time_scale) {
    TimeController t;
    t.timeScale = 10.0f;
    CHECK_NEAR(t.apply(0.1f), 1.0f, 1e-6f);
    t.paused = true;
    CHECK_NEAR(t.apply(0.1f), 0.0f, 1e-6f);

    Scene s;
    auto n = std::make_unique<SceneNode>();
    n->body.name = "X";
    n->body.orbit.phaseRad = 0.5f;
    n->body.orbitAngle = 3.0f;
    n->body.spinAngle = 2.0f;
    s.roots.push_back(std::move(n));
    s.reset();
    const SceneNode* x = s.find("X");
    CHECK(x != nullptr);
    if (x) {
        CHECK_NEAR(x->body.orbitAngle, 0.5f, 1e-6f); // back to phase offset
        CHECK_NEAR(x->body.spinAngle, 0.0f, 1e-6f);
    }
}

// 1/(c + l·d + q·d²) decreases monotonically with distance. FR-17.
TEST(attenuation) {
    Attenuation a; // defaults c=1, l=0.007, q=0.0002
    auto f = [&](float d) { return 1.0f / (a.constant + a.linear * d + a.quadratic * d * d); };
    CHECK(f(1.0f) > f(10.0f));
    CHECK(f(10.0f) > f(50.0f));
    CHECK(f(50.0f) > f(100.0f));
    CHECK(f(100.0f) > f(200.0f));
}
