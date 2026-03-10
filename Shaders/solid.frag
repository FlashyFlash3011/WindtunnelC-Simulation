#version 450 core
in vec3 v_norm_w;
in vec3 v_pos_w;

uniform vec3  u_color;
uniform vec3  u_light_pos;
uniform vec3  u_cam_pos;
uniform float u_alpha;
uniform int   u_selected;

out vec4 frag_color;

void main() {
    vec3 N = normalize(v_norm_w);
    vec3 L = normalize(u_light_pos - v_pos_w);
    vec3 V = normalize(u_cam_pos   - v_pos_w);
    vec3 H = normalize(L + V);

    float ambient  = 0.15;
    float diffuse  = max(dot(N, L), 0.0) * 0.65;
    float specular = pow(max(dot(N, H), 0.0), 48.0) * 0.20;

    vec3 col = u_color * (ambient + diffuse) + vec3(specular);
    if (u_selected == 1) col = mix(col, vec3(0.25, 0.65, 1.0), 0.30);

    frag_color = vec4(col, u_alpha);
}
