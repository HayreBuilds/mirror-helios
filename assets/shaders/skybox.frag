#version 460 core

// Samples the starfield cubemap along the interpolated view direction. The map is
// stored sRGB (linearised on sample), so we gamma-encode for the display, matching
// the other passes (there is no sRGB default framebuffer yet). FR-05.
in vec3 vDir;

uniform samplerCube uSkybox;

out vec4 FragColor;

void main() {
    vec3 color = texture(uSkybox, normalize(vDir)).rgb; // linear
    color = pow(color, vec3(1.0 / 2.2));                // gamma encode
    FragColor = vec4(color, 1.0);
}
