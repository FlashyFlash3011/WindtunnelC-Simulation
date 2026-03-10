#version 450 core

layout(location=0) in vec2 a_quad;  // [-1,1]^2 unit quad

uniform mat4 u_model;  // positions and scales the quad in world space
uniform mat4 u_vp;

out vec3 v_world_pos;

void main() {
    vec4 world = u_model * vec4(a_quad, 0.0, 1.0);
    v_world_pos = world.xyz;
    gl_Position = u_vp * world;
}
