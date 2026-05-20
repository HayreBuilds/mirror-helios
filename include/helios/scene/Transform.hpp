#pragma once
#include <glm/gtc/quaternion.hpp>
#include <glm/mat3x3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

namespace helios {

// Translation/rotation/scale stored separately; getModelMatrix() composes them
// as T * R * S. normalMatrix() yields the inverse-transpose of the upper 3x3 so
// non-uniform scale still produces correct normals (docs/05, FR-12/23/15).
class Transform {
public:
    glm::vec3 position{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f}; // identity (w,x,y,z)
    glm::vec3 scale{1.0f};

    glm::mat4 getModelMatrix() const;

    // Post-multiplies the current rotation by a rotation of `radians` about `axis`.
    void rotate(const glm::vec3& axis, float radians);

    // transpose(inverse(mat3(world))) — pass the *world* matrix (FR-15).
    static glm::mat3 normalMatrix(const glm::mat4& world);
};

} // namespace helios
