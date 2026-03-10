#version 450 core
layout(location=0) in vec3 a_pos;
layout(location=1) in vec3 a_normal;

uniform mat4 u_mvp;
uniform mat4 u_model;
uniform mat3 u_normal_mat;

out vec3 v_norm_w;
out vec3 v_pos_w;

void main() {
    vec4 wp   = u_model * vec4(a_pos, 1.0);
    v_pos_w   = wp.xyz;
    v_norm_w  = normalize(u_normal_mat * a_normal);
    gl_Position = u_mvp * vec4(a_pos, 1.0);
}
