#include "mesh.h"

void MeshBuilder::quad(vec3 a, vec3 b, vec3 c, vec3 e) {
    vec3 A = xf.point(a), B = xf.point(b), C = xf.point(c), E = xf.point(e), n = normalize(cross(C - A, E - B));
    uint32_t o = (uint32_t)d.v.size();
    for (vec3 p : {A, B, C, E}) d.v.push_back({p, n, color, mat});
    for (uint32_t k : {0, 1, 2, 0, 2, 3}) d.i.push_back(o + k);
}
void MeshBuilder::box(vec3 lo, vec3 hi, float h) {
    vec3 c = (lo + hi) * .5f, e = (hi - lo) * .5f; h = std::min(h, std::min(e.x, std::min(e.y, e.z)) * .95f);
    auto face = [&](vec3 p0, vec3 p1, vec3 p2, vec3 p3) { // Reihenfolge anhand der Aussenrichtung korrigieren
        vec3 n = cross(p2 - p0, p3 - p1), m = (p0 + p1 + p2 + p3) * .25f - c;
        if (dot(n, m) >= 0) quad(p0, p1, p2, p3); else quad(p3, p2, p1, p0);
    };
    for (int a = 0; a < 3; a++) {
        int u = (a + 1) % 3, v = (a + 2) % 3;
        for (int s = -1; s <= 1; s += 2) {
            auto P = [&](float su, float sv) { vec3 p; p[a] = c[a] + s * e[a]; p[u] = c[u] + su * (e[u] - h); p[v] = c[v] + sv * (e[v] - h); return p; };
            face(P(-1, -1), P(1, -1), P(1, 1), P(-1, 1));
            if (h <= 0) continue;
            for (int t = -1; t <= 1; t += 2) { // Fase zwischen Achse a und u
                auto Q = [&](bool onA, float sv) { vec3 p; p[a] = c[a] + s * (e[a] - (onA ? 0 : h)); p[u] = c[u] + t * (e[u] - (onA ? h : 0)); p[v] = c[v] + sv * (e[v] - h); return p; };
                face(Q(true, -1), Q(true, 1), Q(false, 1), Q(false, -1));
            }
        }
    }
    if (h > 0) for (int s = 0; s < 8; s++) {
        vec3 g(s & 1 ? 1.f : -1.f, s & 2 ? 1.f : -1.f, s & 4 ? 1.f : -1.f), p[3];
        for (int a = 0; a < 3; a++) for (int k = 0; k < 3; k++) p[a][k] = c[k] + g[k] * (e[k] - (k == a ? 0 : h));
        if (dot(cross(p[1] - p[0], p[2] - p[0]), g) < 0) std::swap(p[1], p[2]);
        vec3 n = normalize(xf.dir(g)); uint32_t o = (uint32_t)d.v.size();
        for (auto& q : p) { d.v.push_back({xf.point(q), n, color, mat}); }
        d.i.insert(d.i.end(), {o, o + 1, o + 2});
    }
}
void MeshBuilder::cyl(vec3 a, vec3 b, float r0, float r1, int seg, bool caps) {
    vec3 ax = normalize(b - a), t = fabsf(ax.y) < .9f ? vec3(0, 1, 0) : vec3(1, 0, 0), u = normalize(cross(t, ax)), w = cross(ax, u);
    float sl = (r0 - r1) / std::max(length(b - a), 1e-5f); uint32_t o = (uint32_t)d.v.size();
    for (int i = 0; i <= seg; i++) {
        float g = 2 * PI * i / seg; vec3 r = u * cosf(g) + w * sinf(g), n = normalize(xf.dir(normalize(r + ax * sl)));
        d.v.push_back({xf.point(a + r * r0), n, color, mat}); d.v.push_back({xf.point(b + r * r1), n, color, mat});
    }
    for (int i = 0; i < seg; i++) { uint32_t k = o + i * 2; d.i.insert(d.i.end(), {k, k + 2, k + 1, k + 1, k + 2, k + 3}); }
    if (caps) for (int s = 0; s < 2; s++) {
        vec3 c = s ? b : a, n = normalize(xf.dir(s ? ax : -ax)); float r = s ? r1 : r0; if (r <= 0) continue;
        uint32_t k = (uint32_t)d.v.size(); d.v.push_back({xf.point(c), n, color, mat});
        for (int i = 0; i <= seg; i++) { float g = 2 * PI * i / seg; d.v.push_back({xf.point(c + (u * cosf(g) + w * sinf(g)) * r), n, color, mat}); }
        for (int i = 0; i < seg; i++) { if (s) d.i.insert(d.i.end(), {k, k + 1 + i, k + 2 + i}); else d.i.insert(d.i.end(), {k, k + 2 + i, k + 1 + i}); }
    }
}
void MeshBuilder::sphere(vec3 c, float r, int seg) {
    uint32_t o = (uint32_t)d.v.size(); int st = seg / 2;
    for (int j = 0; j <= st; j++) for (int i = 0; i <= seg; i++) {
        float a = PI * j / st, b = 2 * PI * i / seg; vec3 n(sinf(a) * cosf(b), cosf(a), sinf(a) * sinf(b));
        d.v.push_back({xf.point(c + n * r), normalize(xf.dir(n)), color, mat});
    }
    for (int j = 0; j < st; j++) for (int i = 0; i < seg; i++) { uint32_t k = o + j * (seg + 1) + i, m = k + seg + 1; d.i.insert(d.i.end(), {k, k + 1, m, k + 1, m + 1, m}); }
}
void MeshBuilder::append(const MeshData<Vertex>& m) {
    uint32_t o = (uint32_t)d.v.size();
    for (auto v : m.v) { v.p = xf.point(v.p); v.n = normalize(xf.dir(v.n)); d.v.push_back(v); }
    for (auto k : m.i) d.i.push_back(o + k);
}

float smin(float a, float b, float k) { float h = std::max(k - fabsf(a - b), 0.f) / k; return std::min(a, b) - h * h * k * .25f; }
float sdCapsule(vec3 p, vec3 a, vec3 b, float ra, float rb) { vec3 pa = p - a, ba = b - a; float h = sat(dot(pa, ba) / dot(ba, ba)); return length(pa - ba * h) - mix(ra, rb, h); }
float sdEllipsoid(vec3 p, vec3 c, vec3 r) { vec3 q = p - c, a(q.x / r.x, q.y / r.y, q.z / r.z), b(a.x / r.x, a.y / r.y, a.z / r.z); float k0 = length(a), k1 = length(b); return k1 < 1e-6f ? -std::min(r.x, std::min(r.y, r.z)) : k0 * (k0 - 1) / k1; }

void surfaceNets(const Sdf& f, vec3 lo, vec3 hi, float cell, std::vector<vec3>& pos, std::vector<vec3>& nrm, std::vector<uint32_t>& idx) {
    int n[3]; for (int k = 0; k < 3; k++) n[k] = (int)ceilf((hi[k] - lo[k]) / cell) + 1;
    auto at = [&](int x, int y, int z) { return (size_t)z * n[1] * n[0] + (size_t)y * n[0] + x; };
    std::vector<float> g((size_t)n[0] * n[1] * n[2]); std::vector<uint32_t> id(g.size(), ~0u);
    for (int z = 0; z < n[2]; z++) for (int y = 0; y < n[1]; y++) for (int x = 0; x < n[0]; x++) g[at(x, y, z)] = f(lo + vec3((float)x, (float)y, (float)z) * cell);
    for (int z = 0; z + 1 < n[2]; z++) for (int y = 0; y + 1 < n[1]; y++) for (int x = 0; x + 1 < n[0]; x++) {
        float c[8]; int in = 0; for (int k = 0; k < 8; k++) { c[k] = g[at(x + (k & 1), y + (k >> 1 & 1), z + (k >> 2))]; in += c[k] < 0; }
        if (!in || in == 8) continue;
        vec3 s; int cnt = 0;
        for (int a = 0; a < 8; a++) for (int b = 0; b < 3; b++) { int e = a | (1 << b); if (e == a || (c[a] < 0) == (c[e] < 0)) continue; float t = c[a] / (c[a] - c[e]); vec3 p((float)(a & 1), (float)(a >> 1 & 1), (float)(a >> 2)); p[b] += t; s += p; cnt++; }
        vec3 p = lo + (vec3((float)x, (float)y, (float)z) + s / (float)cnt) * cell; id[at(x, y, z)] = (uint32_t)pos.size(); pos.push_back(p);
        float e = cell * .5f; nrm.push_back(normalize(vec3(f(p + vec3(e, 0, 0)) - f(p - vec3(e, 0, 0)), f(p + vec3(0, e, 0)) - f(p - vec3(0, e, 0)), f(p + vec3(0, 0, e)) - f(p - vec3(0, 0, e)))));
    }
    for (int z = 1; z + 1 < n[2]; z++) for (int y = 1; y + 1 < n[1]; y++) for (int x = 1; x + 1 < n[0]; x++) {
        bool s = g[at(x, y, z)] < 0;
        for (int a = 0; a < 3; a++) {
            int q[3] = {x, y, z}; q[a]++; if (s == (g[at(q[0], q[1], q[2])] < 0)) continue;
            int u = (a + 1) % 3, v = (a + 2) % 3; uint32_t w[4]; const int du[4] = {-1, 0, 0, -1}, dv[4] = {-1, -1, 0, 0}; bool ok = true;
            for (int k = 0; k < 4; k++) { int r[3] = {x, y, z}; r[u] += du[k]; r[v] += dv[k]; w[k] = id[at(r[0], r[1], r[2])]; ok &= w[k] != ~0u; }
            if (!ok) continue; if (!s) std::swap(w[1], w[3]);
            idx.insert(idx.end(), {w[0], w[1], w[2], w[0], w[2], w[3]});
        }
    }
}
