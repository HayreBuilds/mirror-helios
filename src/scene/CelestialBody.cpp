#include "helios/scene/CelestialBody.hpp"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace helios {

void CelestialBody::update(float simDt) {
    orbitAngle += orbit.angularSpeed * simDt;
    spinAngle += spin.spinSpeed * simDt;
}

glm::vec3 CelestialBody::orbitPosition() const {
    const float a = orbitAngle;
    const float incl = orbit.inclinationRad;
    return glm::vec3(orbit.radius * std::cos(a),
                     orbit.radius * std::sin(a) * std::sin(incl),
                     orbit.radius * std::sin(a) * std::cos(incl));
}

glm::mat4 CelestialBody::orbitFrame() const {
    return glm::translate(glm::mat4(1.0f), orbitPosition());
}

glm::mat4 CelestialBody::selfTransform() const {
    glm::mat4 tilt = glm::rotate(glm::mat4(1.0f), spin.axialTiltRad, glm::vec3(0.0f, 0.0f, 1.0f));
    glm::mat4 spinM = glm::rotate(glm::mat4(1.0f), spinAngle, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 scaleM = glm::scale(glm::mat4(1.0f), glm::vec3(renderRadius));
    return tilt * spinM * scaleM;
}

} // namespace helios
