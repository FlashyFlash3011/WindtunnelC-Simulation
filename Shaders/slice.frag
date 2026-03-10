#version 450 core

layout(std430, binding=2) buffer Macro { vec4  macro_vel_rho[]; };
layout(std430, binding=3) buffer Flags { uint  flags[]; };
layout(std430, binding=5) buffer Vort  { float vorticity[]; };

layout(std140, binding=0) uniform LBMParams {
    ivec4 grid_size;
    vec4  params;
    vec4  inflow;
    vec4  domain;
};

in  vec3 v_world_pos;
out vec4 frag_color;

uniform int   u_field;      // 0=velocity, 1=pressure, 2=vorticity
uniform float u_min_val;
uniform float u_max_val;

const uint FLAG_SOLID = 1u;

int flat3(ivec3 p) {
    p = clamp(p, ivec3(0), grid_size.xyz - 1);
    return p.x + p.y * grid_size.x + p.z * grid_size.x * grid_size.y;
}

vec3 turbo(float t) {
    t = clamp(t, 0.0, 1.0);
    const vec3 c[6] = vec3[6](
        vec3(0.190, 0.072, 0.232),
        vec3(0.251, 0.398, 0.979),
        vec3(0.124, 0.733, 0.768),
        vec3(0.565, 0.928, 0.302),
        vec3(0.993, 0.496, 0.049),
        vec3(0.490, 0.013, 0.013)
    );
    float s  = t * 5.0;
    int   lo = clamp(int(floor(s)), 0, 4);
    return mix(c[lo], c[lo+1], s - float(lo));
}

float sampleScalar(vec3 gpos) {
    gpos = clamp(gpos, vec3(0.5), vec3(grid_size.xyz) - vec3(0.5));
    ivec3 i0   = clamp(ivec3(floor(gpos - 0.5)), ivec3(0), grid_size.xyz - ivec3(2));
    vec3  frac = clamp(fract(gpos - 0.5), vec3(0.0), vec3(1.0));

    float s[8];
    for (int dz=0; dz<2; dz++)
    for (int dy=0; dy<2; dy++)
    for (int dx=0; dx<2; dx++) {
        int idx = flat3(i0 + ivec3(dx,dy,dz));
        float val;
        if      (u_field == 0) val = length(macro_vel_rho[idx].xyz);
        else if (u_field == 1) val = macro_vel_rho[idx].w / 3.0;
        else                   val = vorticity[idx];
        s[dz*4 + dy*2 + dx] = val;
    }

    float s00 = mix(s[0], s[1], frac.x);
    float s10 = mix(s[2], s[3], frac.x);
    float s01 = mix(s[4], s[5], frac.x);
    float s11 = mix(s[6], s[7], frac.x);
    return mix(mix(s00, s10, frac.y), mix(s01, s11, frac.y), frac.z);
}

void main() {
    // World → grid coords
    vec3 gpos = v_world_pos / domain.xyz * vec3(grid_size.xyz);

    if (any(lessThan(gpos, vec3(0.0))) || any(greaterThanEqual(gpos, vec3(grid_size.xyz)))) discard;

    int cidx = flat3(ivec3(floor(gpos)));
    if (flags[cidx] == FLAG_SOLID) {
        frag_color = vec4(0.25, 0.25, 0.30, 0.9);
        return;
    }

    float val   = sampleScalar(gpos);
    float range = max(u_max_val - u_min_val, 1e-6);
    float t     = (val - u_min_val) / range;

    frag_color = vec4(turbo(t), 0.82);
}
