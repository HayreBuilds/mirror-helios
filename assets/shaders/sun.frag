#version 460 core

// The Sun is emissive: it ignores scene lighting and *is* the light source
// (docs/04 §4.3, FR-01). A faint Fresnel rim hints at a corona.
in vec2 vUV;
in vec3 vNormal;
in vec3 vWorldPos;

uniform sampler2D uDiffuse;
uniform float uEmissiveStrength;
uniform vec3 uViewPos;

out vec4 FragColor;

void main() {
    vec3 base = texture(uDiffuse, vUV).rgb; // linear

    vec3 N = normalize(vNormal);
    vec3 Vd = normalize(uViewPos - vWorldPos);
    float fresnel = pow(1.0 - max(dot(N, Vd), 0.0), 3.0);

    vec3 color = base * uEmissiveStrength + vec3(1.0, 0.55, 0.15) * fresnel * 0.8;
    color = pow(color, vec3(1.0 / 2.2)); // gamma encode for display
    FragColor = vec4(color, 1.0);
}
