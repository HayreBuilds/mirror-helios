#include "helios/scene/Material.hpp"

namespace helios {

void Material::apply(const Shader& shader, int unit) const {
    shader.setFloat("material.ambient", ambient);
    shader.setFloat("material.specularStrength", specularStrength);
    shader.setFloat("material.shininess", shininess);
    shader.setInt("uDiffuse", unit);
    if (diffuse) diffuse->bind(static_cast<unsigned int>(unit));
}

} // namespace helios
