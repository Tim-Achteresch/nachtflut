#include "ragdoll.h"
#include <algorithm>
static const int L[][2] = {{0, 1}, {1, 3}, {1, 6}, {3, 6}, {0, 9}, {0, 12}, {9, 12}, {3, 9}, {6, 12}, {3, 12}, {6, 9}, {1, 2}, {2, 3}, {2, 6}, {3, 4}, {4, 5}, {6, 7}, {7, 8}, {9, 10}, {10, 11}, {12, 13}, {13, 14}, {1, 9}, {1, 12}};
constexpr int LN = sizeof L / sizeof *L; static const float R[RP] = {.13f, .10f, .105f, .09f, .055f, .045f, .09f, .055f, .045f, .11f, .065f, .055f, .11f, .065f, .055f};
void Ragdoll::start(const vec3* s, const mat4* sk, int n, float sc, vec3 v) { scale = sc; t = acc = 0; sleep = false; for (int i = 0; i < RP; i++) { p[i] = p0[i] = s[i]; q[i] = s[i] - v * (1 / 120.f); } for (int k = 0; k < LN; k++) len[k] = length(p[L[k][0]] - p[L[k][1]]); for (int i = 0; i < n; i++) skin0[i] = sk[i]; }
void Ragdoll::step(float dt, const World& w) {
    if (sleep) return; t += dt; acc = std::min(acc + dt, 4 / 120.f); const float h = 1 / 120.f; float g[RP]; for (int i = 0; i < RP; i++) g[i] = w.ground(p[i].x, p[i].z, p[i].y + .05f, .28f) + R[i] * scale;
    while (acc >= h) { acc -= h; for (int i = 0; i < RP; i++) { vec3 v = (p[i] - q[i]) * .994f; float l = length(v); if (l > .16f) v = v * (.16f / l); q[i] = p[i]; p[i] += v + vec3(0, -9.81f * h * h, 0); }
        for (int it = 0; it < 7; it++) { for (int k = 0; k < LN; k++) { vec3 &a = p[L[k][0]], &b = p[L[k][1]]; vec3 d = b - a; float l = length(d); if (l < 1e-5f) continue; d = d * ((l - len[k]) / l * .5f); a += d; b -= d; }
            auto apart = [&](int a, int b, float m) { vec3 d = p[b] - p[a]; float l = length(d); if (l < m && l > 1e-5f) { d = d * ((l - m) / l * .5f); p[a] += d; p[b] -= d; } }; float s = scale; apart(3, 5, .26f * s); apart(6, 8, .26f * s); apart(9, 11, .42f * s); apart(12, 14, .42f * s); apart(10, 13, .15f * s); apart(11, 14, .13f * s); apart(4, 0, .20f * s); apart(7, 0, .20f * s); apart(10, 1, .34f * s); apart(13, 1, .34f * s); apart(2, 0, .50f * s); apart(5, 0, .17f * s); apart(8, 0, .17f * s);
            for (int i = 0; i < RP; i++) if (p[i].y < g[i]) p[i].y = g[i]; }
        for (int i = 0; i < RP; i++) if (p[i].y <= g[i] + .002f) { q[i].x = mix(q[i].x, p[i].x, .22f); q[i].z = mix(q[i].z, p[i].z, .22f); q[i].y = mix(q[i].y, p[i].y, .75f); } }
    for (int i = 0; i < RP; i++) { vec3 a = p[i]; a.y -= .06f; vec3 b = a; w.push(b, R[i] * scale, .12f, .10f, false); vec3 d(b.x - a.x, 0, b.z - a.z); if (length(d) > 1e-4f) { p[i] += d; q[i].x = mix(q[i].x + d.x, p[i].x, .6f); q[i].z = mix(q[i].z + d.z, p[i].z, .6f); } }
    float m = 0; for (int i = 0; i < RP; i++) m = std::max(m, length(p[i] - q[i]) * 120); if ((t > 1.f && m < .10f) || t > 7) sleep = true;
}
static mat4 frame(vec3 up, vec3 side) { up = normalize(up); vec3 z = normalize(cross(side, up)), x = cross(up, z); mat4 r; r.m[0] = x.x; r.m[1] = x.y; r.m[2] = x.z; r.m[4] = up.x; r.m[5] = up.y; r.m[6] = up.z; r.m[8] = z.x; r.m[9] = z.y; r.m[10] = z.z; return r; }
static mat4 transp(const mat4& a) { mat4 r; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.m[i * 4 + j] = a.m[j * 4 + i]; return r; }
static vec3 rot(const mat4& a, vec3 v) { return {a.m[0] * v.x + a.m[4] * v.y + a.m[8] * v.z, a.m[1] * v.x + a.m[5] * v.y + a.m[9] * v.z, a.m[2] * v.x + a.m[6] * v.y + a.m[10] * v.z}; }
static mat4 arc(vec3 a, vec3 b) { // kuerzeste Drehung a -> b
    a = normalize(a); b = normalize(b); vec3 v = cross(a, b); float c = dot(a, b); mat4 r; if (c < -.9995f) { vec3 k = normalize(cross(a, fabsf(a.y) < .9f ? vec3(0, 1, 0) : vec3(1, 0, 0))); for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.m[j * 4 + i] = 2 * k[i] * k[j] - (i == j); return r; }
    float k = 1 / (1 + c); r.m[0] = c + v.x * v.x * k; r.m[1] = v.x * v.y * k + v.z; r.m[2] = v.x * v.z * k - v.y; r.m[4] = v.x * v.y * k - v.z; r.m[5] = c + v.y * v.y * k; r.m[6] = v.y * v.z * k + v.x; r.m[8] = v.x * v.z * k + v.y; r.m[9] = v.y * v.z * k - v.x; r.m[10] = c + v.z * v.z * k; return r;
}
void Ragdoll::apply(mat4* skin, int n, const int* grp) const {
    mat4 D[RP]; int A[RP]; for (int i = 0; i < RP; i++) A[i] = i; auto lim = [&](int from, int to, const mat4& par) { vec3 a = rot(par, p0[to] - p0[from]); return arc(a, p[to] - p[from]) * par; };
    mat4 P = frame(p[1] - p[0], p[12] - p[9]) * transp(frame(p0[1] - p0[0], p0[12] - p0[9])), C = frame(p[1] - p[0], p[6] - p[3]) * transp(frame(p0[1] - p0[0], p0[6] - p0[3])); D[0] = P; D[1] = C; D[2] = lim(1, 2, C);
    for (int s = 0; s < 2; s++) { int a = 3 + s * 3, l = 9 + s * 3; D[a] = lim(a, a + 1, C); D[a + 1] = lim(a + 1, a + 2, D[a]); D[a + 2] = D[a + 1]; D[l] = lim(l, l + 1, P); D[l + 1] = lim(l + 1, l + 2, D[l]); D[l + 2] = D[l + 1]; } A[2] = 1;
    for (int b = 0; b < n; b++) { int g = grp[b]; skin[b] = translate(p[A[g]]) * D[g] * translate(-p0[A[g]]) * skin0[b]; }
}
