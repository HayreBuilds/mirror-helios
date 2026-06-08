#version 460 core

// Orbit ring: a unit-radius LINE_LOOP on the ecliptic, scaled + placed into the
// parent's frame by uModel. Only the position attribute matters here. FR-04.
layout(location = 0) in vec3 aPos;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

void main() {
    gl_Position = uProjection * uView * uModel * vec4(aPos, 1.0);
}
