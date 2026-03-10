#version 450 core

in float v_speed;
in float v_age_t;

uniform float u_max_speed;

out vec4 frag_color;

// Turbo colormap (6-stop piecewise linear)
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
    int   lo = int(floor(s));
    lo       = clamp(lo, 0, 4);
    return mix(c[lo], c[lo+1], s - float(lo));
}

void main() {
    vec2  pc   = gl_PointCoord - vec2(0.5);
    float dist = dot(pc, pc) * 4.0;   // 0..1 at edge
    if (dist > 1.0) discard;

    float alpha = (1.0 - dist);
    alpha *= alpha;
    alpha *= (1.0 - v_age_t * 0.6);

    float t     = clamp(v_speed / max(u_max_speed, 1e-5), 0.0, 1.0);
    vec3  color = turbo(t);

    frag_color = vec4(color, alpha * 0.85);
}
