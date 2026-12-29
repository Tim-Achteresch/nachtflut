#include "zombies.h"

static const vec3 J[B_COUNT] = {{0, .98f, 0}, {0, 1.10f, 0}, {0, 1.52f, -.01f}, {-.19f, 1.42f, 0}, {-.33f, 1.17f, 0}, {.19f, 1.42f, 0}, {.33f, 1.17f, 0}, {-.10f, .94f, 0}, {-.115f, .50f, 0}, {.10f, .94f, 0}, {.115f, .50f, 0}, {-.12f, .09f, .01f}, {.12f, .09f, .01f}};
static const int PARENT[B_COUNT] = {-1, 0, 1, 1, 3, 1, 5, 0, 7, 0, 9, 8, 10};

// Blickrichtung des Koerpers ist -Z.
struct Body { float fat, limb; Kind kind; };
static float sdBody(vec3 p, const Body& b, float d[B_COUNT]) {
    float f = b.fat, l = b.limb; vec3 m(fabsf(p.x), p.y, p.z); bool L = p.x < 0;
    for (int i = 0; i < B_COUNT; i++) d[i] = 10;
    d[B_PELVIS] = smin(sdEllipsoid(p, {0, .97f, .01f}, {.155f * f, .115f, .115f * f}), sdCapsule(p, {0, 1.0f, 0}, {0, 1.13f, .005f}, .115f * f, .105f * f), .06f);
    float rib = sdEllipsoid(p, {0, 1.30f, .015f}, {.175f * f, .19f, .118f * f}); rib = smin(rib, sdCapsule(m, {.03f, 1.43f, .02f}, {.185f * f, 1.425f, .01f}, .062f * f, .058f * l), .07f);
    d[B_CHEST] = smin(rib, sdCapsule(p, {0, 1.42f, .02f}, {0, 1.55f, -.01f}, .062f * f, .052f * f), .05f);
    if (b.kind == Kind::Howler) d[B_CHEST] = smin(d[B_CHEST], sdEllipsoid(p, {0, 1.47f, -.07f}, {.085f, .085f, .085f}), .04f); // Kehlsack
    // Kopf: Schaedel, Kiefer, Nase, Augenhoehlen, offener Mund
    float h = sdEllipsoid(p, {0, 1.675f, .005f}, {.077f, .100f, .096f}); h = smin(h, sdEllipsoid(p, {0, 1.60f, -.035f}, {.052f, .055f, .062f}), .04f); h = smin(h, sdEllipsoid(m, {.045f, 1.645f, -.060f}, {.022f, .018f, .022f}), .02f);
    h = smin(h, sdCapsule(p, {0, 1.675f, -.092f}, {0, 1.643f, -.108f}, .009f, .014f), .015f); h = smin(h, sdCapsule(m, {.012f, 1.693f, -.088f}, {.05f, 1.69f, -.073f}, .011f, .010f), .012f); h = smin(h, sdEllipsoid(m, {.078f, 1.66f, .012f}, {.010f, .030f, .019f}), .01f);
    h = -smin(-h, sdEllipsoid(m, {.031f, 1.671f, -.095f}, {.017f, .013f, .018f}), .012f); h = -smin(-h, sdEllipsoid(p, {0, 1.596f, -.098f}, {.026f, .021f, .035f}), .01f); d[B_HEAD] = h;
    int ua = L ? B_LUARM : B_RUARM, fa = L ? B_LFARM : B_RFARM, th = L ? B_LTHIGH : B_RTHIGH, sh = L ? B_LSHIN : B_RSHIN, ft = L ? B_LFOOT : B_RFOOT;
    d[ua] = smin(sdCapsule(m, {.19f * (.6f + .4f * f), 1.42f, 0}, {.33f, 1.17f, 0}, .056f * l, .040f * l), sdEllipsoid(m, {.245f, 1.32f, -.012f}, {.048f * l, .075f, .046f * l}), .03f);
    vec3 el(.33f, 1.17f, 0), wr(.44f, .95f, -.03f); float a = smin(sdCapsule(m, el, wr, .041f * l, .025f * l), sdEllipsoid(m, mix(el, wr, .3f), {.043f * l, .07f, .041f * l}), .03f); a = smin(a, sdEllipsoid(m, {.462f, .90f, -.037f}, {.022f, .046f, .036f}), .02f);
    for (int k = 0; k < 4; k++) { float z = -.066f + k * .020f, g = k == 0 || k == 3 ? .012f : 0; vec3 r(.476f, .862f, z), q(.492f, .822f + g, z - .006f), t(.482f, .785f + g, z - .014f); a = smin(a, std::min(sdCapsule(m, r, q, .0100f, .0088f), sdCapsule(m, q, t, .0086f, .0058f)), .008f); }
    a = smin(a, sdCapsule(m, {.452f, .905f, -.066f}, {.452f, .862f, -.098f}, .011f, .008f), .01f); d[fa] = a;
    d[th] = smin(sdCapsule(m, {.098f, .93f, 0}, {.115f, .50f, -.008f}, .086f * l, .054f * l), sdEllipsoid(m, {.105f, .76f, -.015f}, {.078f * l, .16f, .080f * l}), .04f);
    d[sh] = smin(sdCapsule(m, {.115f, .50f, -.008f}, {.12f, .11f, .015f}, .052f * l, .036f * l), sdEllipsoid(m, {.118f, .37f, .024f}, {.045f * l, .105f, .050f * l}), .03f);
    d[ft] = smin(sdCapsule(m, {.12f, .075f, .045f}, {.125f, .045f, -.13f}, .045f, .036f), sdCapsule(m, {.12f, .11f, .015f}, {.12f, .07f, .01f}, .042f, .046f), .03f);
    float r = smin(d[0], d[1], .06f); r = smin(r, d[2], .035f); r = smin(r, d[ua], .045f); r = smin(r, d[fa], .02f); float leg = smin(smin(d[th], d[sh], .03f), d[ft], .02f); return smin(r, leg, .035f);
}
static MeshData<SkinVertex> makeBody(const Body& b, float cell) {
    std::vector<vec3> P, N; MeshData<SkinVertex> m; float tmp[B_COUNT];
    auto region = [&](vec3 p) { // 0 Haut, 1 Hemd, 2 Hose, 3 Schuhe
        float n = sinf(p.x * 41 + p.y * 13) * sinf(p.z * 37 + p.x * 9) * .035f, ax = fabsf(p.x);
        if (p.y < .115f + n * .3f) return 3; if (p.y < 1.0f + n * .2f && ax < .27f && !(p.y > .8f && ax > .235f)) return p.y > .22f + n * 2 ? 2 : 0; if (p.y < 1.49f && p.y > .9f && ax < .30f + n) return b.kind == Kind::Brute && ax > .21f ? 0 : 1; return 0; };
    auto sdf = [&](vec3 p) { float d = sdBody(p, b, tmp); int r = region(p); if (r == 1) d -= .012f + .020f * smooth(1.25f, .98f, p.y); if (r == 1 || r == 2) d -= .010f + .005f * sinf(p.y * 46 + sinf(p.x * 21) * 2 + p.z * 13) * sinf(p.x * 27 + p.z * 31); if (r == 3) d -= .006f; return d; };
    surfaceNets(sdf, {-.62f, -.03f, -.27f}, {.62f, 1.83f, .27f}, cell, P, N, m.i);
    for (size_t i = 0; i < P.size(); i++) {
        vec3 p = P[i]; sdBody(p, b, tmp); SkinVertex v{p, N[i], {(float)b.kind, 0, 0}, (float)M_SKIN, {}, {}}; // Farben vergibt der Shader

        float w[B_COUNT], mn = 10; for (float d : tmp) mn = std::min(mn, d); for (int k = 0; k < B_COUNT; k++) w[k] = expf(-(tmp[k] - mn) * 55); float s = 0; int id[4]; float ww[4];
        for (int k = 0; k < 4; k++) { int q = 0; for (int j = 1; j < B_COUNT; j++) if (w[j] > w[q]) q = j; id[k] = q; ww[k] = w[q]; s += w[q]; w[q] = -1; }
        int rest = 255; for (int k = 3; k >= 0; k--) { v.bone[k] = (uint8_t)id[k]; int x = k ? (int)(ww[k] / s * 255) : rest; v.weight[k] = (uint8_t)x; rest -= x; }
        m.v.push_back(v);
    }
    return m;
}
void Zombies::init(Renderer& r) {
    const Body b[3] = {{.93f, .90f, Kind::Runner}, {1.42f, 1.42f, Kind::Brute}, {.82f, .80f, Kind::Howler}}; const float c[3] = {.0115f, .021f, .042f};
    for (int k = 0; k < 3; k++) for (int l = 0; l < 3; l++) mesh_[k][l] = r.upload(makeBody(b[k], c[l]));
}
void Zombies::spawn(vec3 p, Kind k, int wave, Rng& r) {
    Zombie z; z.kind = k; z.pos = p + vec3(r.range(-2, 2), 0, r.range(-1, 1)); z.seed = r.f(); z.phase = r.range(0, 6); z.growlIn = r.range(.5f, 5); z.skill = r.range(2.2f, 5.5f); z.strafe = r.range(-1, 1);
    float w = (float)wave; z.scale = r.range(.94f, 1.07f); z.hp = 62 + w * 6; z.speed = r.range(3.3f, 4.7f) + std::min(w * .14f, 1.5f); if (r.f() < .14f) z.speed *= .55f;
    if (k == Kind::Brute) { z.hp = 480 + w * 65; z.speed = 3.1f + w * .06f; z.scale = 1.34f; } if (k == Kind::Howler) { z.hp = 90 + w * 7; z.speed = 4.2f; z.scale = 1.09f; z.growlIn = r.range(3, 6); }
    z.maxHp = z.hp; if (p.y < -.5f) z.emerge = 1; z.fall = r.f() < .5f ? 1.f : -1.f; list.push_back(z);
}
void Zombies::pose(Zombie& z) const {
    float ph = z.phase, sp = length(vec3(z.vel.x, 0, z.vel.z)), run = sat(sp / 4.2f), t = ph, s = sinf(ph), c = cosf(ph), sd = z.seed * 20; float q = .5f + .5f * run;
    mat4 R[B_COUNT]; // Beugung um X: positiv kippt die Vorderseite (-Z) nach oben
    float lean = -(.16f + .34f * run), tw = sinf(ph) * .20f * run, brute = z.kind == Kind::Brute ? 1.f : 0.f;
    float bob = fabsf(c) * .05f * run - .05f * run, idle = sinf(t * .4f + sd);
    R[B_PELVIS] = rotY(tw * .5f) * rotX(lean * .35f) * rotZ(s * .05f); R[B_CHEST] = rotY(-tw * 1.3f) * rotX(lean * .8f) * rotZ(.06f * sinf(sd) + .03f * idle); R[B_HEAD] = rotY(.28f * sinf(sd * 3 + ph * .5f)) * rotX(-lean * .85f + .12f * sinf(ph * .9f + sd)) * rotZ(.3f * sinf(sd * 5));
    for (int k = 0; k < 2; k++) {
        float a = k ? s : -s, b = k ? c : -c, sg = k ? 1.f : -1.f; int th = k ? B_RTHIGH : B_LTHIGH, ua = k ? B_RUARM : B_LUARM;
        R[th] = rotX(a * .95f * q + .20f * run); float knee = std::max(0.f, b) * 1.35f * q + .18f; R[th + 1] = rotX(-knee); R[k ? B_RFOOT : B_LFOOT] = rotX(knee * .35f - a * .25f);
        float reach = .75f + .45f * sinf(sd * (2 + k) + ph * .35f), sw = -a * .7f * run; if (z.seed > .55f) reach *= .35f; if (brute > 0) reach *= .5f;
        float atk = 0; if (z.attack >= 0) { float u = z.attack; atk = u < .4f ? smooth(0, .4f, u) : 1 - smooth(.4f, 1, u); }
        R[ua] = rotX(reach + sw + atk * 1.5f) * rotZ(sg * (.18f + .15f * sinf(sd + k) - atk * .5f)) ; R[ua + 1] = rotX(.45f + .35f * sinf(ph * .8f + sd + k * 2) + .5f * run - atk * .5f);
    }
    if (z.stagger > 0) { float g = z.stagger; R[B_CHEST] = R[B_CHEST] * rotX(g * 1.1f) * rotY(g * z.fall * .7f); R[B_HEAD] = R[B_HEAD] * rotX(g * .6f); }
    float y = z.pos.y + bob; mat4 root = rotY(z.yaw);
    if (z.climb > 0) { R[B_LUARM] = rotX(2.3f); R[B_RUARM] = rotX(1.7f + .5f * s); R[B_LTHIGH] = rotX(1.2f); }
    if (z.dead) {
        float d = z.dead_t, k = smooth(0, .75f, d), im = k * k * (1 + .10f * sinf(sat((d - .7f) * 3) * PI)); float g = z.fall;
        for (int i : {B_LUARM, B_RUARM}) R[i] = rotX(mix(.6f, 1.7f * g, k)) * rotZ((i == B_LUARM ? -1.f : 1.f) * k * (1.0f + .5f * sinf(sd))); R[B_LTHIGH] = rotX(mix(.5f, .35f * sinf(sd * 2), k)); R[B_RTHIGH] = rotX(mix(-.1f, .4f * cosf(sd), k)); R[B_LSHIN] = rotX(-.9f * (1 - k) - .5f * k * z.seed); R[B_RSHIN] = rotX(-.6f * (1 - k) - .2f); R[B_CHEST] = rotX(-.1f * g) * rotZ(.25f * k * sinf(sd)); R[B_HEAD] = rotX(.3f * g * k) * rotY(k * .8f * sinf(sd * 3));
        root = root * rotX(g * PI * .5f * std::min(im, 1.f)); y = z.pos.y + mix(0, .13f, k) - (.35f * k * (1 - k)); // Drehpunkt sind die Fuesse
    }
    mat4 base = translate({z.pos.x, y, z.pos.z}) * root * scale(vec3(z.scale));
    mat4 G[B_COUNT]; for (int i = 0; i < B_COUNT; i++) { mat4 l = translate(J[i]) * R[i] * translate(-J[i]); G[i] = PARENT[i] < 0 ? base * l : G[PARENT[i]] * l; z.bones[i] = G[i]; }
    z.head = G[B_HEAD].point({0, 1.66f, -.01f}); z.chest = G[B_CHEST].point({0, 1.28f, 0});
}
void Zombies::update(float dt, const World& w, vec3 pl, float, bool alive, ZombieEvents& ev, Rng& rng) {
    static std::vector<int> cell[64 * 64]; static std::vector<int> used; for (int c : used) cell[c].clear(); used.clear();
    auto cid = [](vec3 p) { return (int)clampf((p.z + 64) / 2, 0, 63) * 64 + (int)clampf((p.x + 64) / 2, 0, 63); };
    for (int i = 0; i < (int)list.size(); i++) if (!list[i].dead) { int c = cid(list[i].pos); if (cell[c].empty()) used.push_back(c); cell[c].push_back(i); }
    for (int i = 0; i < (int)list.size(); i++) {
        Zombie& z = list[i]; z.flash = std::max(0.f, z.flash - dt * 7); z.stagger = std::max(0.f, z.stagger - dt * 2.4f); z.boost = std::max(0.f, z.boost - dt);
        float dist = length(z.pos - pl); z.lod = dist < 9 ? 0 : dist < 26 ? 1 : 2;
        if (z.dead) { z.dead_t += dt; z.vel = z.vel * expf(-4 * dt); vec3 p = z.pos + z.vel * dt; p.y = z.pos.y; w.push(p, .3f, 1, .4f, false); z.pos = p; float g = w.ground(p.x, p.z, p.y, .3f); z.pos.y = std::max(g, p.y - 7 * dt); pose(z); continue; }
        if (z.emerge > 0) { z.emerge -= dt * .75f; z.pos.y = mix(.16f, -2.3f, sat(z.emerge)); z.climb = 1; z.phase += dt * 6; z.vel = {}; z.pos.z = mix(World::QUAY - 1.6f, World::QUAY + .9f, sat(z.emerge * 1.6f)); z.yaw = 0; pose(z); if (z.emerge <= 0) z.climb = 0; continue; }
        vec3 to = pl - z.pos; to.y = 0; float d2 = length(to); vec3 dir = d2 < 7 && w.sight(z.pos + vec3(0, 1.45f, 0), pl + vec3(0, 1.2f, 0)) ? normalize(to) : w.flow(z.pos); if (length(dir) < .01f) dir = normalize(to);
        if (d2 > 6) dir = normalize(dir + vec3(-dir.z, 0, dir.x) * (.45f * z.strafe * sinf(z.phase * .13f + z.seed * 9)));
        vec3 sep; int c = cid(z.pos), cx = c % 64, cz = c / 64; float rad = .46f * z.scale;
        for (int j = -1; j <= 1; j++) for (int k = -1; k <= 1; k++) { int x = cx + k, y = cz + j; if (x < 0 || y < 0 || x > 63 || y > 63) continue; for (int o : cell[y * 64 + x]) if (o != i) { vec3 e = z.pos - list[o].pos; e.y = 0; float l = length(e), m = rad + .44f * list[o].scale; if (l < m) sep += (l > .01f ? e / l : vec3(rng.range(-1, 1), 0, rng.range(-1, 1))) * (1 - l / m); } }
        float reach = 1.25f * z.scale; float sp = z.speed * (z.boost > 0 ? 1.45f : 1) * (1 - .85f * z.stagger); if (z.attack >= 0) sp *= .35f; if (!alive) sp *= .3f; if (d2 < reach * .7f) sp = 0;
        vec3 want = dir * sp + sep * 5.5f; z.vel.x = damp(z.vel.x, want.x, 7, dt); z.vel.z = damp(z.vel.z, want.z, 7, dt);
        vec3 p = z.pos + vec3(z.vel.x, 0, z.vel.z) * dt; float top = w.push(p, .36f * z.scale, 1.7f * z.scale, .35f, false);
        if (top > 0) { z.climb = .25f; z.pos.y += 2.6f * dt; p.y = z.pos.y; p += dir * (.5f * dt); } else z.climb = std::max(0.f, z.climb - dt);
        float g = w.ground(p.x, p.z, p.y, .4f); if (p.y > g) { if (top <= 0) { z.vel.y -= 18 * dt; p.y = std::max(g, p.y + z.vel.y * dt); } } else { p.y = damp(p.y, g, 18, dt); z.vel.y = 0; } if (p.z > World::QUAY - .5f) p.z = World::QUAY - .5f;
        if (alive) { vec3 e = p - pl; e.y = 0; float l = length(e), m = .62f + .36f * z.scale; if (l < m && l > .01f && fabsf(p.y - pl.y) < 1.6f) { p += e / l * (m - l); w.push(p, .36f * z.scale, 1.7f * z.scale, .35f, false); } } // Abstand zur Kamera halten
        z.pos = p;
        float vl = length(vec3(z.vel.x, 0, z.vel.z)); vec3 face = d2 < 4 ? normalize(to) : vl > .4f ? vec3(z.vel.x, 0, z.vel.z) / vl : dir; float ty = atan2f(-face.x, -face.z), dy = remainderf(ty - z.yaw, 2 * PI); z.yaw += dy * (1 - expf(-9 * dt));
        float old = z.phase; z.phase += dt * (1.8f + vl * 1.85f) / z.scale; if (int(old / PI) != int(z.phase / PI) && dist < 22 && vl > 1) ev.sounds.push_back({i, 3});
        if (z.attack >= 0) {
            z.attack += dt * (z.kind == Kind::Brute ? 1.25f : 1.75f); if (!z.didHit && z.attack > .45f) { z.didHit = true; if (alive && d2 < reach * 1.25f && fabsf(pl.y - z.pos.y) < 1.7f) { ev.damage += z.kind == Kind::Brute ? 30.f : 9.f; ev.from = z.pos; } } if (z.attack >= 1) z.attack = -1;
        } else if (alive && d2 < reach && fabsf(pl.y - z.pos.y) < 1.7f && z.stagger < .3f) { z.attack = 0; z.didHit = false; ev.sounds.push_back({i, 1}); }
        if ((z.growlIn -= dt) < 0) { if (z.kind == Kind::Howler && dist < 38) { z.growlIn = rng.range(8, 12); z.stagger = .6f; ev.sounds.push_back({i, 2}); for (auto& o : list) if (!o.dead && length(o.pos - z.pos) < 16) o.boost = 5; } else { z.growlIn = rng.range(2.5f, 8); ev.sounds.push_back({i, 0}); } }
        pose(z);
    }
    for (size_t i = 0; i < list.size();) if (list[i].dead && list[i].dead_t > 11) { list[i] = list.back(); list.pop_back(); } else i++;
}
int Zombies::raycast(vec3 o, vec3 d, float maxT, float& t, bool& head) const {
    int best = -1; t = maxT;
    auto sphere = [&](vec3 c, float r, float& h) { vec3 m = o - c; float b = dot(m, d), q = dot(m, m) - r * r, D = b * b - q; if (D < 0) return false; h = -b - sqrtf(D); return h > 0; };
    for (int i = 0; i < (int)list.size(); i++) { auto& z = list[i]; if (z.dead) continue; float h; if (!sphere(z.chest, 1.4f * z.scale, h) && length(z.chest - o) > 1.4f * z.scale) continue;
        if (sphere(z.head, .135f * z.scale, h) && h < t) { t = h; best = i; head = true; }
        vec3 pel = z.bones[B_PELVIS].point({0, .95f, 0}), k1 = z.bones[B_LSHIN].point({-.11f, .45f, 0}), k2 = z.bones[B_RSHIN].point({.11f, .45f, 0}), f1 = z.bones[B_LFOOT].point({-.12f, .1f, 0}), f2 = z.bones[B_RFOOT].point({.12f, .1f, 0}); float w = z.kind == Kind::Brute ? 1.35f : 1;
        const struct { vec3 c; float r; } q[] = {{z.chest, .2f * w}, {(z.chest + pel) * .5f, .18f * w}, {pel, .18f * w}, {(pel + k1) * .5f, .12f * w}, {(pel + k2) * .5f, .12f * w}, {k1, .1f * w}, {k2, .1f * w}, {(k1 + f1) * .5f, .08f}, {(k2 + f2) * .5f, .08f}};
        for (auto& s : q) if (sphere(s.c, s.r * z.scale, h) && h < t) { t = h; best = i; head = false; } }
    return best;
}
void Zombies::draw(Scene& s) const {
    s.skins.clear(); s.batches.clear();
    for (int k = 0; k < 3; k++) for (int l = 0; l < 3; l++) { int first = (int)s.skins.size();
        for (auto& z : list) { if ((int)z.kind != k || z.lod != l) continue; SkinInstance in; for (int b = 0; b < B_COUNT; b++) for (int r = 0; r < 3; r++) in.rows[b * 3 + r] = {z.bones[b].m[r], z.bones[b].m[4 + r], z.bones[b].m[8 + r], z.bones[b].m[12 + r]};
            float gl = z.dead ? std::max(0.f, 1 - z.dead_t * 1.2f) : 1 + (z.boost > 0 ? 1.4f : 0) + (z.kind == Kind::Howler ? .8f : 0); in.info = {.001f + z.seed * .998f, gl, z.flash, z.dead ? smooth(8.5f, 11, z.dead_t) : 0}; s.skins.push_back(in); }
        int n = (int)s.skins.size() - first; if (n) s.batches.push_back({&mesh_[k][l], &mesh_[k][std::max(l, 1)], first, n}); }
}
