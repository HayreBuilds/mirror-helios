#version 460 core

// Blinn-Phong lit surface (docs/04 §4). Lighting is done in linear space; the
// diffuse map is an sRGB texture (linearised on sample). There is no sRGB
// default framebuffer yet, so we gamma-encode at the end (matches M1).
in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vUV;

uniform sampler2D uDiffuse;

struct MaterialParams {
    float ambient;          // night-side floor (FR-16)
    float specularStrength; // FR-19
    float shininess;
};
uniform MaterialParams material;

uniform vec3 uLightPos;   // Sun position (world origin) — FR-14
uniform vec3 uLightColor; // Sun radiance (color * intensity)
uniform vec3 uViewPos;    // camera world position — FR-18

uniform float uAttConstant;
uniform float uAttLinear;
uniform float uAttQuadratic;

uniform bool uLightingEnabled;
uniform bool uAttenuationEnabled;

out vec4 FragColor;

void main() {
    vec3 texColor = texture(uDiffuse, vUV).rgb; // linear albedo

    vec3 color;
    if (!uLightingEnabled) {
        color = texColor;
    } else {
        vec3 N = normalize(vNormal);
        vec3 L = normalize(uLightPos - vWorldPos);
        vec3 Vd = normalize(uViewPos - vWorldPos);
        vec3 H = normalize(L + Vd); // Blinn half-vector

        float dist = length(uLightPos - vWorldPos);
        float atten = 1.0;
        if (uAttenuationEnabled)
            atten = 1.0 / (uAttConstant + uAttLinear * dist + uAttQuadratic * dist * dist);

        // Ambient is the night-side floor; it is NOT attenuated so the dark side
        // never goes fully black (FR-16).
        vec3 ambient = material.ambient * texColor;

        float diff = max(dot(N, L), 0.0); // crisp terminator (FR-15/16)
        vec3 diffuse = diff * texColor * uLightColor;

        // Gate specular on the lit hemisphere so it can't bleed past the
        // terminator onto the night side.
        float spec = (diff > 0.0) ? pow(max(dot(N, H), 0.0), material.shininess) : 0.0;
        vec3 specular = material.specularStrength * spec * uLightColor;

        color = ambient + atten * (diffuse + specular); // FR-17/20
    }

    color = pow(color, vec3(1.0 / 2.2)); // gamma encode for display
    FragColor = vec4(color, 1.0);
}
