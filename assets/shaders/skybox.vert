#version 460 core

// Skybox: the cube's local position is the sampling direction. The view matrix is
// stripped of translation so the box stays centred on the camera, and the .xyww
// trick forces depth to the far plane (z=w → gl_FragDepth=1) so it only fills
// pixels the scene didn't already cover (drawn with GL_LEQUAL). FR-05.
layout(location = 0) in vec3 aPos;

uniform mat4 uView;       // already stripped to mat4(mat3(view)) on the CPU
uniform mat4 uProjection;

out vec3 vDir;

void main() {
    vDir = aPos;
    vec4 pos = uProjection * uView * vec4(aPos, 1.0);
    gl_Position = pos.xyww;
}
