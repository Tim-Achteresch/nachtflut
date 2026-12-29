#include "world.h"
#include <queue>

const std::vector<uint16_t>& World::near_(float x, float z) const {
    int i = (int)clampf((x + 64) / 4, 0, 31), j = (int)clampf((z + 64) / 4, 0, 31); return grid_[j * 32 + i];
}
void World::solid(vec3 lo, vec3 hi, int m, vec3 c, float db, float ch, bool draw, bool walk) {
    if (draw) b_.use(m, c).box(lo, hi, ch);
    s_.push_back({lo, hi, m, db, walk});
}
void World::container(float x, float z, float y, bool ax, bool big, vec3 c, bool open) {
    float L = big ? 12.2f : 6.1f, W = 2.44f, H = 2.6f; vec3 e = ax ? vec3(L / 2, 0, W / 2) : vec3(W / 2, 0, L / 2), o(x, y, z);
    vec3 fr = c * .6f;
    auto part = [&](vec3 a, vec3 b, int m, vec3 col, float ch) { b_.use(m, col).box(o + a, o + b, ch); };
    if (!open) {
        part({-e.x + .05f, .1f, -e.z + .05f}, {e.x - .05f, H - .06f, e.z - .05f}, M_CORRUGATED, c, 0);
        s_.push_back({o - vec3(e.x, 0, e.z), o + vec3(e.x, H, e.z), M_CORRUGATED, 26, true});
    } else { // begehbar: Boden, Dach und zwei Laengswaende
        vec3 t = ax ? vec3(e.x, 0, .08f) : vec3(.08f, 0, e.z), sd = ax ? vec3(0, 0, e.z - .06f) : vec3(e.x - .06f, 0, 0);
        for (float s : {-1.f, 1.f}) { vec3 q = o + sd * s; solid(q - t + vec3(0, .05f, 0), q + t + vec3(0, H - .05f, 0), M_CORRUGATED, c, 20, 0); }
        solid(o + vec3(-e.x, H - .12f, -e.z), o + vec3(e.x, H, e.z), M_CORRUGATED, c, 20, 0);
        part({-e.x, 0, -e.z}, {e.x, .06f, e.z}, M_WOOD, {.16f, .11f, .07f}, 0);
    }
    for (float sx : {-1.f, 1.f}) for (float sz : {-1.f, 1.f}) part({sx * e.x - (sx > 0 ? .16f : 0), 0, sz * e.z - (sz > 0 ? .16f : 0)}, {sx * e.x + (sx > 0 ? 0 : .16f), H, sz * e.z + (sz > 0 ? 0 : .16f)}, M_METAL, fr, .015f);
    for (float yy : {0.f, H - .14f}) for (float s : {-1.f, 1.f}) {
        if (open && yy == 0) continue;
        part({-e.x, yy, s * e.z - (s > 0 ? .1f : 0)}, {e.x, yy + .14f, s * e.z + (s > 0 ? 0 : .1f)}, M_METAL, fr, .012f);
        part({s * e.x - (s > 0 ? .1f : 0), yy, -e.z}, {s * e.x + (s > 0 ? 0 : .1f), yy + .14f, e.z}, M_METAL, fr, .012f);
    }
    if (!open) for (float k : {-.62f, -.22f, .22f, .62f}) { // Verriegelungsstangen
        vec3 a = ax ? vec3(e.x + .035f, .15f, k * e.z) : vec3(k * e.x, .15f, e.z + .035f); b_.use(M_METAL, {.32f, .33f, .33f}).cyl(o + a, o + a + vec3(0, H - .3f, 0), .022f, .022f, 8);
        vec3 h = ax ? vec3(.03f, .03f, .17f) : vec3(.17f, .03f, .03f); vec3 m = o + a + vec3(0, .95f, 0); b_.box(m - h, m + h, .01f);
    }
}
void World::crate(float x, float z, float s, float y) {
    vec3 a(x - s / 2, y, z - s / 2), b(x + s / 2, y + s, z + s / 2); solid(a, b, M_WOOD, {.24f, .16f, .09f}, 8, .015f);
    b_.use(M_WOOD, {.17f, .11f, .06f}); float w = s * .11f, t = .025f;
    for (float yy : {a.y, b.y - w}) { b_.box({a.x - t, yy, a.z - t}, {b.x + t, yy + w, a.z}); b_.box({a.x - t, yy, b.z}, {b.x + t, yy + w, b.z + t}); b_.box({a.x - t, yy, a.z}, {a.x, yy + w, b.z}); b_.box({b.x, yy, a.z}, {b.x + t, yy + w, b.z}); }
}
void World::lamp(float x, float z, vec3 c, float dx, float dz, int fl) {
    solid({x - .3f, 0, z - .3f}, {x + .3f, .5f, z + .3f}, M_CONCRETE, {.22f, .22f, .21f}, 4, .04f);
    b_.use(M_METAL, {.10f, .11f, .11f}).cyl({x, .5f, z}, {x, 7.2f, z}, .09f, .06f, 10); b_.cyl({x, 7.15f, z}, {x + dx * 1.5f, 7.4f, z + dz * 1.5f}, .045f, .045f, 8);
    vec3 h(x + dx * 1.7f, 7.38f, z + dz * 1.7f), e(.18f + .25f * fabsf(dx), .07f, .18f + .25f * fabsf(dz)); b_.box(h - e, h + e, .03f);
    b_.use(M_EMISSIVE, c * .28f).box(h + vec3(-e.x + .05f, -.10f, -e.z + .05f), h + vec3(e.x - .05f, -.071f, e.z - .05f));
    lamps.push_back({h - vec3(0, .3f, 0), c, 17, fl});
}
void World::building(float x0, float z0, float x1, float z1, float h, vec3 c) {
    solid({x0, 0, z0}, {x1, h, z1}, M_BRICK, c, 45, 0, true, false);
    b_.use(M_CONCRETE, {.20f, .20f, .19f}).box({x0 - .15f, 0, z0 - .15f}, {x1 + .15f, .9f, z1 + .15f}, .04f); b_.box({x0 - .25f, h, z0 - .25f}, {x1 + .25f, h + .35f, z1 + .25f}, .05f);
    // Fensterbaender und Rolltore auf den vier Seiten
    for (int side = 0; side < 4; side++) {
        bool ax = side < 2; float len = ax ? x1 - x0 : z1 - z0; int n = int(len / 5.5f);
        for (int k = 0; k < n; k++) {
            float u = (ax ? x0 : z0) + len * (k + .5f) / n; bool gate = (k * 7 + side) % 3 == 0;
            auto pn = [&](float w, float y0, float y1, float t, int m, vec3 col) {
                b_.use(m, col); float p = side == 0 ? z0 : side == 1 ? z1 : side == 2 ? x0 : x1, s = (side & 1) ? 1.f : -1.f, q = p + s * t;
                if (ax) b_.box({u - w, y0, std::min(p, q)}, {u + w, y1, std::max(p, q)}); else b_.box({std::min(p, q), y0, u - w}, {std::max(p, q), y1, u + w});
            };
            if (gate) { pn(1.9f, 0, 3.7f, .20f, M_CONCRETE, {.18f, .18f, .17f}); pn(1.65f, 0, 3.45f, .23f, M_CORRUGATED, {.12f, .15f, .16f}); }
            pn(1.75f, h - 4.0f, h - 1.6f, .05f, M_CONCRETE, {.17f, .17f, .16f}); pn(1.62f, h - 3.85f, h - 1.75f, .08f, M_WINDOW, {.05f, .05f, .05f});
        }
    }
}
void World::build() {
    const float H = HALF; const vec3 rust{.23f, .075f, .04f}, teal{.035f, .15f, .15f}, ochre{.32f, .19f, .045f}, slate{.10f, .13f, .17f}, moss{.09f, .13f, .07f}, white{.33f, .34f, .33f};
    // Boden, in Kacheln unterteilt
    b_.use(M_ASPHALT, {.062f, .064f, .067f}); for (int z = -8; z < 6; z++) for (int x = -8; x < 8; x++) { float a = x * 7.5f, c = z * 7.5f; b_.quad({a, 0, c}, {a, 0, c + 7.5f}, {a + 7.5f, 0, c + 7.5f}, {a + 7.5f, 0, c}); }
    b_.use(M_CONCRETE, {.23f, .23f, .22f}); for (int x = -20; x < 20; x++) b_.box({x * 3.f, -3, H - .7f}, {x * 3.f + 2.97f, .16f, H + .4f}, .04f);
    b_.use(M_WATER, {0, 0, 0}); for (int z = 0; z < 10; z++) for (int x = -10; x < 10; x++) { float a = x * 34.f, c = H + z * 34.f, y = -1.5f; b_.quad({a, y, c}, {a, y, c + 34}, {a + 34, y, c + 34}, {a + 34, y, c}); }
    for (int x = -5; x <= 5; x++) { float px = x * 8.f + 2; solid({px - .24f, 0, H - 1.35f}, {px + .24f, .62f, H - .87f}, M_METAL, {.09f, .09f, .09f}, 3, .08f); b_.cyl({px, .5f, H - 1.1f}, {px, .68f, H - 1.1f}, .34f, .30f, 14); }
    // Lagerhaeuser ringsum mit dunklen Gassen, aus denen die Ertrunkenen kommen
    const vec3 br{.20f, .085f, .055f}, br2{.15f, .10f, .075f}; float o = H + 13;
    building(-o, -o, -26, -H, 11, br); building(-20, -o, 4, -H, 9, br2); building(10, -o, 27, -H, 13, br); building(33, -o, o, -H, 10, br2);
    building(-o, -H, -H, -24, 10, br2); building(-o, -18, -H, 10, 12, br); building(-o, 16, -H, H, 9, br2);
    building(H, -H, o, -16, 11, br); building(H, -10, o, 14, 9, br2); building(H, 20, o, H, 12, br);
    // Gassen hinten verschliessen
    solid({-o - 2, 0, -o - 1}, {o + 2, 14, -o}, M_CONCRETE, {.1f, .1f, .1f}, 50, 0, true, false); solid({-o - 1, 0, -o}, {-o, 14, H}, M_CONCRETE, {.1f, .1f, .1f}, 50, 0, true, false); solid({o, 0, -o}, {o + 1, 14, H}, M_CONCRETE, {.1f, .1f, .1f}, 50, 0, true, false);
    for (float x : {-23.f, 7.f, 30.f}) spawns.push_back({x, 0, -H - 9}); for (float z : {-21.f, 13.f}) spawns.push_back({-H - 9, 0, z}); for (float z : {-13.f, 17.f}) spawns.push_back({H + 9, 0, z});
    for (float x : {-38.f, -27.f, -14.f, -3.f, 9.f, 19.f, 30.f}) spawns.push_back({x, -2.2f, H + 1.2f});
    // Container: Gassen, Deckung, Engstellen
    container(-30, -30, 0, true, true, rust); container(-30, -30, 2.6f, true, true, teal); container(-33, -24, 0, true, false, slate);
    container(-14, -31, 0, false, true, teal); container(-14, -31, 2.6f, false, false, ochre); container(2, -33, 0, true, false, white); container(18, -30, 0, true, true, slate); container(16, -26, 0, true, false, rust); container(18, -30, 2.6f, true, true, moss);
    container(34, -26, 0, false, true, ochre); container(34, -26, 2.6f, false, true, rust);
    container(-32, -7, 0, false, true, moss); container(-28, 8, 0, true, false, ochre); container(-34, 22, 0, true, true, teal); container(-34, 22, 2.6f, true, false, slate); container(-22, 27, 0, false, true, rust);
    container(-15, -10, 0, true, false, slate, true); container(14, 11, 0, false, false, teal, true); container(17, -11, 0, false, false, ochre); container(-13, 13, 0, true, false, white);
    container(32, -4, 0, false, false, teal); container(29, 6, 0, false, true, rust); container(29, 6, 2.6f, false, false, slate); container(24, 27, 0, true, true, moss); container(24, 30, 0, true, true, ochre); container(24, 28.5f, 2.6f, true, true, teal);
    container(4, 30, 0, true, false, slate); container(-6, 24, 0, false, false, ochre); container(1, -20, 0, true, false, rust);
    // Kisten und Betonleitwaende: niedrig, werden uebersprungen und ueberklettert
    for (auto c : {vec3(-9, 1.1f, -4), vec3(-9.2f, .9f, -2.8f), vec3(9, 1.1f, -5), vec3(10.3f, 1.1f, -5.1f), vec3(6, 1.0f, 9), vec3(-19, 1.1f, 3), vec3(-20.2f, .9f, 3.2f), vec3(22, 1.1f, -2), vec3(-3, 1.1f, 17), vec3(9, 1.0f, 21), vec3(-37, 1.1f, 6), vec3(38, 1.1f, 13), vec3(6, 1.1f, -38), vec3(-20, 1.0f, -20), vec3(25, 1.1f, 15)}) crate(c.x, c.z, c.y);
    auto barrier = [&](float x, float z, bool ax, bool hz) { vec3 e = ax ? vec3(1.5f, 0, .28f) : vec3(.28f, 0, 1.5f), t = ax ? vec3(1.5f, 0, .13f) : vec3(.13f, 0, 1.5f); solid(vec3(x, 0, z) - e, vec3(x, .32f, z) + e, M_CONCRETE, {.25f, .25f, .24f}, 6, .05f); solid(vec3(x, .32f, z) - t, vec3(x, .92f, z) + t, hz ? M_HAZARD : M_CONCRETE, {.25f, .25f, .24f}, 6, .03f); };
    barrier(-5, -8, true, true); barrier(-1.8f, -8, true, false); barrier(5, -9, true, true); barrier(-8, 5, false, true); barrier(8.5f, 3.5f, false, false); barrier(0, 10.5f, true, true); barrier(3.3f, 10.5f, true, false); barrier(-22, -13, false, true); barrier(22, -20, false, false); barrier(-26, 36, true, true); barrier(12, 37, true, true); barrier(-10, 36, true, false); barrier(38, 28, false, true);
    // Notstromaggregat in der Mitte
    solid({-1.7f, 0, -1}, {1.7f, .25f, 1}, M_CONCRETE, {.2f, .2f, .2f}, 4, .04f); solid({-1.5f, .25f, -.8f}, {1.1f, 1.75f, .8f}, M_METAL, {.36f, .20f, .03f}, 18, .05f);
    b_.use(M_RUBBER, {.03f, .03f, .03f}).box({-1.2f, .5f, .8f}, {.1f, 1.5f, .83f}); b_.box({-1.2f, .5f, -.83f}, {.1f, 1.5f, -.8f}); b_.use(M_METAL, {.1f, .1f, .1f}).cyl({1.35f, .3f, -.3f}, {1.35f, 2.5f, -.3f}, .1f, .1f, 12);
    b_.use(M_EMISSIVE, {.1f, 1.6f, .5f}).box({.35f, 1.35f, .8f}, {.45f, 1.43f, .83f}); b_.use(M_EMISSIVE, {1.8f, .7f, .1f}).box({.55f, 1.35f, .8f}, {.65f, 1.43f, .83f});
    // Lampen: Natriumgelb gegen kaltes Mondlicht
    const vec3 na{62, 33, 10}, co{26, 36, 42}; lamp(-6, -6, na, .7f, .7f, 0); lamp(7, 6.5f, na, -.7f, -.7f, 0); lamp(-24, -26, na, 0, 1, 1); lamp(25, -20, na, -1, 0, 0); lamp(-25, 16, na, 1, 0, 0); lamp(19, 20, na, 0, -1, 1); lamp(-12, 40, co, 0, -1, 0); lamp(14, 40, co, 0, -1, 0); lamp(39, 2, na, -1, 0, 0); lamp(-39, -12, co, 1, 0, 1); lamp(4, -26, na, 0, 1, 0); lamp(37, 37, na, -1, 0, 0); lamp(-38, 37, na, 1, 0, 0);
    // Portalkran ueber dem Kai
    vec3 cr{.30f, .10f, .03f}; for (float x : {-32.f, -20.f}) for (float z : {33.f, 42.5f}) { solid({x - .4f, 0, z - .4f}, {x + .4f, 17, z + .4f}, M_METAL, cr, 5, .05f, true, false); }
    b_.use(M_METAL, cr); for (float x : {-32.f, -20.f}) { b_.box({x - .35f, 16.4f, 26}, {x + .35f, 17.6f, 78}, .05f); b_.box({x - .2f, 6, 33}, {x + .2f, 6.6f, 42.5f}, .03f); b_.cyl({x, 6.5f, 33}, {x, 16.5f, 42.5f}, .12f, .12f, 8); }
    for (int k = 0; k < 7; k++) { float z = 27 + k * 8.f; b_.box({-32, 16.8f, z}, {-20, 17.3f, z + .4f}, .03f); } b_.use(M_METAL, {.12f, .13f, .13f}).box({-28.5f, 14.4f, 45}, {-23.5f, 16.3f, 49}, .08f); for (float x : {-28.f, -24.f}) b_.cyl({x, 8, 47}, {x, 14.5f, 47}, .03f, .03f, 6); b_.box({-29, 7.7f, 45.8f}, {-23, 8, 48.2f}, .04f); b_.use(M_EMISSIVE, {3.5f, .2f, .1f}).sphere({-32, 17.9f, 78}, .18f); b_.sphere({-20, 17.9f, 78}, .18f);
    // Leuchtturm auf der Mole
    vec3 L(beacon.x, 0, beacon.z); b_.use(M_CONCRETE, {.2f, .2f, .19f}).cyl(L + vec3(0, -3, 0), L + vec3(0, .8f, 0), 6.5f, 5.8f, 24); for (int k = 0; k < 5; k++) b_.use(M_CONCRETE, k & 1 ? vec3(.30f, .05f, .04f) : vec3(.42f, .42f, .40f)).cyl(L + vec3(0, .8f + k * 4.2f, 0), L + vec3(0, 5.f + k * 4.2f, 0), 2.7f - k * .2f, 2.5f - k * .2f, 28, false);
    b_.use(M_METAL, {.08f, .08f, .08f}).cyl(L + vec3(0, 21.8f, 0), L + vec3(0, 22.2f, 0), 2.5f, 2.5f, 24); b_.cyl(L + vec3(0, 24.8f, 0), L + vec3(0, 26.6f, 0), 1.6f, .1f, 20); b_.use(M_EMISSIVE, {9, 7.6f, 5.2f}).cyl(L + vec3(0, 22.4f, 0), L + vec3(0, 24.4f, 0), .55f, .55f, 14); b_.use(M_METAL, {.08f, .08f, .08f}); for (int k = 0; k < 8; k++) { float a = k * PI / 4; vec3 r(cosf(a) * 1.35f, 0, sinf(a) * 1.35f); b_.cyl(L + r + vec3(0, 22.2f, 0), L + r + vec3(0, 24.9f, 0), .05f, .05f, 6); }
    // Silhouetten: Frachter auf Reede, Stadt im Norden
    b_.use(M_METAL, {.07f, .045f, .04f}).box({-95, -3, 128}, {25, 9, 146}, 1.5f); b_.use(M_WINDOW, {.05f, .05f, .05f}).box({-90, 9, 130}, {-74, 24, 144}); Rng r(12); for (int k = 0; k < 14; k++) { vec3 cs[4] = {rust, teal, slate, ochre}; float x = -68 + k * 6.4f, h = 2.6f * (1 + r.next() % 4); b_.use(M_CORRUGATED, cs[r.next() % 4] * .7f).box({x, 9, 131}, {x + 6.1f, 9 + h, 143}); }
    for (int k = 0; k < 46; k++) { float a = mix(PI * 1.02f, PI * 1.98f, r.f()), d = r.range(95, 190), h = r.range(12, 52), w = r.range(7, 16); vec3 c(cosf(a) * d, 0, sinf(a) * d); b_.use(M_WINDOW, {.03f, .03f, .035f}).box(c - vec3(w, 0, w * .7f), c + vec3(w, h, w * .7f)); }

    for (int j = 0; j < 32; j++) for (int i = 0; i < 32; i++) { float x = i * 4 - 64.f, z = j * 4 - 64.f; for (size_t k = 0; k < s_.size(); k++) { auto& s = s_[k]; if (s.hi.x > x - 1.5f && s.lo.x < x + 5.5f && s.hi.z > z - 1.5f && s.lo.z < z + 5.5f) grid_[j * 32 + i].push_back((uint16_t)k); } }
    cost_.assign(G * G, 1); dist_.assign(G * G, 1e9f);
    for (int j = 0; j < G; j++) for (int i = 0; i < G; i++) {
        float x = i - 63.5f, z = j - 63.5f; uint8_t c = 1; if (z > QUAY + 3) c = 0;
        for (auto& s : s_) if (s.lo.y < 1.4f && x > s.lo.x - .42f && x < s.hi.x + .42f && z > s.lo.z - .42f && z < s.hi.z + .42f) { if (s.hi.y > 1.3f) c = 0; else if (c) c = std::max<uint8_t>(c, s.hi.y > .4f ? 5 : 2); }
        cost_[j * G + i] = c;
    }
}
static bool slab(const Solid& s, vec3 o, vec3 inv, float& t0, float& t1, int& ax) {
    t0 = 0; ax = -1; for (int k = 0; k < 3; k++) { float a = (s.lo[k] - o[k]) * inv[k], b = (s.hi[k] - o[k]) * inv[k]; if (a > b) std::swap(a, b); if (a > t0) { t0 = a; ax = k; } t1 = std::min(t1, b); if (t0 > t1) return false; } return true;
}
static vec3 invDir(vec3 d) { auto f = [](float v) { return 1.f / (fabsf(v) < 1e-7f ? (v < 0 ? -1e-7f : 1e-7f) : v); }; return {f(d.x), f(d.y), f(d.z)}; }
bool World::raycast(vec3 o, vec3 d, float maxT, RayHit& h) const {
    vec3 inv = invDir(d); h.t = maxT; bool hit = false;
    for (auto& s : s_) { float a, b = h.t; int ax; if (slab(s, o, inv, a, b, ax) && ax >= 0 && a < h.t) { h.t = a; h.n = {}; h.n[ax] = d[ax] > 0 ? -1.f : 1.f; h.mat = s.mat; hit = true; } }
    if (d.y < 0 && o.z + d.z * (-o.y / d.y) < QUAY) { float t = -o.y / d.y; if (t > 0 && t < h.t) { h.t = t; h.n = {0, 1, 0}; h.mat = M_ASPHALT; hit = true; } }
    return hit;
}
bool World::sight(vec3 a, vec3 b) const { vec3 inv = invDir(b - a); for (auto& s : s_) { float t0, t1 = 1; int ax; if (slab(s, a, inv, t0, t1, ax)) return false; } return true; }
float World::soundLoss(vec3 a, vec3 b) const {
    vec3 d = b - a, inv = invDir(d); float L = length(d), db = 0;
    for (auto& s : s_) { float t0, t1 = 1; int ax; if (slab(s, a, inv, t0, t1, ax)) { float in = (t1 - t0) * L; db += s.absorbDb * sat(.35f + in * .5f); } } // je laenger der Weg im Material, desto mehr
    return db;
}
float World::ground(float x, float z, float feet, float step) const {
    float g = z > QUAY + .4f ? -2.2f : z > QUAY - .7f ? .16f : 0;
    for (auto k : near_(x, z)) { auto& s = s_[k]; if (s.walk && x > s.lo.x - .18f && x < s.hi.x + .18f && z > s.lo.z - .18f && z < s.hi.z + .18f && s.hi.y <= feet + step && s.hi.y > g) g = s.hi.y; }
    return g;
}
float World::push(vec3& p, float r, float height, float step, bool player) const {
    float climb = 0;
    for (int it = 0; it < 2; it++) for (auto k : near_(p.x, p.z)) {
        auto& s = s_[k]; if (s.hi.y <= p.y + step || s.lo.y >= p.y + height) continue;
        float cx = clampf(p.x, s.lo.x, s.hi.x), cz = clampf(p.z, s.lo.z, s.hi.z), dx = p.x - cx, dz = p.z - cz, d2 = dx * dx + dz * dz; if (d2 >= r * r) continue;
        if (s.hi.y - p.y < 1.45f && s.walk) climb = std::max(climb, s.hi.y);
        if (d2 > 1e-8f) { float d = sqrtf(d2), m = (r - d) / d; p.x += dx * m; p.z += dz * m; }
        else { float e[4] = {p.x - s.lo.x, s.hi.x - p.x, p.z - s.lo.z, s.hi.z - p.z}; int m = 0; for (int q = 1; q < 4; q++) if (e[q] < e[m]) m = q; if (m == 0) p.x = s.lo.x - r; else if (m == 1) p.x = s.hi.x + r; else if (m == 2) p.z = s.lo.z - r; else p.z = s.hi.z + r; }
    }
    if (player) { p.x = clampf(p.x, -HALF - 3, HALF + 3); p.z = clampf(p.z, -HALF - 3, QUAY - .3f); }
    return climb;
}
void World::flowTo(vec3 t) {
    std::fill(dist_.begin(), dist_.end(), 1e9f); int ti = (int)clampf(t.x + 64, 0, G - 1), tj = (int)clampf(t.z + 64, 0, G - 1);
    using Q = std::pair<float, int>; std::priority_queue<Q, std::vector<Q>, std::greater<Q>> q;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int a = ti + i, b = tj + j; if (a < 0 || b < 0 || a >= G || b >= G) continue; if (cost_[b * G + a] || (!i && !j)) { dist_[b * G + a] = (i || j) ? 1.f : 0.f; q.push({dist_[b * G + a], b * G + a}); } }
    while (!q.empty()) {
        auto [d, k] = q.top(); q.pop(); if (d > dist_[k]) continue; int x = k % G, y = k / G;
        for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { if (!i && !j) continue; int a = x + i, b = y + j; if (a < 0 || b < 0 || a >= G || b >= G || !cost_[b * G + a]) continue; if (i && j && (!cost_[y * G + a] || !cost_[b * G + x])) continue; float n = d + cost_[b * G + a] * (i && j ? 1.414f : 1.f); int m = b * G + a; if (n < dist_[m]) { dist_[m] = n; q.push({n, m}); } }
    }
}
vec3 World::flow(vec3 p) const {
    int x = (int)clampf(p.x + 64, 1, G - 2), y = (int)clampf(p.z + 64, 1, G - 2); float best = dist_[y * G + x]; vec3 r;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { if (i && j && (dist_[y * G + x + i] > 1e8f || dist_[(y + j) * G + x] > 1e8f)) continue; float d = dist_[(y + j) * G + x + i]; if (d < best) { best = d; r = vec3(x + i - 63.5f - p.x, 0, y + j - 63.5f - p.z); } }
    return normalize(r);
}
