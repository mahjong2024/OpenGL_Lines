#version 330 core

layout(location = 0) in vec3 a_position;
layout(location = 1) in float a_side;

uniform mat4 u_viewProjection;

out float v_side;

void main() {
    gl_Position = u_viewProjection * vec4(a_position, 1.0);
    v_side = a_side;
}
