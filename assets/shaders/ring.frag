#version 460 core

// Ring surface: a textured, transparent band lit softly by the Sun. The ring is
// flat and seen from both sides, so the diffuse term is two-sided (abs dot). The
// RGBA map carries the band structure in rgb and the gaps (Cassini division,
// fading edges) in alpha. Drawn in the transparent pass, depth-write off. FR-07/35.
in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vUV;

uniform sampler2D uRing;
uniform vec3 uLightPos;
uniform vec3 uLightColor;

out vec4 FragColor;

void main() {
    vec4 tex = texture(uRing, vUV); // linear rgb + alpha

    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightPos - vWorldPos);
    float lambert = abs(dot(N, L)); // two-sided: both faces catch the Sun

    vec3 color = tex.rgb * uLightColor * (0.35 + 0.65 * lambert);
    color = pow(color, vec3(1.0 / 2.2)); // gamma encode
    FragColor = vec4(color, tex.a);
}
