// Packt Bilder in die Blockformate der Grafikkarte (BC1, BC3, BC5). Laeuft auf jedem Arbeiter-Thread, ohne OpenGL.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace pack {
inline uint16_t to565(const float* c) { auto q = [](float v, int m) { return (int)std::clamp(v * m / 255.f + .5f, 0.f, (float)m); }; return (uint16_t)(q(c[0], 31) << 11 | q(c[1], 63) << 5 | q(c[2], 31)); }
inline void from565(uint16_t v, float* c) { int r = v >> 11, g = v >> 5 & 63, b = v & 31; c[0] = float(r << 3 | r >> 2); c[1] = float(g << 2 | g >> 4); c[2] = float(b << 3 | b >> 2); }
// p: 16 Punkte RGBA. Achse der staerksten Streuung, danach einmal nach kleinsten Quadraten nachziehen
inline void bc1(const uint8_t* p, uint8_t* o) {
    float x[16][3], m[3]{}; for (int i = 0; i < 16; i++) for (int k = 0; k < 3; k++) m[k] += x[i][k] = p[i * 4 + k]; for (float& v : m) v /= 16;
    float c[6]{}; for (auto& q : x) { float r = q[0] - m[0], g = q[1] - m[1], b = q[2] - m[2]; c[0] += r * r; c[1] += r * g; c[2] += r * b; c[3] += g * g; c[4] += g * b; c[5] += b * b; }
    float a[3] = {1, 1, 1}; { int k = c[0] > c[3] ? (c[0] > c[5] ? 0 : 2) : (c[3] > c[5] ? 1 : 2); const float R[3][3] = {{c[0], c[1], c[2]}, {c[1], c[3], c[4]}, {c[2], c[4], c[5]}}; for (int j = 0; j < 3; j++) a[j] = R[k][j]; }
    for (int t = 0; t < 4; t++) { float r = a[0] * c[0] + a[1] * c[1] + a[2] * c[2], g = a[0] * c[1] + a[1] * c[3] + a[2] * c[4], b = a[0] * c[2] + a[1] * c[4] + a[2] * c[5], n = std::max({std::fabs(r), std::fabs(g), std::fabs(b)}); if (n < 1e-6f) break; a[0] = r / n; a[1] = g / n; a[2] = b / n; }
    float aa = a[0] * a[0] + a[1] * a[1] + a[2] * a[2], lo = 1e9f, hi = -1e9f; if (aa < 1e-9f) { a[0] = a[1] = a[2] = 1; aa = 3; } for (auto& q : x) { float t = ((q[0] - m[0]) * a[0] + (q[1] - m[1]) * a[1] + (q[2] - m[2]) * a[2]) / aa; lo = std::min(lo, t); hi = std::max(hi, t); }
    float e0[3], e1[3]; for (int k = 0; k < 3; k++) { e0[k] = m[k] + a[k] * (hi - (hi - lo) / 32); e1[k] = m[k] + a[k] * (lo + (hi - lo) / 32); }
    float best = 1e30f; uint16_t b0 = 0, b1 = 0; uint32_t bi = 0;
    for (int pass = 0; pass < 3; pass++) {
        uint16_t u = to565(e0), v = to565(e1); if (u < v) { std::swap(u, v); for (int k = 0; k < 3; k++) std::swap(e0[k], e1[k]); } float P[4][3]; from565(u, P[0]); from565(v, P[1]); for (int k = 0; k < 3; k++) { P[2][k] = (2 * P[0][k] + P[1][k]) / 3; P[3][k] = (P[0][k] + 2 * P[1][k]) / 3; }
        float err = 0; uint32_t idx = 0; static const float W[4] = {1, 0, 2 / 3.f, 1 / 3.f}; float A = 0, B = 0, C = 0, X[3]{}, Y[3]{};
        for (int i = 0; i < 16; i++) { int bk = 0; float bd = 1e30f; for (int k = 0; k < (u == v ? 1 : 4); k++) { float r = x[i][0] - P[k][0], g = x[i][1] - P[k][1], b = x[i][2] - P[k][2], d = r * r + g * g + b * b; if (d < bd) { bd = d; bk = k; } } err += bd; idx |= (uint32_t)bk << (2 * i); float w = W[bk], z = 1 - w; A += w * w; B += w * z; C += z * z; for (int k = 0; k < 3; k++) { X[k] += w * x[i][k]; Y[k] += z * x[i][k]; } }
        if (err < best) { best = err; b0 = u; b1 = v; bi = idx; } else break; float D = A * C - B * B; if (err < 1 || std::fabs(D) < 1e-4f) break; for (int k = 0; k < 3; k++) { e0[k] = std::clamp((X[k] * C - Y[k] * B) / D, 0.f, 255.f); e1[k] = std::clamp((Y[k] * A - X[k] * B) / D, 0.f, 255.f); }
    }
    memcpy(o, &b0, 2); memcpy(o + 2, &b1, 2); memcpy(o + 4, &bi, 4);
}
inline void bc4(const uint8_t* p, int ch, uint8_t* o) { // ein Kanal, acht Stufen
    int lo = 255, hi = 0; for (int i = 0; i < 16; i++) { int v = p[i * 4 + ch]; lo = std::min(lo, v); hi = std::max(hi, v); } o[0] = (uint8_t)hi; o[1] = (uint8_t)lo; uint64_t b = 0; if (hi > lo) { const float s = 7.f / (hi - lo); for (int i = 0; i < 16; i++) { int t = (int)((hi - p[i * 4 + ch]) * s + .5f); b |= (uint64_t)(t == 0 ? 0 : t == 7 ? 1 : t + 1) << (3 * i); } } for (int i = 0; i < 6; i++) o[2 + i] = uint8_t(b >> (8 * i));
}
enum Kind { BC1, BC3, BC5 };
inline std::vector<uint8_t> level(const std::vector<uint8_t>& px, int w, int h, Kind k) {
    const int bw = std::max(1, (w + 3) / 4), bh = std::max(1, (h + 3) / 4), z = k == BC1 ? 8 : 16; std::vector<uint8_t> o((size_t)bw * bh * z); uint8_t* d = o.data(); uint8_t b[64];
    for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++, d += z) { for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) memcpy(b + (j * 4 + i) * 4, &px[((size_t)std::min(h - 1, y * 4 + j) * w + std::min(w - 1, x * 4 + i)) * 4], 4); if (k == BC5) { bc4(b, 0, d); bc4(b, 1, d + 8); } else if (k == BC3) { bc4(b, 3, d); bc1(b, d + 8); } else bc1(b, d); }
    return o;
}
inline std::vector<uint8_t> half(const std::vector<uint8_t>& s, int w, int h, bool gamma) { // naechste Mip-Stufe, Farben in linearem Licht gemittelt
    static const struct T { float in[256]; uint8_t out[4097]; T() { for (int i = 0; i < 256; i++) { float v = i / 255.f; in[i] = v <= .04045f ? v / 12.92f : std::pow((v + .055f) / 1.055f, 2.4f); } for (int i = 0; i <= 4096; i++) { float v = i / 4096.f; out[i] = (uint8_t)(255 * (v <= .0031308f ? v * 12.92f : 1.055f * std::pow(v, 1 / 2.4f) - .055f) + .5f); } } } t;
    int W = std::max(1, w / 2), H = std::max(1, h / 2); std::vector<uint8_t> o((size_t)W * H * 4); for (int y = 0; y < H; y++) { const uint8_t *a = &s[(size_t)std::min(h - 1, y * 2) * w * 4], *b = &s[(size_t)std::min(h - 1, y * 2 + 1) * w * 4]; uint8_t* d = &o[(size_t)y * W * 4]; for (int x = 0; x < W; x++, d += 4) { int i = std::min(w - 1, x * 2) * 4, j = std::min(w - 1, x * 2 + 1) * 4; for (int k = 0; k < 4; k++) if (gamma && k < 3) d[k] = t.out[(int)((t.in[a[i + k]] + t.in[a[j + k]] + t.in[b[i + k]] + t.in[b[j + k]]) * 1024 + .5f)]; else d[k] = uint8_t((a[i + k] + a[j + k] + b[i + k] + b[j + k] + 2) / 4); } }
    return o;
}
} // namespace pack
