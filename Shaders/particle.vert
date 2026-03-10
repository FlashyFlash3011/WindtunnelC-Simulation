#version 450 core

layout(std430, binding=4) buffer Particles { vec4 particle_data[]; };

layout(std140, binding=0) uniform LBMParams {
    ivec4 grid_size;
    vec4  params;
    vec4  inflow;
    vec4  domain;
};

uniform mat4  u_mvp;
uniform int   u_count;

out float v_speed;
out float v_age_t;

void main() {
    int id = gl_VertexID;
    if (id >= u_count) {
        gl_Position = vec4(10.0, 10.0, 10.0, 1.0);
        gl_PointSize = 0.0;
        v_speed = 0.0; v_age_t = 0.0;
        return;
    }

    vec4 pos_age = particle_data[2*id];
    vec4 vel_pad = particle_data[2*id+1];

    // Grid coords → world coords
    vec3 worldPos = pos_age.xyz / vec3(grid_size.xyz) * domain.xyz;

    gl_Position  = u_mvp * vec4(worldPos, 1.0);
    gl_PointSize = 3.0;

    v_speed = length(vel_pad.xyz);
    v_age_t = clamp(pos_age.w / 5.0, 0.0, 1.0);
}
