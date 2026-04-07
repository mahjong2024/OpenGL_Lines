#version 330 core

in float v_side;

uniform sampler2D u_gaussianTexture;
uniform vec4 u_color;

out vec4 fragColor;

void main() {
    float distanceFromCenter = clamp(abs(v_side), 0.0, 1.0);
    float alpha = texture(u_gaussianTexture, vec2(distanceFromCenter, 0.5)).r;
    fragColor = vec4(u_color.rgb, u_color.a * alpha);
}
