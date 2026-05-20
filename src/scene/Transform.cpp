#include "helios/scene/Transform.hpp"

#include <glm/gtc/matrix_transform.hpp>

namespace helios {

glm::mat4 Transform::getModelMatrix() const {
    glm::mat4 t = glm::translate(glm::mat4(1.0f), position);
    glm::mat4 r = glm::mat4_cast(rotation);
    glm::mat4 s = glm::scale(glm::mat4(1.0f), scale);
    return t * r * s;
}

void Transform::rotate(const glm::vec3& axis, float radians) {
    rotation = glm::normalize(glm::angleAxis(radians, glm::normalize(axis)) * rotation);
}

glm::mat3 Transform::normalMatrix(const glm::mat4& world) {
    return glm::transpose(glm::inverse(glm::mat3(world)));
}

} // namespace helios
