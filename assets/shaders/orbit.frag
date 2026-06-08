#version 460 core

// Faint, flat-coloured orbit line drawn in the transparent pass with blending on
// (FR-04). No lighting — these are guide lines, not geometry.
uniform vec3 uColor;
uniform float uAlpha;

out vec4 FragColor;

void main() {
    FragColor = vec4(uColor, uAlpha);
}
