#include "world.h"
#include <queue>
#include <cstring>

const std::vector<uint32_t>& World::near_(float x, float z) const {
    int i = (int)clampf((x - X0) / 4, 0, TX - 1), j = (int)clampf((z - Z0) / 4, 0, TZ - 1); return grid_[j * TX + i];
}
float World::base(float x, float z) const { // Hafenbecken, Schiffsdeck, Insel, Terrassen
    if (map) { auto h = [&](const Plat& p) { return p.axis == 0 ? p.y1 : mix(p.y0, p.y1, p.axis == 1 ? (x - p.x0) / (p.x1 - p.x0) : (z - p.z0) / (p.z1 - p.z0)); }; float b = z > waterZ_ ? -2.2f : 0; for (auto& p : plat_) if (p.cut && x >= p.x0 && x <= p.x1 && z >= p.z0 && z <= p.z1) return h(p); for (auto& p : plat_) if (!p.cut && x >= p.x0 && x <= p.x1 && z >= p.z0 && z <= p.z1) b = std::max(b, p.axis == 0 ? p.y1 : mix(p.y0, p.y1, p.axis == 1 ? (x - p.x0) / (p.x1 - p.x0) : (z - p.z0) / (p.z1 - p.z0))); return b; }
    if (z <= QUAY + .4f) return z > QUAY - .7f && fabsf(x) < 60 ? .16f : 0;
    float dz = fabsf(z - SHIPZ); if (dz < 8 && x > -62 && x < 62) { float h = x < 26 ? 8.f : 8.f * sqrtf(std::max(0.f, 1 - (x - 26) * (x - 26) / (36.f * 36.f))); if (dz < h) return DECK; }
    float ex = x / 92, ez = (z - ISLZ) / 66; if (ex * ex + ez * ez < 1) return 0;
    return -2.2f;
}
const wchar_t* World::zoneName(vec3 p) const { for (auto& z : zones) if (p.x >= z.x0 && p.x < z.x1 && p.z >= z.z0 && p.z < z.z1) return z.name; return L"Brackhaven"; }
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
const Model* World::model(const std::string& n) { auto it = models_.find(n); if (it == models_.end()) it = models_.emplace(n, loadModel(n)).first; return &it->second; }
void World::prop(const char* n, float x, float y, float z, float yaw, float sc, bool col, vec3 tint) {
    const Model* m = model(n); vec3 mid = (m->lo + m->hi) * (.5f * sc); mid.y = 0; mat4 M = translate({x, y - m->lo.y * sc, z}) * rotY(yaw) * translate(-mid) * scale(vec3(sc)); props.push_back({m, M, tint, strncmp(n, "grass", 5) != 0, sc}); propSolid_.push_back(~0u); if (!col) return; propSolid_.back() = (uint32_t)s_.size();
    vec3 e = (m->hi - m->lo) * (.5f * sc); float c = fabsf(cosf(yaw)), s = fabsf(sinf(yaw)); vec3 h(e.x * c + e.z * s, 0, e.x * s + e.z * c); if (c > .1f && s > .1f) h *= .85f; solid({x - h.x, y, z - h.z}, {x + h.x, y + e.y * 2, z + h.z}, M_WOOD, {}, 5, 0, false);
}
// Wand mit Oeffnungen: aussen und innen eigene Oberflaeche, ein gemeinsamer Kollisionskoerper
void World::wall(bool ax, float c, float a0, float a1, float y0, float y1, std::vector<Opening> op, int em, vec3 ec, int im, vec3 ic, float out) {
    std::sort(op.begin(), op.end(), [](auto& a, auto& b) { return a.at < b.at; }); const float T = .12f;
    auto P = [&](float a, float y, float t) { return ax ? vec3(a, y, c + t * out) : vec3(c + t * out, y, a); };
    auto bx = [&](float p, float q, float y, float Y, float t0, float t1, int m, vec3 col, float ch = 0) { vec3 u = P(p, y, t0), v = P(q, Y, t1); b_.use(m, col).box(vmin(u, v), vmax(u, v), ch); };
    auto piece = [&](float p, float q, float y, float Y, bool walk) { if (q - p < .01f || Y - y < .01f) return; bx(p, q, y, Y, -.005f, T, em, ec); bx(p, q, y, Y, -T, -.005f, im, ic); vec3 u = P(p, y, -T), v = P(q, Y, T); s_.push_back({vmin(u, v), vmax(u, v), em == M_SIDING ? M_WOOD : M_BRICK, em == M_WALLPAPER || em == M_PLASTER2 ? 14.f : 24.f, walk}); };
    for (auto& o : op) if (o.kind == 0 || o.kind == 3) { doors_.push_back(P(o.at, y0, 0)); allDoors_.push_back(doors_.back()); } float p = a0; Rng r((uint32_t)(c * 91 + a0 * 7 + 1000)); const vec3 fr{.72f, .70f, .64f};
    for (auto& o : op) { float l = o.at - o.half, h = o.at + o.half; piece(p, l, y0, y1, false); piece(l, h, y0, o.lo, true); piece(l, h, o.hi, y1, false); p = h; float f = .07f;
        bx(l, l + f, o.lo, o.hi, -T - .03f, T + .03f, M_PAINTWOOD, fr, .008f); bx(h - f, h, o.lo, o.hi, -T - .03f, T + .03f, M_PAINTWOOD, fr, .008f); bx(l - .03f, h + .03f, o.hi - f, o.hi + .02f, -T - .035f, T + .035f, M_PAINTWOOD, fr, .008f);
        if (o.kind == 3) continue;
        if (o.kind) { bx(l - .05f, h + .05f, o.lo - .02f, o.lo + .05f, -T - .05f, T + .08f, M_PAINTWOOD, fr, .01f);
            for (int k = 0; k < 7; k++) { float w = r.range(.08f, .26f), a = r.range(l + .08f, h - .3f), t = r.range(.06f, .30f); bool up = k & 1; float yy = up ? o.hi - f : o.lo + .05f, d = up ? -1.f : 1.f; vec3 q0 = P(a, yy, .02f), q1 = P(a + w, yy, .02f), q2 = P(a + w * r.range(.2f, .8f), yy + d * t, .02f); uint32_t i0 = (uint32_t)b_.d.v.size(); vec3 n = normalize(cross(q1 - q0, q2 - q0)); for (int s = 0; s < 2; s++) for (vec3 q : {q0, q1, q2}) b_.d.v.push_back({q, s ? -n : n, {1, 1, 1}, M_GLASS}); b_.d.i.insert(b_.d.i.end(), {i0, i0 + 1, i0 + 2, i0 + 3, i0 + 5, i0 + 4}); } // Scherben
            if (o.kind == 2) { for (int k = 0; k < 5; k++) { float y = mix(o.lo + .12f, o.hi - .15f, k / 4.f) + r.range(-.04f, .04f), t = r.range(-.10f, .10f); vec3 ctr = P(o.at, y, T + .05f); b_.xf = translate(ctr) * (ax ? rotZ(t) : rotX(t)); b_.use(M_WOOD, vec3(.20f, .145f, .095f) * r.range(.6f, 1.1f)); if (ax) b_.box({-o.half - .16f, -.085f, -.018f}, {o.half + .16f, .085f, .018f}, .004f); else b_.box({-.018f, -.085f, -o.half - .16f}, {.018f, .085f, o.half + .16f}, .004f); b_.xf = mat4(); } vec3 u = P(l, o.lo, -.02f), v = P(h, o.hi, T); s_.push_back({vmin(u, v), vmax(u, v), M_WOOD, 6, false}); } }
        else { float s = r.f() < .5f ? 1.f : -1.f, an = r.range(1.1f, 1.7f); vec3 hg = P(s > 0 ? l + f : h - f, o.lo, -T); b_.xf = translate(hg) * rotY(ax ? (s > 0 ? 0 : PI) + (s > 0 ? 1.f : -1.f) * out * an : (s > 0 ? -PI / 2 : PI / 2) + (s > 0 ? -1.f : 1.f) * out * an); b_.use(M_PAINTWOOD, em == M_WALLPAPER ? vec3(.62f, .58f, .50f) : vec3(.40f, .24f, .18f)).box({0, .02f, -.022f}, {o.half * 2 - .16f, o.hi - o.lo - .09f, .022f}, .004f); for (float yy : {.18f, 1.12f}) for (float z : {-.026f, .018f}) b_.box({.14f, yy, z}, {o.half * 2 - .30f, yy + .72f, z + .008f}, .003f); b_.use(M_GUN, {.2f, .16f, .08f}).sphere({o.half * 2 - .24f, 1.0f, .05f}, .028f, 10); b_.sphere({o.half * 2 - .24f, 1.0f, -.05f}, .028f, 10); b_.xf = mat4(); } }
    piece(p, a1, y0, y1, false);
}
void World::house(float x0, float z0, float w, float d, int st, bool north, int seed) {
    Rng r(seed); float x1 = x0 + w, z1 = z0 + d, F = .15f, C = 2.95f, U = 5.7f; const int em[7] = {M_SIDING, M_PLASTER, M_BRICKRAW, M_PLASTER2, M_YBRICK, M_WBRICK, M_GPLASTER}; auto alt = [&](const char* a, const char* b, const char* c) { return x0 > -60 && z0 > -60 ? a : (seed % 3 == 0 ? a : seed % 3 == 1 ? b : c); }; const vec3 ec[6] = {{.85f, .88f, .90f}, {.95f, .90f, .80f}, {.9f, .85f, .8f}, {.75f, .82f, .72f}, {.62f, .70f, .78f}, {.92f, .72f, .60f}}; vec3 e = ec[seed % 6]; int m = em[st]; if (st == 2) e = {.85f, .80f, .76f};
    const vec3 wp[3] = {{.95f, .92f, .82f}, {.75f, .85f, .75f}, {.92f, .80f, .72f}}; vec3 wc = wp[seed % 3];
    solid({x0 - .12f, -.2f, z0 - .12f}, {x1 + .12f, F, z1 + .12f}, M_CONCRETE, {.2f, .2f, .19f}, 6, .02f); b_.use(M_FLOORWOOD, {.8f, .78f, .74f}).box({x0 + .1f, F - .05f, z0 + .1f}, {x1 - .1f, F + .006f, z1 - .1f});
    float zf = north ? z0 : z1, zb = north ? z1 : z0, of = north ? -1.f : 1.f; float dx = x0 + 2.5f + (seed % 2) * (w - 5.f), bx = x0 + 2.5f + ((seed + 1) % 2) * (w - 5.f), wl = .95f, wh = 2.45f; auto kind = [&]() { return r.f() < .38f ? 2 : 1; };
    wall(true, zf, x0 - .12f, x1 + .12f, F, C, {{dx, .65f, F, 2.35f, 0}, {bx, .85f, wl, wh, kind()}, {(dx + bx) / 2, .60f, wl, wh, kind()}}, m, e, M_WALLPAPER, wc, of);
    bool shop = x0 < 32.2f && x1 > 32.2f && zb > -11 && zb < -8.5f; // dort steht die Werkbank, also keine Tuer
    wall(true, zb, x0 - .12f, x1 + .12f, F, C, {shop ? Opening{bx, .60f, 1.35f, wh, 2} : Opening{bx, .65f, F, 2.35f, 0}, {dx, .85f, wl, wh, kind()}}, m, e, M_WALLPAPER, wc, -of);
    float zq = z0 + d * .25f, zr = z0 + d * .75f; wall(false, x0, z0, z1, F, C, {{zq, .70f, wl, wh, kind()}, {zr, .70f, wl, wh, kind()}}, m, e, M_WALLPAPER, wc, -1); wall(false, x1, z0, z1, F, C, {{zq, .70f, wl, wh, kind()}, {zr, .70f, wl, wh, kind()}}, m, e, M_WALLPAPER, wc, 1);
    // Innenwaende: vier Raeume, Tueren auf dem Wegeraster
    float xm = x0 + floorf(w / 2) + (seed % 2 ? 0.f : 1.f), zm = z0 + floorf(d / 2); float dz1 = floorf(zq) + .5f, dz2 = floorf(zr) + .5f, dx1 = floorf((x0 + xm) / 2) + .5f, dx2 = floorf((x1 + xm) / 2) + .5f;
    wall(false, xm, z0 + .12f, z1 - .12f, F, C, {{dz1, .62f, F, 2.3f, 0}, {dz2, .62f, F, 2.3f, 0}}, M_WALLPAPER, wc, M_PLASTER2, {.85f, .82f, .75f}, 1); wall(true, zm, x0 + .12f, x1 - .12f, F, C, {{dx1, .62f, F, 2.3f, 0}, {dx2, .62f, F, 2.3f, 0}}, M_WALLPAPER, wc, M_PLASTER2, {.85f, .82f, .75f}, 1);
    // Fussleisten und Decke
    b_.use(M_PAINTWOOD, {.6f, .58f, .52f}); b_.use(M_PLASTER2, {.72f, .70f, .66f}).box({x0 + .1f, C - .02f, z0 + .1f}, {x1 - .1f, C + .1f, z1 - .1f}); s_.push_back({{x0 - .12f, C, z0 - .12f}, {x1 + .12f, U, z1 + .12f}, M_CONCRETE, 26, false});
    b_.use(M_WOOD, {.16f, .12f, .085f}); for (float x = x0 + 1.4f; x < x1 - .5f; x += 1.9f) b_.box({x, C - .13f, z0 + .1f}, {x + .14f, C, z1 - .1f}, .01f);
    // Obergeschoss: Fassade mit Fenstern
    b_.use(m, e).box({x0 - .12f, C, z0 - .12f}, {x1 + .12f, U, z1 + .12f}); b_.use(M_PAINTWOOD, {.55f, .54f, .50f}).box({x0 - .17f, C - .05f, z0 - .17f}, {x1 + .17f, C + .12f, z1 + .17f}, .02f);
    for (int s = 0; s < 4; s++) { bool ax = s < 2; float a0 = ax ? x0 : z0, L = ax ? w : d, c = s == 0 ? z0 - .12f : s == 1 ? z1 + .12f : s == 2 ? x0 - .12f : x1 + .12f, o = s & 1 ? 1.f : -1.f; int n = ax ? 3 : 2; for (int k = 0; k < n; k++) { float a = a0 + L * (k + .5f) / n, hw = .55f; auto bb = [&](float p, float q, float y, float Y, float t0, float t1, int mm, vec3 col, float ch) { vec3 u = ax ? vec3(p, y, c + o * t0) : vec3(c + o * t0, y, p), v = ax ? vec3(q, Y, c + o * t1) : vec3(c + o * t1, Y, q); b_.use(mm, col).box(vmin(u, v), vmax(u, v), ch); };
            float y0 = 3.75f, y1 = 5.15f; const vec3 fr{.62f, .60f, .55f}; bb(a - hw, a + hw, y0, y1, -.01f, .02f, M_GLASS, {1, 1, 1}, 0); bb(a - hw - .09f, a - hw, y0 - .08f, y1 + .08f, -.02f, .07f, M_PAINTWOOD, fr, .01f); bb(a + hw, a + hw + .09f, y0 - .08f, y1 + .08f, -.02f, .07f, M_PAINTWOOD, fr, .01f); bb(a - hw, a + hw, y1, y1 + .1f, -.02f, .07f, M_PAINTWOOD, fr, .01f); bb(a - hw - .12f, a + hw + .12f, y0 - .12f, y0, -.02f, .12f, M_PAINTWOOD, fr, .01f); bb(a - .025f, a + .025f, y0, y1, 0, .045f, M_PAINTWOOD, fr, .005f); bb(a - hw, a + hw, (y0 + y1) / 2 - .025f, (y0 + y1) / 2 + .025f, 0, .045f, M_PAINTWOOD, fr, .005f);
            if (r.f() < .35f) for (int q = 0; q < 3; q++) { float yy = y0 + .2f + q * .45f, t = r.range(-.12f, .12f); b_.xf = translate(ax ? vec3(a, yy, c + o * .09f) : vec3(c + o * .09f, yy, a)) * (ax ? rotZ(t) : rotX(t)); b_.use(M_WOOD, vec3(.19f, .14f, .09f) * r.range(.6f, 1.1f)); if (ax) b_.box({-.75f, -.08f, -.015f}, {.75f, .08f, .015f}, .004f); else b_.box({-.015f, -.08f, -.75f}, {.015f, .08f, .75f}, .004f); b_.xf = mat4(); } } }
    // Satteldach
    float ov = .5f, rh = 2.5f, zc = (z0 + z1) / 2, hz = d / 2 + ov, y0 = U - .12f, y1 = U + rh; const vec3 rc{.62f, .58f, .56f}; for (float s : {-1.f, 1.f}) { vec3 a(x0 - ov, y0, zc + s * hz), b(x1 + ov, y0, zc + s * hz), c(x1 + ov, y1, zc), f(x0 - ov, y1, zc); b_.use(M_ROOF, rc); if (s > 0) b_.quad(a, b, c, f); else b_.quad(b, a, f, c); vec3 dn(0, -.14f, 0); b_.use(M_WOOD, {.14f, .11f, .08f}); if (s > 0) { b_.quad(f + dn, c + dn, b + dn, a + dn); b_.quad(a + dn, b + dn, b, a); } else { b_.quad(c + dn, f + dn, a + dn, b + dn); b_.quad(b + dn, a + dn, a, b); } b_.quad(b + dn, c + dn, c, b); b_.quad(c + dn, b + dn, b, c); b_.quad(a + dn, f + dn, f, a); b_.quad(f + dn, a + dn, a, f); }
    float gh = rh * (d / 2) / hz; for (float s : {-1.f, 1.f}) { float x = s > 0 ? x1 + .12f : x0 - .12f; vec3 a(x, U, z0 - .12f), b(x, U, z1 + .12f), c(x, U + gh, zc); uint32_t o = (uint32_t)b_.d.v.size(); for (vec3 q : {a, b, c}) b_.d.v.push_back({q, {s, 0, 0}, e, (float)m}); if (s < 0) b_.d.i.insert(b_.d.i.end(), {o, o + 1, o + 2}); else b_.d.i.insert(b_.d.i.end(), {o, o + 2, o + 1}); }
    float cx = x0 + w * .72f; b_.use(M_BRICKRAW, {.7f, .65f, .6f}).box({cx, U + .8f, zc + .6f}, {cx + .75f, U + rh + .9f, zc + 1.35f}); b_.use(M_CONCRETE, {.2f, .2f, .2f}).box({cx - .07f, U + rh + .9f, zc + .53f}, {cx + .82f, U + rh + 1.02f, zc + 1.42f}, .02f);
    b_.use(M_METAL, {.16f, .16f, .15f}); for (float s : {-1.f, 1.f}) { b_.cyl({x0 - ov, y0 - .02f, zc + s * (hz + .04f)}, {x1 + ov, y0 - .02f, zc + s * (hz + .04f)}, .07f, .07f, 10); b_.cyl({x0 + .1f, 0, zc + s * (d / 2 + .2f)}, {x0 + .1f, y0 - .1f, zc + s * (d / 2 + .2f)}, .045f, .045f, 8); }
    // Vordach ueber der Haustuer
    { float zz = zf + of * .12f; vec3 a(dx - 1.1f, 2.62f, std::min(zz, zz + of * 1.1f)), b(dx + 1.1f, 2.72f, std::max(zz, zz + of * 1.1f)); b_.use(M_WOOD, {.17f, .13f, .09f}).box(a, b, .015f); for (float s : {-1.f, 1.f}) b_.cyl({dx + s * 1.0f, 2.65f, zz + of * 1.0f}, {dx + s * 1.0f, 2.1f, zz}, .03f, .03f, 6); b_.use(M_CONCRETE, {.22f, .22f, .21f}).box({dx - .9f, 0, std::min(zz, zz + of * .8f)}, {dx + .9f, .09f, std::max(zz, zz + of * .8f)}, .02f); }
    rooms.push_back({{x0 - .02f, F - .1f, z0 - .02f}, {x1 + .02f, C + .1f, z1 + .02f}});
    // Einrichtung an den Waenden, Mitte und Tueren bleiben frei
    float y = F; bool lf = dx < xm; auto X = [&](bool front, float t) { bool left = front == lf; return left ? mix(x0 + .35f, xm - .35f, t) : mix(xm + .35f, x1 - .35f, t); }; (void)X; float zfr = zf - of * .55f, zba = zb + of * .55f; float yf = north ? 0 : PI, yb = north ? PI : 0; // Blick in den Raum
    float lx0 = lf ? x0 : xm, lx1 = lf ? xm : x1, kx0 = lf ? xm : x0, kx1 = lf ? x1 : xm; float ox = lf ? x0 + .55f : x1 - .55f, ix = lf ? x1 - .55f : x0 + .55f; float so = lf ? PI / 2 : -PI / 2; float zfq = (zf + zm) / 2, zbq = (zb + zm) / 2;
    prop(alt("Sofa_01", "sofa_02", "modern_arm_chair_01"), ox + (lf ? .1f : -.1f), y, zfq - of * .9f, so); prop(alt("Television_01", "television_02", "Television_01"), lf ? xm - 1.1f : xm + 1.1f, y, zfr - of * .1f, yf); if (seed % 3) prop(alt("ArmChair_01", "modern_arm_chair_01", "potted_plant_01"), lx0 + (lx1 - lx0) * .5f + (lf ? 1.95f : -1.95f), y, zm + of * .85f, yf + .4f); prop("vintage_radio_transceiver", ox, y + (seed % 3 ? .0f : 0), zfr - of * .2f, so, .9f, false);
    (void)kx0; (void)kx1; prop("painted_wooden_table", (kx0 + kx1) / 2 + (lf ? .5f : -.5f), y, zfq - of * .35f, seed % 2 ? 0.f : .06f, .72f); prop(alt("painted_wooden_chair_01", "dining_chair_02", "SchoolChair_01"), (kx0 + kx1) / 2 + (lf ? .1f : -.9f), y, zfq - of * .95f, 2.8f, 1, false); prop(alt("painted_wooden_cabinet", "drawer_cabinet", "vintage_cabinet_01"), ix, y, zfr - of * .35f, -so); prop("electric_stove", ix, y, zm + of * .85f, -so);
    prop(alt("old_bed_frame", "vintage_day_bed", "old_bed_frame"), ox + (lf ? .1f : -.1f), y, zba - of * -.75f, north ? 0 : PI); prop(alt("painted_wooden_nightstand", "ClassicNightstand_01", "painted_wooden_nightstand"), ox + (lf ? 1.0f : -1.0f), y, zba + of * .0f, yb); prop("wooden_bookshelf_worn", ix, y, zbq + of * .7f, -so); prop("cardboard_box_01", ix + (lf ? -.9f : .9f), y, zm - of * .5f, r.range(0, 6), 1, false); prop("cardboard_box_01", ix + (lf ? -.3f : .3f), y, zm - of * .6f, r.range(0, 6), 1.1f, false); if (seed % 2) prop("wheelchair_01", (kx0 + kx1) / 2, y, zbq, r.range(0, 6), 1, false);
    if (seed % 3 == 0) prop("trashbag", lx0 + 2.4f, y, zm + of * .5f, 1, 1, false); { // Tapetenreste, Papier, Schmutz
        for (int k = 0; k < 26; k++) { float a = r.range(0, 6.28f), xx = r.range(x0 + .4f, x1 - .4f), zz = r.range(z0 + .4f, z1 - .4f), s = r.range(.06f, .16f); b_.xf = translate({xx, F + .012f + k * .0004f, zz}) * rotY(a); b_.use(M_PLASTER2, vec3(.75f, .72f, .64f) * r.range(.5f, 1.f)); b_.quad({-s, 0, -s * 1.4f}, {-s, 0, s * 1.4f}, {s, 0, s * 1.4f}, {s, 0, -s * 1.4f}); b_.xf = mat4(); } }
}
void World::street() {
    const float H = HALF; // Hafenstrasse: Fahrbahn z -26..-20 zwischen zwei Haeuserzeilen
    house(-34, -18, 11, 9, 0, true, 1); house(-17, -18, 11, 9, 2, true, 2); house(7, -18, 11, 9, 1, true, 3); house(24, -18, 11, 9, 3, true, 4);
    house(-28, -39, 11, 10, 1, false, 5); house(-6, -39, 11, 10, 0, false, 6); house(15, -39, 11, 10, 2, false, 7);
    b_.use(M_CONCRETE, {.21f, .21f, .20f}); for (float s : {-1.f, 1.f}) { float z = s > 0 ? -19.9f : -26.1f; for (int k = -15; k < 15; k++) b_.box({k * 3.f + .01f, -.1f, std::min(z, z + s * 1.55f)}, {k * 3.f + 2.98f, .08f, std::max(z, z + s * 1.55f)}, .012f); b_.use(M_CONCRETE, {.26f, .26f, .25f}); for (int k = -45; k < 45; k += 2) b_.box({k + .005f, -.1f, z - s * .16f}, {k + 1.99f, .10f, z}, .015f); b_.use(M_CONCRETE, {.21f, .21f, .20f}); }
    b_.use(M_ROADMARK, {1, 1, 1}); for (int k = -11; k < 11; k++) b_.quad({k * 4.f, .006f, -23.08f}, {k * 4.f, .006f, -22.92f}, {k * 4.f + 2, .006f, -22.92f}, {k * 4.f + 2, .006f, -23.08f}); for (int k = 0; k < 6; k++) { float z = -25.4f + k * .95f; b_.quad({-3.2f, .0065f, z}, {-3.2f, .0065f, z + .5f}, {-.2f, .0065f, z + .5f}, {-.2f, .0065f, z}); }
    b_.use(M_MUD, {.75f, .72f, .66f}); for (int k = -6; k < 6; k++) { float x = k * 7.5f; b_.quad({x, .008f, -H}, {x, .008f, -27.7f}, {x + 7.5f, .008f, -27.7f}, {x + 7.5f, .008f, -H}); } // Vorgaerten
    Rng r(77); for (int k = 0; k < 46; k++) { float x = r.range(-44, 44), z = r.f() < .72f ? r.range(-44, -28) : r.range(-10, -8.6f); prop("grass_medium_01", x, 0, z, r.range(0, 6.28f), r.range(.8f, 1.7f), false, vec3(.75f, .72f, .52f)); }
    // Verlassene Strasse: Autos, Sperren, Muell
    prop("covered_car", -36, 0, -21.6f, PI / 2 + .05f); prop("covered_car", -11, 0, -24.6f, PI / 2 - .12f, 1, true, {.8f, .85f, .9f}); prop("covered_car", 11.5f, 0, -21.5f, PI / 2 + .3f, 1, true, {.9f, .8f, .7f}); prop("covered_car", 31, 0, -24.4f, -PI / 2, 1, true, {.75f, .8f, .72f}); prop("covered_car", -20.3f, 0, -33, .08f);
    for (auto q : {vec3(-24, .1f, -23.8f), vec3(-22.3f, -.12f, -23.6f), vec3(20.5f, 1.45f, -22.2f), vec3(20.7f, 1.7f, -24.2f), vec3(-41, 1.5f, -24), vec3(41, 1.5f, -22.5f)}) prop("concrete_road_barrier", q.x, 0, q.z, q.y); for (auto q : {vec3(-30.7f, 0, -19.4f), vec3(-3.6f, 0, -19.3f), vec3(20.6f, 0, -26.6f), vec3(-14.7f, 0, -26.7f), vec3(37.5f, 0, -19.3f)}) { prop("street_lamp_01", q.x, .08f, q.z, PI / 2); lamps.push_back({{q.x, 3.5f, q.z}, {22, 13, 5}, 13, q.x > 15}); }
    for (auto q : {vec3(-4.5f, 0, -9.2f), vec3(5.5f, 0, -18.6f), vec3(-35.3f, 0, -14), vec3(36.4f, 0, -12), vec3(13.4f, 0, -31)}) { prop("metal_trash_can", q.x, 0, q.z, r.range(0, 6)); prop("trashbag", q.x + .8f, 0, q.z + .4f, r.range(0, 6), 1, false); prop("trashbag", q.x + .4f, 0, q.z - .7f, r.range(0, 6), .8f, false); prop("cardboard_box_01", q.x - .7f, 0, q.z + .5f, r.range(0, 6), 1.2f, false); }
    prop("fire_hydrant", 1.5f, .08f, -19.2f, .4f); prop("fire_hydrant", -36.8f, .08f, -26.9f, 2); prop("utility_box_01", 22.6f, .08f, -18.9f, PI); prop("utility_box_01", -8.4f, .0f, -27.8f, 0); prop("dead_tree_trunk", 32, 0, -36, .6f); prop("dead_tree_trunk", -36, 0, -34, 2.2f); prop("old_tyre", 27.6f, .3f, -27.1f, .4f, 1, false); prop("old_tyre", -40, .3f, -30, 1.4f, 1, false);
    for (auto q : {vec3(38, 0, -33), vec3(39, 0, -32.2f), vec3(38.9f, 0, -34), vec3(-41, 0, -13), vec3(20, 0, 5), vec3(20.8f, 0, 5.6f), vec3(-8, 0, 28), vec3(-16, 0, 38), vec3(12, 0, 33)}) prop(r.f() < .5f ? "barrel_03" : "Barrel_01", q.x, 0, q.z, r.range(0, 6)); for (auto q : {vec3(3, 0, 6.2f), vec3(-12, 0, 6), vec3(17, 0, 16), vec3(-25, 0, 30)}) prop("old_military_crate", q.x, 0, q.z, r.range(0, 6), 1.3f, false);
    // Zaun am Nordrand
    b_.use(M_METAL, {.13f, .14f, .13f}); for (int k = 0; k <= 30; k++) b_.cyl({-45.f + k * 3, 0, -43.5f}, {-45.f + k * 3, 2.3f, -43.5f}, .035f, .035f, 8);
    // Werkstatt (Haus 4): Werkbank mit Waffen, Haus 6: Funkstation
    bench = {{32.2f, .15f, -10.6f}, PI}; b_.use(M_WOOD, {.20f, .14f, .09f}).box({30.6f, .95f, -11.1f}, {33.8f, 1.02f, -9.75f}, .01f); for (float x : {30.75f, 33.5f}) for (float z : {-10.95f, -9.95f}) b_.box({x, .15f, z}, {x + .12f, .95f, z + .12f}, .01f); s_.push_back({{30.6f, .15f, -11.1f}, {33.8f, 1.02f, -9.75f}, M_WOOD, 5, false}); b_.use(M_GREENMETAL, {.8f, .85f, .8f}).box({30.7f, 1.25f, -9.86f}, {33.7f, 2.5f, -9.80f}, .01f); lamps.push_back({{32.2f, 2.5f, -11.4f}, {6.5f, 5.2f, 3.6f}, 7, -1});
    b_.use(M_EMISSIVE, {3.5f, 2.9f, 2.1f}).box({31.2f, 2.70f, -11.45f}, {33.2f, 2.73f, -11.30f}); b_.use(M_METAL, {.1f, .1f, .1f}).box({31.15f, 2.73f, -11.5f}, {33.25f, 2.80f, -11.25f}, .01f); prop("ammo_box", 31.0f, 1.02f, -10.2f, .2f, 1, false); prop("ammo_box", 31.2f, 1.02f, -10.5f, -.3f, 1, false);
    radio = {{-3.6f, .15f, -38.1f}, 0}; b_.use(M_WOOD, {.18f, .13f, .09f}).box({-4.6f, .85f, -38.75f}, {-2.7f, .91f, -37.95f}, .01f); for (float x : {-4.5f, -2.9f}) for (float z : {-38.65f, -38.15f}) b_.box({x, .15f, z}, {x + .1f, .85f, z + .1f}, .01f); s_.push_back({{-4.6f, .15f, -38.75f}, {-2.7f, .91f, -37.95f}, M_WOOD, 5, false}); prop("vintage_radio_transceiver", -3.7f, .91f, -38.35f, 0, 1.25f, false); lamps.push_back({{-3.6f, 2.2f, -37.6f}, {2.4f, 1.6f, .8f}, 5, -1});
    radioParts = {{{-30.2f, .16f, -10.8f}, 0}, {{-20.6f, .16f, -36.2f}, 1}, {{22.6f, .16f, -36.4f}, 2}}; meds = {{{-9.0f, .16f, -11.0f}, 0}, {{9.6f, .16f, -11.2f}, 1}, {{2.7f, .16f, -31.2f}, 2}, {{17.4f, .16f, -31.0f}, 0}}; cans = {{{14, .07f, 11}, 0}, {{-26, 0, 11.6f}, 1}, {{27.5f, 0, 32.4f}, 2}}; barricades = {{{27, 0, 38}, 0}, {{-6, 0, 38.5f}, 0}, {{-37, 0, 30}, 0}}; console = {{8, .0f, 41.5f}, PI}; prop("utility_box_01", 8, 0, 41.5f, PI, 1.1f); start = {{-39.5f, 0, -23}, -PI / 2}; boat = {{2, 0, 43.8f}, 0};
    for (int i = 0; i < 3; i++) { vec3 q = barricades[i].pos; barrSolid_[i] = (int)s_.size(); s_.push_back({q - vec3(1.5f, 0, .9f), q + vec3(1.5f, 1.85f, .9f), M_METAL, 6, false}); }
    ammo = {{{-13.2f, .16f, -15.6f}, 0}, {{12, .16f, -11}, 1}, {{-24.6f, .16f, -31.4f}, 1}, {{25.8f, .16f, -15.4f}, 0}, {{-19, 0, 1.6f}, 0}, {{24, 0, 18.5f}, 1}, {{4, 0, 33}, 0}};
}
void World::build(int m) {
    map = m; b_.d = {}; b_.xf = mat4(); s_.clear(); spawns.clear(); lamps.clear(); props.clear(); rooms.clear(); spots.clear(); cars.clear(); zones.clear(); foots.clear(); plat_.clear(); grid_.clear(); radioParts.clear(); meds.clear(); cans.clear(); barricades.clear(); ammo.clear(); waterZ_ = 1e9f; for (int& k : barrSolid_) k = -1; propSolid_.clear(); allDoors_.clear(); smokes.clear();
    if (m == 1) temple(); else if (m == 2) fortress(); else if (m == 3) winter(); else if (m == 4) bastion(); else { mapName = L"Brackhaven"; atmo = {}; sun = normalize(vec3(-.42f, .62f, .55f)); sunCol = {1.55f, 1.46f, 1.30f}; skyAmb = {.52f, .56f, .60f}; fogDay = .0115f; bounds = {-242, -446, 242, 480}; pier(); }
    finishGrid();
    for (int it = 0; it < 4; it++) { // Moebel vor Tueren entfernen, bis jeder Raum erreichbar ist
        flowTo(map ? start.pos : vec3(0, 0, 5.5f), GOAL); int gone = 0; for (auto& [n, v] : spots) for (auto& q : v) { vec3 p = q.pos; bool ok = false; for (int j = -2; j <= 2 && !ok; j++) for (int i = -2; i <= 2; i++) if (flowDist({p.x + i, p.y, p.z + j}, GOAL) < 5900) ok = true; if (ok) continue; for (auto& d : allDoors_) if (fabsf(d.y - p.y) < 2.5f && fabsf(d.x - p.x) + fabsf(d.z - p.z) < 14) for (size_t k = 0; k < props.size(); k++) { uint32_t si = k < propSolid_.size() ? propSolid_[k] : ~0u; if (si == ~0u) continue; auto& s = s_[si]; float R = 1.0f + it * .45f; if (s.lo.y > d.y + 2 || s.hi.y < d.y || s.lo.x > d.x + R || s.hi.x < d.x - R || s.lo.z > d.z + R || s.hi.z < d.z - R) continue; props[k].model = nullptr; propSolid_[k] = ~0u; s.lo.y = -91; s.hi.y = -90; gone++; } }
        if (gone) printf("Tueren frei: %d Teile\n", gone); if (!gone) break; size_t w = 0; for (size_t k = 0; k < props.size(); k++) if (props[k].model) { props[w] = props[k]; propSolid_[w++] = propSolid_[k]; } props.resize(w); propSolid_.resize(w); finishGrid(); }
    for (auto& [n, v] : spots) for (auto& q : v) { vec3 b = q.pos; float bd = 1e9f; bool reach = map != 0; for (int j = -5; j <= 5; j++) for (int i = -5; i <= 5; i++) { vec3 c(floorf(q.pos.x) + i + .5f, 0, floorf(q.pos.z) + j + .5f); int gi = (int)c.x - X0 - (c.x < 0), gj = (int)c.z - Z0 - (c.z < 0); if (gi < 0 || gj < 0 || gi >= GX || gj >= GZ || !cost_[gj * GX + gi] || cost_[gj * GX + gi] > 2 || (reach && flowDist({c.x, 0, c.z}, GOAL) > 5e4f)) continue; float g = ground(c.x, c.z, q.pos.y + .3f, .3f), d = length(vec3(c.x - q.pos.x, (g - q.pos.y) * 4, c.z - q.pos.z)); if (d < bd) { bd = d; b = {c.x, g, c.z}; } } q.pos = b; } // Orte auf freien Boden ruecken
    { vec3 t = map ? start.pos : vec3(42, 0, -95); int b = -1; float bd = 1e9f; for (int i = 0; i < (int)cars.size(); i++) { auto& c = cars[i]; float d = length(c.pos - t); if (!c.wreck && c.kind < 3 && d < bd) { bd = d; b = i; } } if (b >= 0) { cars[b].kind = 8; cars[b].tint = 0; placeCar(b, cars[b].pos, cars[b].yaw, true); } } // auf jeder Karte steht ein roter Sportwagen
}
void World::pier() {
    const float H = HALF; const vec3 rust{.23f, .075f, .04f}, teal{.035f, .15f, .15f}, ochre{.32f, .19f, .045f}, slate{.10f, .13f, .17f}, moss{.09f, .13f, .07f}, white{.33f, .34f, .33f};
    // Boden, in Kacheln unterteilt
    b_.use(M_ASPHALT, {.062f, .064f, .067f}); for (int z = -8; z < 6; z++) for (int x = -8; x < 8; x++) { float a = x * 7.5f, c = z * 7.5f; b_.quad({a, 0, c}, {a, 0, c + 7.5f}, {a + 7.5f, 0, c + 7.5f}, {a + 7.5f, 0, c}); }
    b_.use(M_CONCRETE, {.23f, .23f, .22f}); for (int x = -20; x < 20; x++) b_.box({x * 3.f, -3, H - .7f}, {x * 3.f + 2.97f, .16f, H + .4f}, .04f);
    b_.use(M_WATER, {0, 0, 0}); for (int z = 0; z < 17; z++) for (int x = -14; x < 14; x++) { float a = x * 34.f, c = H + z * 34.f, y = -1.5f; b_.quad({a, y, c}, {a, y, c + 34}, {a + 34, y, c + 34}, {a + 34, y, c}); }
    for (int x = -5; x <= 5; x++) { float px = x * 8.f + 2; solid({px - .24f, 0, H - 1.35f}, {px + .24f, .62f, H - .87f}, M_METAL, {.09f, .09f, .09f}, 3, .08f); b_.cyl({px, .5f, H - 1.1f}, {px, .68f, H - 1.1f}, .34f, .30f, 14); }
    // Lagerhaeuser ringsum mit dunklen Gassen, aus denen die Ertrunkenen kommen
    const vec3 br{.20f, .085f, .055f}, br2{.15f, .10f, .075f}; float o = H + 13;
    building(-o, -o, -26, -H, 11, br); building(-20, -o, 4, -H, 9, br2); building(10, -o, 27, -H, 13, br); building(33, -o, o, -H, 10, br2);
    building(-o, -H, -H, -24, 10, br2); building(-o, -18, -H, 10, 12, br); building(-o, 16, -H, H, 9, br2);
    building(H, -H, o, -16, 11, br); building(H, -10, o, 14, 9, br2); building(H, 20, o, H, 12, br);
    // Gassen hinten verschliessen
    for (auto q : {vec2(-o - 2, 3.4f), vec2(10.6f, o + 2)}) solid({q.x, 0, -o - 1}, {q.y, q.y > 20 ? 9.f : 9.f, -o}, M_CONCRETE, {.1f, .1f, .1f}, 50, 0, true, false); solid({-o - 1, 0, -o}, {-o, 14, H}, M_CONCRETE, {.1f, .1f, .1f}, 50, 0, true, false); solid({o, 0, -o}, {o + 1, 14, H}, M_CONCRETE, {.1f, .1f, .1f}, 50, 0, true, false);
    for (float x : {-23.f, 7.f, 30.f}) spawns.push_back({x, 0, -H - 9}); for (float z : {-21.f, 13.f}) spawns.push_back({-H - 9, 0, z}); for (float z : {-13.f, 17.f}) spawns.push_back({H + 9, 0, z});
    for (float x : {-38.f, -27.f, -14.f, -3.f, 9.f, 19.f, 30.f}) spawns.push_back({x, -2.2f, H + 1.2f});
    // Container: Gassen, Deckung, Engstellen
    container(-32, -7, 0, false, true, moss); container(-28, 8, 0, true, false, ochre); container(-34, 22, 0, true, true, teal); container(-34, 22, 2.6f, true, false, slate); container(-22, 27, 0, false, true, rust);
    container(14, 11, 0, false, false, teal, true); container(-13, 13, 0, true, false, white);
    container(32, -4, 0, false, false, teal); container(29, 6, 0, false, true, rust); container(29, 6, 2.6f, false, false, slate); container(24, 27, 0, true, true, moss); container(24, 30, 0, true, true, ochre); container(24, 28.5f, 2.6f, true, true, teal);
    container(4, 30, 0, true, false, slate); container(-6, 24, 0, false, false, ochre);
    // Kisten und Betonleitwaende: niedrig, werden uebersprungen und ueberklettert
    for (auto c : {vec3(-9, 1.1f, -4), vec3(-9.2f, .9f, -2.8f), vec3(9, 1.1f, -5), vec3(10.3f, 1.1f, -5.1f), vec3(6, 1.0f, 9), vec3(-19, 1.1f, 3), vec3(-20.2f, .9f, 3.2f), vec3(22, 1.1f, -2), vec3(-3, 1.1f, 17), vec3(9, 1.0f, 21), vec3(-37, 1.1f, 6), vec3(38, 1.1f, 13), vec3(25, 1.1f, 15)}) crate(c.x, c.z, c.y);
    auto barrier = [&](float x, float z, bool ax, bool hz) { vec3 e = ax ? vec3(1.5f, 0, .28f) : vec3(.28f, 0, 1.5f), t = ax ? vec3(1.5f, 0, .13f) : vec3(.13f, 0, 1.5f); solid(vec3(x, 0, z) - e, vec3(x, .32f, z) + e, M_CONCRETE, {.25f, .25f, .24f}, 6, .05f); solid(vec3(x, .32f, z) - t, vec3(x, .92f, z) + t, hz ? M_HAZARD : M_CONCRETE, {.25f, .25f, .24f}, 6, .03f); };
    barrier(-5, -8, true, true); barrier(-1.8f, -8, true, false); barrier(5, -9, true, true); barrier(-8, 5, false, true); barrier(8.5f, 3.5f, false, false); barrier(0, 10.5f, true, true); barrier(3.3f, 10.5f, true, false); barrier(-26, 36, true, true); barrier(12, 37, true, true); barrier(-10, 36, true, false); barrier(38, 28, false, true);
    // Notstromaggregat in der Mitte
    solid({-1.7f, 0, -1}, {1.7f, .25f, 1}, M_CONCRETE, {.2f, .2f, .2f}, 4, .04f); solid({-1.5f, .25f, -.8f}, {1.1f, 1.75f, .8f}, M_METAL, {.36f, .20f, .03f}, 18, .05f, false);
    { // Stromaggregat: Haube mit Lamellen, Tueren, Bedienfeld, Tankstutzen, Auspuff
        const vec3 Y{.30f, .165f, .03f}, D{.045f, .046f, .05f}; b_.use(M_METAL, D).box({-1.52f, .25f, -.82f}, {1.12f, .42f, .82f}, .03f); b_.use(M_METAL, Y).box({-1.5f, .42f, -.78f}, {1.1f, 1.68f, .78f}, .06f); b_.box({-1.54f, 1.66f, -.83f}, {1.14f, 1.76f, .83f}, .035f);
        for (float q : {-1.f, 1.f}) { auto bx = [&](float x0, float x1, float y0, float y1, float a, float b, float ch) { b_.box({x0, y0, std::min(q * a, q * b)}, {x1, y1, std::max(q * a, q * b)}, ch); };
            for (int k = 0; k < 2; k++) { float x = -1.38f + k * .80f; b_.use(M_METAL, Y * .92f); bx(x, x + .74f, .50f, 1.58f, .775f, .80f, .012f); b_.use(M_RUBBER, {.01f, .01f, .01f}); bx(x + .10f, x + .64f, .92f, 1.48f, .798f, .803f, 0); b_.use(M_METAL, Y * .8f); for (int i = 0; i < 9; i++) bx(x + .09f, x + .65f, .93f + i * .062f, .955f + i * .062f, .80f, .835f, .006f); b_.use(M_GUN, {.05f, .05f, .05f}); bx(x + .60f, x + .69f, .68f, .72f, .80f, .83f, .006f); for (float y : {.60f, 1.45f}) bx(x - .015f, x + .025f, y, y + .09f, .80f, .82f, .004f); }
            b_.use(M_METAL, D); bx(.28f, .98f, .86f, 1.58f, .775f, .81f, .012f); b_.use(M_HAZARD, {1, 1, 1}); bx(.28f, .98f, .50f, .66f, .775f, .785f, 0); }
        b_.use(M_GUN, {.30f, .30f, .29f}).box({.34f, 1.26f, .808f}, {.92f, 1.52f, .816f}, .004f); for (int i = 0; i < 2; i++) { b_.use(M_GUN, {.02f, .02f, .02f}).cyl({.45f + i * .16f, 1.40f, .81f}, {.45f + i * .16f, 1.40f, .83f}, .062f, .062f, 20); b_.use(M_PLASTER2, {.8f, .78f, .7f}).cyl({.45f + i * .16f, 1.40f, .828f}, {.45f + i * .16f, 1.40f, .832f}, .052f, .052f, 20); b_.use(M_GUN, {.5f, .02f, .02f}).box({.447f + i * .16f, 1.385f, .831f}, {.453f + i * .16f, 1.44f, .834f}); }
        b_.use(M_POLYMER, {.45f, .02f, .02f}).cyl({.80f, 1.02f, .80f}, {.80f, 1.02f, .85f}, .045f, .04f, 18); b_.use(M_GUN, {.05f, .05f, .05f}).cyl({.52f, 1.02f, .80f}, {.52f, 1.02f, .83f}, .05f, .05f, 18); b_.box({.51f, .98f, .82f}, {.53f, 1.07f, .855f}, .004f); // Not-Aus und Drehschalter
        b_.use(M_METAL, {.06f, .05f, .045f}).cyl({1.32f, .5f, -.3f}, {1.32f, 1.95f, -.3f}, .11f, .11f, 20); b_.cyl({1.32f, 1.95f, -.3f}, {1.32f, 2.55f, -.3f}, .055f, .055f, 16); b_.cyl({1.05f, .8f, -.3f}, {1.32f, .8f, -.3f}, .05f, .05f, 12); b_.use(M_GUN, {.25f, .02f, .02f}).cyl({-1.1f, 1.75f, .35f}, {-1.1f, 1.84f, .35f}, .09f, .08f, 20); // Auspuff, Tankdeckel
        b_.use(M_RUBBER, {.02f, .02f, .02f}); for (int i = 0; i < 10; i++) { float a = i * .1f; b_.cyl({.9f + a * 1.3f, .35f - .28f * sinf(std::min(1.f, a * 1.6f) * PI / 2), .86f + a * .8f}, {.9f + (a + .1f) * 1.3f, .35f - .28f * sinf(std::min(1.f, (a + .1f) * 1.6f) * PI / 2), .86f + (a + .1f) * .8f}, .032f, .032f, 10); } }
    b_.use(M_EMISSIVE, {.1f, 1.6f, .5f}).cyl({.80f, 1.36f, .815f}, {.80f, 1.36f, .828f}, .016f, .016f, 12); b_.use(M_EMISSIVE, {1.8f, .5f, .1f}).cyl({.80f, 1.44f, .815f}, {.80f, 1.44f, .828f}, .016f, .016f, 12);
    street();
    // Lampen: Natriumgelb gegen kaltes Mondlicht
    const vec3 na{62, 33, 10}, co{26, 36, 42}; lamp(-6, -6, na, .7f, .7f, 0); lamp(7, 6.5f, na, -.7f, -.7f, 0); lamp(-25, 16, na, 1, 0, 0); lamp(19, 20, na, 0, -1, 1); lamp(-12, 40, co, 0, -1, 0); lamp(14, 40, co, 0, -1, 0); lamp(39, 2, na, -1, 0, 0); lamp(37, 37, na, -1, 0, 0); lamp(-38, 37, na, 1, 0, 0);
    // Portalkran ueber dem Kai
    vec3 cr{.30f, .10f, .03f}; for (float x : {-32.f, -20.f}) for (float z : {33.f, 42.5f}) { solid({x - .4f, 0, z - .4f}, {x + .4f, 17, z + .4f}, M_METAL, cr, 5, .05f, true, false); }
    b_.use(M_METAL, cr); for (float x : {-32.f, -20.f}) { b_.box({x - .35f, 16.4f, 26}, {x + .35f, 17.6f, 78}, .05f); b_.box({x - .2f, 6, 33}, {x + .2f, 6.6f, 42.5f}, .03f); b_.cyl({x, 6.5f, 33}, {x, 16.5f, 42.5f}, .12f, .12f, 8); }
    for (int k = 0; k < 7; k++) { float z = 27 + k * 8.f; b_.box({-32, 16.8f, z}, {-20, 17.3f, z + .4f}, .03f); } b_.use(M_METAL, {.12f, .13f, .13f}).box({-28.5f, 14.4f, 45}, {-23.5f, 16.3f, 49}, .08f); for (float x : {-28.f, -24.f}) b_.cyl({x, 8, 47}, {x, 14.5f, 47}, .03f, .03f, 6); b_.box({-29, 7.7f, 45.8f}, {-23, 8, 48.2f}, .04f); b_.use(M_EMISSIVE, {3.5f, .2f, .1f}).sphere({-32, 17.9f, 78}, .18f); b_.sphere({-20, 17.9f, 78}, .18f);
    // Leuchtturm auf der Mole
    vec3 L(beacon.x, 0, beacon.z); b_.use(M_CONCRETE, {.2f, .2f, .19f}).cyl(L + vec3(0, -3, 0), L + vec3(0, .8f, 0), 6.5f, 5.8f, 24); for (int k = 0; k < 5; k++) b_.use(M_CONCRETE, k & 1 ? vec3(.30f, .05f, .04f) : vec3(.42f, .42f, .40f)).cyl(L + vec3(0, .8f + k * 4.2f, 0), L + vec3(0, 5.f + k * 4.2f, 0), 2.7f - k * .2f, 2.5f - k * .2f, 28, false);
    b_.use(M_METAL, {.08f, .08f, .08f}).cyl(L + vec3(0, 21.8f, 0), L + vec3(0, 22.2f, 0), 2.5f, 2.5f, 24); b_.cyl(L + vec3(0, 24.8f, 0), L + vec3(0, 26.6f, 0), 1.6f, .1f, 20); b_.use(M_EMISSIVE, {9, 7.6f, 5.2f}).cyl(L + vec3(0, 22.4f, 0), L + vec3(0, 24.4f, 0), .55f, .55f, 14); b_.use(M_METAL, {.08f, .08f, .08f}); for (int k = 0; k < 8; k++) { float a = k * PI / 4; vec3 r(cosf(a) * 1.35f, 0, sinf(a) * 1.35f); b_.cyl(L + r + vec3(0, 22.2f, 0), L + r + vec3(0, 24.9f, 0), .05f, .05f, 6); }
    // Silhouetten: Frachter auf Reede, Stadt im Norden
    city(); airfield(); ship(); island(); backdrop();
}
void World::addSolid(uint32_t k) {
    auto& s = s_[k]; int i0 = std::max(0, (int)floorf((s.lo.x - 1.5f - X0) / 4)), i1 = std::min(TX - 1, (int)floorf((s.hi.x + 1.5f - X0) / 4)), j0 = std::max(0, (int)floorf((s.lo.z - 1.5f - Z0) / 4)), j1 = std::min(TZ - 1, (int)floorf((s.hi.z + 1.5f - Z0) / 4));
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) grid_[j * TX + i].push_back(k);
}
void World::finishGrid() {
    grid_.assign(TX * TZ, {}); for (uint32_t k = 0; k < s_.size(); k++) addSolid(k); seen_.assign(s_.size() + 256, 0);
    cost_.assign(GX * GZ, 1); edge_.assign(GX * GZ, 0); auto& fl = flr_; fl.assign(GX * GZ, 0);
    for (int j = 0; j < GZ; j++) for (int i = 0; i < GX; i++) { float wx = i + X0 + .5f, wz = j + Z0 + .5f, b = map && (wx < bounds.x || wx > bounds.z || wz < bounds.y || wz > bounds.w) ? -9.f : base(wx, wz); fl[j * GX + i] = b; if (b < -8 || (map != 4 && b < -1 && b > -3) || i < 14 || i > GX - 15) cost_[j * GX + i] = 0; }
    auto cells = [&](float lo, float hi, float off, int o0, int n, int& a, int& b) { a = std::max(0, (int)ceilf(lo - o0 - off)); b = std::min(n - 1, (int)floorf(hi - o0 - off)); };
    for (auto& s : s_) { if (s.hi.y < -50 || s.terrace) continue; int i0, i1, j0, j1; cells(s.lo.x - .42f, s.hi.x + .42f, .5f, X0, GX, i0, i1); cells(s.lo.z - .42f, s.hi.z + .42f, .5f, Z0, GZ, j0, j1);
        for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { uint8_t& c = cost_[j * GX + i]; float f = fl[j * GX + i]; if (s.lo.y >= f + 1.4f || s.hi.y <= f + .02f) continue; if (s.hi.y > f + 1.3f) c = 0; else if (c) c = std::max<uint8_t>(c, s.hi.y > f + .4f ? 5 : 2); }
        if (s.hi.y - s.lo.y < .3f) continue; // duenne Hindernisse genau zwischen zwei Zellen
        for (int e = 0; e < 2; e++) { cells(s.lo.x - .36f, s.hi.x + .36f, e ? .5f : 1.f, X0, GX, i0, i1); cells(s.lo.z - .36f, s.hi.z + .36f, e ? 1.f : .5f, Z0, GZ, j0, j1); for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { float f = fl[j * GX + i]; if (s.lo.y < f + 1.4f && s.hi.y > f + .75f && !(s.walk && s.hi.y < f + 1.3f)) edge_[j * GX + i] |= 1 << e; else if (s.lo.y < f + 1.4f && s.hi.y > f + .39f) edge_[j * GX + i] |= 4 << e; /* nur zum Klettern: Fenster, Tresen */ } } }
    auto& g = fld_[GOAL]; g.last = -1; g.x0 = X0; g.z0 = Z0; g.w = GX; g.h = GZ; g.d.assign(GX * GZ, 1e9f); for (int i = 0; i < 4; i++) { fld_[i].w = fld_[i].h = WIN; fld_[i].x0 = -WIN / 2; fld_[i].z0 = -WIN / 2; fld_[i].d.assign(WIN * WIN, 1e9f); }
}
vec3 World::carHalf(int k) { const vec3 h[9] = {{.92f, .74f, 2.25f}, {.93f, .80f, 2.35f}, {1.0f, 1.12f, 2.6f}, {.92f, .74f, 2.25f}, {1.05f, 1.28f, 2.85f}, {1.1f, .95f, 2.4f}, {1.25f, 1.5f, 3.6f}, {1.42f, 1.2f, 3.45f}, {.98f, .68f, 2.28f}}; return h[k]; }
void World::placeCar(int i, vec3 p, float yaw, bool on) {
    auto& c = cars[i]; c.pos = p; c.yaw = yaw; vec3 h = carHalf(c.kind); float cc = fabsf(cosf(yaw)), ss = fabsf(sinf(yaw)); vec3 e(h.x * cc + h.z * ss, 0, h.x * ss + h.z * cc); if (cc > .1f && ss > .1f) e *= .86f;
    if (c.solid < 0) { c.solid = (int)s_.size(); s_.push_back({}); } uint32_t k = (uint32_t)c.solid; if (!grid_.empty()) for (auto& t : grid_) { auto it = std::find(t.begin(), t.end(), k); if (it != t.end()) t.erase(it); }
    s_[k] = on ? Solid{{p.x - e.x, p.y, p.z - e.z}, {p.x + e.x, p.y + h.y * 2, p.z + e.z}, M_METAL, 8, true} : Solid{{p.x, -90, p.z}, {p.x, -89, p.z}, M_METAL, 0, false}; if (seen_.size() < s_.size()) seen_.resize(s_.size() + 256, 0); if (!grid_.empty() && on) addSolid(k);
}
static bool slab(const Solid& s, vec3 o, vec3 inv, float& t0, float& t1, int& ax) {
    t0 = 0; ax = -1; for (int k = 0; k < 3; k++) { float a = (s.lo[k] - o[k]) * inv[k], b = (s.hi[k] - o[k]) * inv[k]; if (a > b) std::swap(a, b); if (a > t0) { t0 = a; ax = k; } t1 = std::min(t1, b); if (t0 > t1) return false; } return true;
}
static vec3 invDir(vec3 d) { auto f = [](float v) { return 1.f / (fabsf(v) < 1e-7f ? (v < 0 ? -1e-7f : 1e-7f) : v); }; return {f(d.x), f(d.y), f(d.z)}; }
// Nur Bauteile nahe am Strahl pruefen: alle 2 m eine Rasterzelle (Zellen ueberlappen um 1,5 m)
template <class F> void World::along(vec3 o, vec3 d, float len, F f) const {
    if (++stamp_ == 0) { std::fill(seen_.begin(), seen_.end(), 0); stamp_ = 1; } const uint32_t st = stamp_; const std::vector<uint32_t>* last = nullptr; // jedes Bauteil nur einmal
    for (float t = 0;; t += 2) { float u = std::min(t, len); auto& c = near_(o.x + d.x * u, o.z + d.z * u); if (&c != last) { last = &c; for (auto k : c) { if (seen_[k] == st) continue; seen_[k] = st; if (!f(s_[k])) return; } } if (t >= len) return; }
}
bool World::raycast(vec3 o, vec3 d, float maxT, RayHit& h) const {
    vec3 inv = invDir(d); h.t = maxT; bool hit = false;
    along(o, d, maxT, [&](const Solid& s) { float a, b = h.t; int ax; if (slab(s, o, inv, a, b, ax) && ax >= 0 && a < h.t) { h.t = a; h.n = {}; h.n[ax] = d[ax] > 0 ? -1.f : 1.f; h.mat = s.mat; hit = true; } return true; });
    if (d.y < 0 && base(o.x + d.x * (-o.y / d.y), o.z + d.z * (-o.y / d.y)) > -1) { float t = -o.y / d.y; if (t > 0 && t < h.t) { h.t = t; h.n = {0, 1, 0}; h.mat = M_ASPHALT; hit = true; } }
    return hit;
}
bool World::sight(vec3 a, vec3 b) const { vec3 inv = invDir(b - a); float L = length(b - a); bool free = true; along(a, normalize(b - a), L, [&](const Solid& s) { float t0, t1 = 1; int ax; if (slab(s, a, inv, t0, t1, ax)) free = false; return free; }); return free; }
float World::soundLoss(vec3 a, vec3 b) const {
    vec3 d = b - a, inv = invDir(d); float L = length(d), db = 0;
    if (L > 1e-3f) along(a, d / L, std::min(L, 400.f), [&](const Solid& s) { float t0, t1 = 1; int ax; if (slab(s, a, inv, t0, t1, ax)) { float in = (t1 - t0) * L; db += s.absorbDb * sat(.35f + in * .5f); } return db < 90; }); // je laenger der Weg im Material, desto mehr
    return db;
}
float World::ground(float x, float z, float feet, float step) const {
    float g = base(x, z);
    for (auto k : near_(x, z)) { auto& s = s_[k]; if (s.walk && x > s.lo.x - .18f && x < s.hi.x + .18f && z > s.lo.z - .18f && z < s.hi.z + .18f && s.hi.y <= feet + step && s.hi.y > g) g = s.hi.y; }
    return g;
}
float World::push(vec3& p, float r, float height, float step, bool player) const {
    float climb = 0;
    for (int it = 0; it < 2; it++) for (auto k : near_(p.x, p.z)) {
        auto& s = s_[k]; if (s.hi.y <= p.y + step || s.lo.y >= p.y + height || (s.terrace && !s.walk)) continue;
        float cx = clampf(p.x, s.lo.x, s.hi.x), cz = clampf(p.z, s.lo.z, s.hi.z), dx = p.x - cx, dz = p.z - cz, d2 = dx * dx + dz * dz; if (d2 >= r * r) continue;
        if (s.hi.y - p.y < 1.45f && s.walk) climb = std::max(climb, s.hi.y);
        if (d2 > 1e-8f) { float d = sqrtf(d2), m = (r - d) / d; p.x += dx * m; p.z += dz * m; }
        else { float e[4] = {p.x - s.lo.x, s.hi.x - p.x, p.z - s.lo.z, s.hi.z - p.z}; int m = 0; for (int q = 1; q < 4; q++) if (e[q] < e[m]) m = q; if (m == 0) p.x = s.lo.x - r; else if (m == 1) p.x = s.hi.x + r; else if (m == 2) p.z = s.lo.z - r; else p.z = s.hi.z + r; }
    }
    if (player && wet(p.x, p.z)) { // Ufer: nicht ins Wasser laufen
        for (float q = .1f; q < 4; q += .1f) { bool ok = false; for (int k = 0; k < 16 && !ok; k++) { float a = k * PI / 8, x = p.x + cosf(a) * q, z = p.z + sinf(a) * q; if (!wet(x, z)) { p.x = x; p.z = z; ok = true; } } if (ok) break; } } if (player) { p.x = clampf(p.x, bounds.x + .5f, bounds.z - .5f); p.z = clampf(p.z, bounds.y + .5f, bounds.w - .5f); }
    return climb;
}
void World::block(int i, bool on) { if (barrSolid_[i] < 0) return; auto& s = s_[barrSolid_[i]]; s.lo.y = on ? 0.f : -90.f; s.hi.y = on ? 1.85f : -88.f; }
void World::flowTo(vec3 t, int fi) {
    Field& F = fld_[fi]; int gi = (int)clampf(floorf(t.x) - X0, 0, GX - 1), gj = (int)clampf(floorf(t.z) - Z0, 0, GZ - 1); if (fi == GOAL) { if (F.last == gj * GX + gi) return; F.last = gj * GX + gi; } else { F.x0 = clampf(floorf(t.x) - WIN / 2, X0, X0 + GX - WIN); F.z0 = clampf(floorf(t.z) - WIN / 2, Z0, Z0 + GZ - WIN); }
    const int W = F.w, H = F.h, ox = F.x0 - X0, oz = F.z0 - Z0; auto& dist = F.d; std::fill(dist.begin(), dist.end(), 1e9f); const uint8_t* cst = &cost_[oz * GX + ox]; const uint8_t* edg = &edge_[oz * GX + ox]; int ti = gi - ox, tj = gj - oz;
    using Q = std::pair<float, int>; static std::vector<Q> hp; hp.clear(); auto push = [&](float d, int k) { hp.push_back({d, k}); std::push_heap(hp.begin(), hp.end(), std::greater<Q>()); };
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int a = ti + i, b = tj + j; if (a < 0 || b < 0 || a >= W || b >= H) continue; if (cst[b * GX + a] || (!i && !j)) { dist[b * W + a] = (i || j) ? 1.f : 0.f; push(dist[b * W + a], b * W + a); } }
    auto E = [&](int x, int y) { return edg[y * GX + x]; }; const float* fl = &flr_[oz * GX + ox];
    if (hp.size() <= 1 && !(ti >= 0 && tj >= 0 && ti < W && tj < H && cst[tj * GX + ti])) { // Ziel steht dicht an einer Wand in gesperrten Feldern: von allen sichtbaren freien Feldern ringsum aus suchen
        for (int j = -4; j <= 4; j++) for (int i = -4; i <= 4; i++) { int a = ti + i, b = tj + j; if (a < 0 || b < 0 || a >= W || b >= H || !cst[b * GX + a]) continue; vec3 q(a + F.x0 + .5f, fl[b * GX + a], b + F.z0 + .5f); if (fabsf(q.y - t.y) > 1.2f || !sight(t + vec3(0, 1, 0), q + vec3(0, 1, 0))) continue; float d = 1 + sqrtf(float(i * i + j * j)); if (d < dist[b * W + a]) { dist[b * W + a] = d; push(d, b * W + a); } } }
    while (!hp.empty()) {
        auto [d, k] = hp.front(); std::pop_heap(hp.begin(), hp.end(), std::greater<Q>()); hp.pop_back(); if (d > dist[k]) continue; int x = k % W, y = k / W;
        for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { if (!i && !j) continue; int a = x + i, b = y + j; if (a < 0 || b < 0 || a >= W || b >= H || !cst[b * GX + a]) continue; { float dh = fl[y * GX + x] - fl[b * GX + a]; if (dh > .75f || dh < -4.2f) continue; } if ((!j && (E(std::min(x, a), y) & 1)) || (!i && (E(x, std::min(y, b)) & 2))) continue; if (i && j && ((E(std::min(x, a), y) & 1) || (E(std::min(x, a), b) & 1) || (E(x, std::min(y, b)) & 2) || (E(a, std::min(y, b)) & 2))) continue; if (i && j && (!cst[y * GX + a] || !cst[b * GX + x])) continue; float cc = cst[b * GX + a], n = d + (fi == GOAL && cc > 2 ? 400.f : cc) * (i && j ? 1.414f : 1.f) + (fi == GOAL && ((i && ((E(std::min(x, a), y) | E(std::min(x, a), b)) & 4)) || (j && ((E(x, std::min(y, b)) | E(a, std::min(y, b))) & 8))) ? 6000.f : 0.f); int m = b * W + a; if (n < dist[m]) { dist[m] = n; push(n, m); } }
    }
}
void World::dump(vec3 p, int r) const { int x = (int)floorf(p.x) - X0, y = (int)floorf(p.z) - Z0; for (int j = std::max(0, y - r); j <= std::min(GZ - 1, y + r); j++) { std::string a, b; for (int i = std::max(0, x - r); i <= std::min(GX - 1, x + r); i++) { int k = j * GX + i, e = edge_[k]; a += i == x && j == y ? '@' : !cost_[k] ? '#' : cost_[k] > 1 ? '+' : '.'; a += e & 1 ? '|' : e & 4 ? '!' : ' '; b += e & 2 ? '-' : e & 8 ? '~' : ' '; b += ' '; } printf("%s\n%s\n", a.c_str(), b.c_str()); } fflush(stdout); }
float World::flowDist(vec3 p, int fi) const { const Field& F = fld_[fi]; int x = (int)floorf(p.x) - F.x0, y = (int)floorf(p.z) - F.z0; return x < 0 || y < 0 || x >= F.w || y >= F.h ? 1e9f : F.d[y * F.w + x]; }
vec3 World::flow(vec3 p, int fi) const { const Field& F = fld_[fi]; auto& dist = F.d; const int W = F.w;
    int x = (int)floorf(p.x) - F.x0, y = (int)floorf(p.z) - F.z0; if (x < 1 || y < 1 || x > W - 2 || y > F.h - 2) return {}; const uint8_t* edg = &edge_[(F.z0 - Z0) * GX + F.x0 - X0]; auto E = [&](int a, int b) { return edg[b * GX + a]; }; float best = dist[y * W + x]; vec3 r; const float* fl = &flr_[(F.z0 - Z0) * GX + F.x0 - X0];
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int a = x + i, b = y + j; if ((!j && i && (E(std::min(x, a), y) & 1)) || (!i && j && (E(x, std::min(y, b)) & 2))) continue; if (i && j && ((E(std::min(x, a), y) & 1) || (E(std::min(x, a), b) & 1) || (E(x, std::min(y, b)) & 2) || (E(a, std::min(y, b)) & 2))) continue; if (i && j && (dist[y * W + a] > 1e8f || dist[b * W + x] > 1e8f)) continue; float d = dist[b * W + a]; if (fi == GOAL && ((i && ((E(std::min(x, a), y) | E(std::min(x, a), b)) & 4)) || (j && ((E(x, std::min(y, b)) | E(a, std::min(y, b))) & 8)))) d += 6000; if (d < best) { float dh = fl[b * GX + a] - fl[y * GX + x]; if (dh > .75f || dh < -4.2f) continue;  best = d; r = vec3(a + F.x0 + .5f - p.x, 0, b + F.z0 + .5f - p.z); } }
    if (best > 1e8f) for (int j = -4; j <= 4; j++) for (int i = -4; i <= 4; i++) { // selbst in einem gesperrten Randfeld: zum guenstigsten sichtbaren freien Feld
        int a = x + i, b = y + j; if (a < 0 || b < 0 || a >= W || b >= F.h || dist[b * W + a] > 1e8f) continue; vec3 q(a + F.x0 + .5f, fl[b * GX + a], b + F.z0 + .5f); float d = dist[b * W + a] + 2 * sqrtf(float(i * i + j * j)); if (d < best && fabsf(q.y - p.y) < 1.2f && sight(p + vec3(0, 1, 0), q + vec3(0, 1, 0))) { best = d; r = vec3(q.x - p.x, 0, q.z - p.z); } }
    return normalize(r);
}
