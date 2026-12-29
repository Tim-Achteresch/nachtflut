#include "zombies.h"
#include "../engine/platform.h"

static mat4 fromQuat(const float* q) { float x = q[0], y = q[1], z = q[2], w = q[3]; mat4 r; r.m[0] = 1 - 2 * (y * y + z * z); r.m[1] = 2 * (x * y + z * w); r.m[2] = 2 * (x * z - y * w); r.m[4] = 2 * (x * y - z * w); r.m[5] = 1 - 2 * (x * x + z * z); r.m[6] = 2 * (y * z + x * w); r.m[8] = 2 * (x * z + y * w); r.m[9] = 2 * (y * z - x * w); r.m[10] = 1 - 2 * (x * x + y * y); return r; }
static mat4 blend(const mat4& a, const mat4& b, float t) { // Drehungen mischen und wieder rechtwinklig machen
    if (t <= 0) return a; if (t >= 1) return b; vec3 X(mix(a.m[0], b.m[0], t), mix(a.m[1], b.m[1], t), mix(a.m[2], b.m[2], t)), Y(mix(a.m[4], b.m[4], t), mix(a.m[5], b.m[5], t), mix(a.m[6], b.m[6], t)); X = normalize(X); vec3 Z = normalize(cross(X, Y)); Y = cross(Z, X);
    mat4 r; r.m[0] = X.x; r.m[1] = X.y; r.m[2] = X.z; r.m[4] = Y.x; r.m[5] = Y.y; r.m[6] = Y.z; r.m[8] = Z.x; r.m[9] = Z.y; r.m[10] = Z.z; return r;
}
static const int GROUP[B_COUNT] = {0, 0, 1, 2, 2, 2, 1, 3, 4, 5, 5, 5, 5, 5, 1, 6, 7, 8, 8, 8, 8, 8, 9, 10, 11, 11, 12, 13, 14, 14};
void Zombies::init(Renderer& r) {
    const char* names[MODELS] = {"z0", "z1", "z2", "z3", "z4", "z5", "z6", "brute", "howler"};
    for (int k = 0; k < MODELS; k++) {
        Figure& f = fig_[k]; Reader rd(assetPath(std::string("chars\\") + names[k] + ".nfc")); if (rd.u32() != 0x3143464E || rd.u32() != B_COUNT) fatal("Unbekanntes Figurenformat");
        for (int b = 0; b < B_COUNT; b++) { parent_[b] = (int)rd.u32(); f.joint[b].x = rd.f32(); f.joint[b].y = rd.f32(); f.joint[b].z = rd.f32(); for (int i = 0; i < 3; i++) for (int c = 0; c < 4; c++) f.rest[b].m[c * 4 + i] = rd.f32(); }
        uint32_t L = rd.u32(); for (uint32_t l = 0; l < L; l++) for (uint32_t n = rd.u32(); n; n--) {
            Part p; p.kind = (int)rd.u32(); std::string d = rd.str(), nn = rd.str(); p.diff = d.empty() ? 0 : loadTexture(assetPath("chars\\" + d), true); p.nor = nn.empty() ? 0 : loadTexture(assetPath("chars\\" + nn), false);
            uint32_t nv = rd.u32(), ni = rd.u32(); auto v = rd.arr<CharVertex>(nv); auto i = rd.arr<uint32_t>(ni); p.mesh = uploadCharMesh(v, i);
            if (l == 0 && (p.kind == CK_EYE || p.kind == CK_TEETH)) { vec3 s; float zm = 1e9f; for (auto& q : v) { s += vec3(fabsf(q.p.x), q.p.y, q.p.z); zm = std::min(zm, q.p.z); } s = s / (float)nv; if (p.kind == CK_EYE) f.eye = {s.x, s.y, zm}; else f.mouth = {0, s.y, zm - .008f}; }
            f.lod[l].push_back(p);
        }
    }
    Reader c(assetPath("chars\\walk.nfk")); c.u32(); frames_ = (int)c.u32(); c.f32(); if (c.u32() != B_COUNT) fatal("Unbekannte Animation"); auto q = c.arr<float>((size_t)frames_ * B_COUNT * 4); root_ = c.arr<vec3>(frames_); for (int i = 0; i < frames_ * B_COUNT; i++) clip_.push_back(fromQuat(&q[i * 4]));
    MeshBuilder b; b.use(M_BLOOD, {.05f, .004f, .004f}); Rng g(4); vec3 pr; float r0 = g.range(.75f, 1.1f), rp = r0; for (int i = 1; i <= 28; i++) { float a0 = (i - 1) * 2 * PI / 28, a1 = i * 2 * PI / 28, rn = i == 28 ? r0 : clampf(rp + g.range(-.16f, .16f), .6f, 1.15f); b.quad({}, {sinf(a0) * rp, 0, cosf(a0) * rp}, {sinf(a1) * rn, 0, cosf(a1) * rn}, {}); rp = rn; } for (auto& v : b.d.v) v.n = {0, 1, 0}; pool_ = r.upload(b.d);
}
void Zombies::spawn(vec3 p, Kind k, int wave, Rng& r, float runners) {
    Zombie z; z.kind = k; z.pos = p + vec3(r.range(-2, 2), 0, r.range(-1, 1)); z.seed = r.f(); z.phase = r.range(0, 6); z.growlIn = r.range(.5f, 5); z.strafe = r.range(-1, 1); { const int pick[6] = {0, 1, 2, 3, 5, 6}; z.model = pick[r.next() % 6]; }
    float w = (float)wave, u = r.f(); z.scale = r.range(.97f, 1.07f) * (z.model == 4 ? 1.13f : z.model == 1 ? 1.05f : 1.f); z.hp = 62 + w * 6; z.speed = u < runners ? r.range(4.0f, 5.4f) : u < runners + .35f ? r.range(2.0f, 3.0f) : r.range(1.0f, 1.6f);
    if (k == Kind::Brute) { z.hp = 480 + w * 65; z.speed = 2.6f + w * .06f; z.scale = 1.30f; z.model = 7; } if (k == Kind::Howler) { z.hp = 90 + w * 7; z.speed = 3.6f; z.scale = 1.12f; z.growlIn = r.range(3, 6); z.model = 8; }
    z.hp *= hpMul; z.maxHp = z.hp; if (!w0_ || w0_->walkable(z.pos)) {} else z.pos = p; z.home = z.pos; if (p.y < -.5f) z.emerge = 1; z.fall = r.f() < .5f ? 1.f : -1.f; z.skinT = fmodf(z.seed * 13.7f, 1) * .75f; z.id = nextId_++; if (!nextId_) nextId_ = 1; list.push_back(z);
}
void Zombies::pose(Zombie& z) const {
    const Figure& f = fig_[z.model]; float ph = z.phase, sp = length(vec3(z.vel.x, 0, z.vel.z)), run = smooth(1.6f, 3.4f, sp), mv = sat(sp / .8f), s = sinf(ph), c = cosf(ph), sd = z.seed * 20, brute = z.kind == Kind::Brute ? 1.f : 0.f;
    mat4 R[B_COUNT]; // Beugung um X: positiv hebt -Y nach vorn (-Z)
    float lean = -(.10f + .32f * run), tw = s * .22f * run, idle = sinf(ph * .5f + sd);
    R[B_PELVIS] = rotY(tw * .5f) * rotX(lean * .45f) * rotZ(s * .05f); R[B_SPINE] = rotX(lean * .4f) * rotY(-tw * .5f); R[B_CHEST] = rotY(-tw) * rotX(lean * .5f) * rotZ(.08f * sinf(sd) + .03f * idle); R[B_NECK] = rotX(-lean * .5f - .12f); R[B_HEAD] = rotY(.22f * sinf(sd * 3 + ph * .3f)) * rotX(-lean * .4f + .10f * sinf(ph * .7f + sd)) * rotZ(.28f * sinf(sd * 5));
    float atk = 0; if (z.attack >= 0) { float u = z.attack; atk = u < .4f ? smooth(0, .4f, u) : 1 - smooth(.4f, 1, u); }
    for (int k = 0; k < 2; k++) {
        float a = k ? s : -s, b = k ? c : -c; int th = k ? B_RTHIGH : B_LTHIGH; float q = .30f * mv + .70f * run;
        R[th] = rotX(a * .95f * q + .24f * run); float knee = std::max(0.f, b) * 1.45f * q + .10f + .15f * run; R[th + 1] = rotX(-knee); R[th + 2] = rotX(knee * .35f - a * .25f * q);
    }
    // Langsame gehen mit dem aufgenommenen Wankgang, Laeufer prozedural
    float walk = mv * (1 - run); if (walk > .01f && !z.dead) { float u = ph / (2 * PI); u = (u - floorf(u)) * (frames_ - 1); int a = (int)u; float t = u - a; for (int b = 0; b < B_COUNT; b++) { if (b == B_JAW) continue; R[b] = blend(R[b], blend(clip_[a * B_COUNT + b], clip_[(a + 1) * B_COUNT + b], t), walk); } R[B_HEAD] = R[B_HEAD] * rotZ(.25f * sinf(sd * 5)) * rotX(.06f * sinf(ph * .7f + sd)); }
    for (int k = 0; k < 2; k++) { // Arme: vorgestreckt, wenn das Opfer nah ist
        float a = k ? s : -s, sg = k ? 1.f : -1.f; int ua = k ? B_RUARM : B_LUARM, cl = ua - 1; bool lame = fmodf(z.seed * 7.3f, 1) < .3f && k == (z.seed > .5f);
        float want = sat(z.aware) * (lame ? .25f : 1), reach = .95f + .30f * sinf(sd * (2 + k) + ph * .35f); if (brute > 0) reach *= .55f; float sw = -a * .75f * run;
        mat4 up = rotX(reach + sw * .4f + atk * .75f) * rotZ(sg * (.10f + .12f * sinf(sd + k) - atk * .42f)), fo = rotX(.35f + .30f * sinf(ph * .6f + sd + k * 2) + .35f * run - atk * .35f), rs = rotX(.15f + sw + .25f * run) * rotZ(sg * .16f), rf = rotX(.3f + .75f * run + .15f * sinf(sd + k));
        float free = std::max(run, 1 - mv), w = std::max(want, atk); mat4 bu = blend(R[ua], rs, free), bf = blend(R[ua + 1], rf, free); R[ua] = blend(bu, up, w); R[ua + 1] = blend(bf, fo, w); R[cl] = blend(R[cl], rotZ(sg * -.06f), w);
        R[ua + 2] = rotX(.25f * w + .15f * sinf(sd + k)); float cu = .55f + .25f * sinf(sd * 3 + k) - .35f * atk; R[ua + 3] = rotZ(-sg * cu * .7f); R[ua + 4] = rotZ(-sg * cu); R[ua + 5] = rotZ(-sg * .15f); R[ua + 6] = rotZ(-sg * .3f);
    }
    R[B_JAW] = rotX(-(.10f + .10f * (.5f + .5f * sinf(ph * .9f + sd)) + .28f * atk + (z.kind == Kind::Howler && z.stagger > 0 ? .45f : 0)));
    if (z.stagger > 0 && !z.dead) { float g = z.stagger; R[B_CHEST] = R[B_CHEST] * rotX(g * .8f) * rotY(g * z.fall * .7f); R[B_HEAD] = R[B_HEAD] * rotX(g * .5f); R[B_PELVIS] = R[B_PELVIS] * rotY(g * z.fall * .25f); }
    float y = z.pos.y; mat4 root = rotY(z.yaw);
    if (z.human) { float fr = z.fear; for (int k = 0; k < 2; k++) { int ua = k ? B_RUARM : B_LUARM; float sg = k ? 1.f : -1.f; if (fr > 0) { R[ua] = blend(R[ua], rotX(.5f + (k ? s : -s) * .6f) * rotZ(sg * .15f), fr); R[ua + 1] = blend(R[ua + 1], rotX(1.5f), fr); } else if (mv < .1f) { R[ua] = rotX(.05f + .02f * idle) * rotZ(sg * .07f); R[ua + 1] = rotX(.22f); } } R[B_JAW] = rotX(-.02f - .25f * fr); R[B_HEAD] = rotX(.02f * idle) * rotY(.15f * sinf(ph * .21f + sd)); if (fr <= 0) { R[B_SPINE] = mat4(); R[B_CHEST] = rotX(.02f * idle); R[B_NECK] = rotX(-.05f); } }
    if (z.human == 3) { // Mitspieler: Waffe im Anschlag, geduckt gehen
        for (int k = 0; k < 2; k++) { int ua = k ? B_RUARM : B_LUARM; float sg = k ? 1.f : -1.f; R[ua - 1] = mat4(); R[ua] = rotX((k ? .72f : 1.12f) + z.pitch * .9f + .02f * s * mv) * rotZ(sg * (k ? .20f : -.30f)); R[ua + 1] = rotX(k ? 1.02f : .62f) * rotZ(sg * (k ? -.34f : -.30f)); R[ua + 2] = mat4();
            if (z.hold[k]) { const float* cu = z.hold[k]->curl; const vec3 palm(-sg, 0, 0), fd = f.joint[ua + 4] - f.joint[ua + 3], td = f.joint[ua + 6] - f.joint[ua + 5], ta = cross(td, palm * .75f + vec3(0, 0, .65f)), fa = cross(fd, palm); const bool fore = !k && !z.pistol; /* Hand unter dem Vorderschaft greift weiter */ const float a = (cu[2] + cu[3] + cu[4]) / 3; R[ua + 3] = rotAxis(fa, a * (fore ? .50f : .95f)); R[ua + 4] = rotAxis(fa, a * (fore ? .85f : 1.45f)); R[ua + 5] = rotAxis(ta, cu[0] * .75f + (fore ? .25f : 0)); R[ua + 6] = rotAxis(ta, cu[0] * 1.3f); } }
        const float turn = z.pistol || !z.hold[0] || !z.hold[1] ? -.10f : -clampf(.55f + 2.7f * (z.hold[1]->wrist.z - z.hold[0]->wrist.z - .33f), .35f, .95f); // Langwaffen: linke Schulter nach vorn
        R[B_SPINE] = rotY(turn * .4f) * rotX(-.05f - .10f * run); R[B_CHEST] = rotY(turn * .6f) * rotX(-.05f + z.pitch * .2f); R[B_NECK] = rotY(-turn * .4f) * rotX(.03f); R[B_HEAD] = rotY(-turn * .6f) * rotX(z.pitch * .45f + .05f); if (z.duck) for (int k = 0; k < 2; k++) { int th = k ? B_RTHIGH : B_LTHIGH; R[th] = R[th] * rotX(.85f); R[th + 1] = R[th + 1] * rotX(-1.45f); R[th + 2] = rotX(.55f); } }
    if (z.climb > 0 && !z.dead) { R[B_LUARM] = rotX(2.2f); R[B_RUARM] = rotX(1.6f + .5f * s); R[B_LTHIGH] = rotX(1.2f); R[B_LSHIN] = rotX(-1.3f); }
    mat4 G[B_COUNT], base = translate({z.pos.x, y, z.pos.z}) * root * scale(vec3(z.scale));
    if (!z.dead) base = base * translate({0, -.028f * run + fabsf(c) * .05f * run - .035f * run, 0});
    for (int i = 0; i < B_COUNT; i++) { mat4 l = translate(f.joint[i]) * R[i] * translate(-f.joint[i]); G[i] = parent_[i] < 0 ? base * l : G[parent_[i]] * l;
        if (z.human == 3 && !z.dead && z.hold[0] && z.hold[1] && ((i >= B_LUARM && i <= B_LHAND) || (i >= B_RUARM && i <= B_RHAND))) { // Haende rechnerisch an Griff und Vorderschaft
            static thread_local vec3 mid[2], tgt[2]; const int k = i >= B_RUARM, ua = k ? B_RUARM : B_LUARM; const mat4 gun = root * rotX(z.pitch); const Basis rest = basis(f.joint[ua + 3] - f.joint[ua + 2], {0, 0, -1}); const HandPose& hp = *z.hold[k]; const mat4 RH = mapBasis(rest, basis(gun.dir(hp.fwd), gun.dir(hp.thumb)));
            if (i == ua + 2) { G[i] = translate(tgt[k]) * RH * scale(vec3(z.scale)) * translate(-f.joint[i]); continue; } const vec3 at = i == ua ? G[parent_[i]].point(f.joint[i]) : mid[k];
            if (i == ua) { vec3 sr = G[B_CHEST].point(f.joint[B_RUARM]), grip; const float al = (length(f.joint[B_RFARM] - f.joint[B_RUARM]) + length(f.joint[B_RHAND] - f.joint[B_RFARM])) * z.scale / .48f; grip = sr + (z.pistol ? root.dir({-.15f * al, 0, 0}) + gun.dir({0, -.07f, -.38f * al}) : root.dir({-.02f, 0, 0}) + gun.dir({0, -.10f, -.25f * al})); tgt[k] = k ? grip : grip + gun.dir(z.hold[0]->wrist - z.hold[1]->wrist + (z.pistol ? vec3() : vec3(-.006f, -.012f, 0))); float a = length(f.joint[ua + 1] - f.joint[ua]) * z.scale, c = length(f.joint[ua + 2] - f.joint[ua + 1]) * z.scale; vec3 d = tgt[k] - at; if (!k) for (int n = 0; n < 16 && length(d) > (a + c) * .985f; n++) d = d + gun.dir({0, 0, .015f}); /* zu weit vorn: am Schaft zurueckrutschen */ float L = clampf(length(d), .15f, (a + c) * .985f); d = normalize(d); float x = (a * a - c * c + L * L) / (2 * L), h = sqrtf(std::max(0.f, a * a - x * x)); vec3 pole = root.dir({k ? (z.pistol ? .55f : 1.3f) : -.45f, -1, .1f}); pole = normalize(pole - d * dot(pole, d)); mid[k] = at + d * x + pole * h; tgt[k] = at + d * L; }
            vec3 from = root.dir(normalize(f.joint[i + 1] - f.joint[i])), to = normalize((i == ua ? mid[k] : tgt[k]) - at), ax = cross(from, to); float cs = clampf(dot(from, to), -1, 1), sn = length(ax); mat4 q; if (sn > 1e-4f) { ax = ax / sn; float t = 1 - cs; q.m[0] = cs + ax.x * ax.x * t; q.m[1] = ax.y * ax.x * t + ax.z * sn; q.m[2] = ax.z * ax.x * t - ax.y * sn; q.m[4] = ax.x * ax.y * t - ax.z * sn; q.m[5] = cs + ax.y * ax.y * t; q.m[6] = ax.z * ax.y * t + ax.x * sn; q.m[8] = ax.x * ax.z * t + ax.y * sn; q.m[9] = ax.y * ax.z * t - ax.x * sn; q.m[10] = cs + ax.z * ax.z * t; }
            if (i == ua + 1) { vec3 u = (q * root).dir(rest.b), w = RH.dir(rest.b); u = u - to * dot(u, to); w = w - to * dot(w, to); q = rotAxis(to, atan2f(dot(cross(u, w), to), dot(u, w)) * .55f) * q; } // Unterarm dreht mit
            G[i] = translate(at) * q * root * scale(vec3(z.scale)) * translate(-f.joint[i]); } }
    if (!z.dead && z.emerge <= 0 && z.climb <= 0) { // tiefster Fuss auf den Boden
        float lo = 1e9f; for (int b : {B_LTOE, B_RTOE, B_LFOOT, B_RFOOT}) lo = std::min(lo, G[b].point(f.joint[b]).y - (b == B_LTOE || b == B_RTOE ? .028f : .085f) * z.scale); float dy = (z.pos.y - lo) * (1 - run * .6f); dy = clampf(dy, z.duck ? -.6f : -.35f, .35f); for (auto& g : G) g.m[13] += dy; }
    z.head = G[B_HEAD].point({0, f.eye.y + .025f, f.eye.z + .085f}); z.chest = G[B_CHEST].point({0, f.joint[B_NECK].y - .16f, 0}); z.pelvis = G[B_PELVIS].point(f.joint[B_PELVIS]); z.knee[0] = G[B_LSHIN].point(f.joint[B_LSHIN]); z.knee[1] = G[B_RSHIN].point(f.joint[B_RSHIN]); z.foot[0] = G[B_LFOOT].point(f.joint[B_LFOOT]); z.foot[1] = G[B_RFOOT].point(f.joint[B_RFOOT]);
    for (int i = 0; i < B_COUNT; i++) z.skin[i] = G[i] * f.rest[i];
    static const int J[RP] = {B_PELVIS, B_NECK, B_HEAD, B_LUARM, B_LFARM, B_LHAND, B_RUARM, B_RFARM, B_RHAND, B_LTHIGH, B_LSHIN, B_LFOOT, B_RTHIGH, B_RSHIN, B_RFOOT}; for (int i = 0; i < RP; i++) z.jp[i] = G[J[i]].point(f.joint[J[i]]); z.jp[2] = G[B_HEAD].point({0, f.eye.y + .05f, f.eye.z + .09f});
    if (z.rise > 0 && z.rag) { mat4 l[B_COUNT]; z.rag->apply(l, B_COUNT, GROUP); float t = smooth(0, 1, 1 - z.rise); for (int i = 0; i < B_COUNT; i++) for (int k = 0; k < 16; k++) z.skin[i].m[k] = mix(l[i].m[k], z.skin[i].m[k], t); }
}
void Zombies::kill(Zombie& z, vec3 dir, float force, bool head, vec3 at) { // Uebergabe an die Koerperphysik
    pose(z); z.dead = true; z.dead_t = 0; z.attack = -1; z.climb = 0; z.rag = std::make_shared<Ragdoll>(); z.rag->start(z.jp, z.skin, B_COUNT, z.scale, vec3(z.vel.x, std::min(0.f, z.vel.y), z.vel.z)); float w = z.kind == Kind::Brute ? .4f : 1.f; int n = 0; float bd = 1e9f; for (int i = 0; i < RP; i++) { float d = length(z.jp[i] - at); if (d < bd) { bd = d; n = i; } } if (head) n = 2; z.rag->push(n, dir * (force * 2.6f * w)); for (int i = 0; i < RP; i++) z.rag->push(i, (dir * (force * .55f) + vec3(0, force > 5 ? force * .35f : 0, 0)) * w); int k = z.seed > .5f ? 10 : 13; vec3 f(-sinf(z.yaw), 0, -cosf(z.yaw)); z.rag->push(k, f * 1.6f); z.rag->push(k == 10 ? 13 : 10, f * .6f); z.rag->push(1, f * ((z.seed - .5f) * 1.2f)); }
void Zombies::ragStep(Zombie& z, float dt, const World& w) {
    z.dead_t += dt; if (z.rag && !z.rag->sleep) { z.rag->step(dt, w); z.rag->apply(z.skin, B_COUNT, GROUP); const vec3* q = z.rag->p; z.head = q[2]; z.chest = (q[1] * 2.f + q[0]) / 3.f; z.pelvis = q[0]; z.pos = {q[0].x, z.pos.y, q[0].z}; float g = w.ground(q[0].x, q[0].z, q[0].y, .3f); z.floorY = g; z.pos.y = g; }
}
void Zombies::netStep(float dt, const World& w, vec3 cam, ZombieEvents& ev, Rng& rng) {
    w0_ = &w; for (int i = 0; i < (int)list.size(); i++) {
        auto& z = list[i]; z.flash = std::max(0.f, z.flash - dt * 7); z.stagger = std::max(0.f, z.stagger - dt * 2.4f); z.seen += dt; float dist = length(z.pos - cam); z.lod = dist < 9 ? 0 : dist < 24 ? 1 : 2;
        if (z.dead) { ragStep(z, dt, w); if (z.infect > 0) z.infect = std::max(.01f, z.infect - dt); continue; } if (z.rise > 0) { z.rise = std::max(0.f, z.rise - dt / 1.5f); z.phase += dt; pose(z); if (z.rise <= 0) z.rag.reset(); continue; }
        vec3 t = z.netTo + z.netV * std::min(z.seen, .25f), o = z.pos; if (length(t - o) > 4) z.pos = t; else z.pos = o + (t - o) * (1 - expf(-11 * dt)); z.vel = z.netV; float vl = length(vec3(z.vel.x, 0, z.vel.z)); z.yaw += remainderf(z.netYaw - z.yaw, 2 * PI) * (1 - expf(-9 * dt)); z.floorY = z.pos.y; z.aware = damp(z.aware, !z.human && dist < 7 + z.seed * 5 ? 1.f : 0.f, 3, dt); z.fear = damp(z.fear, z.human == 1 && vl > 1 ? 1.f : 0.f, 4, dt);
        float old = z.phase; z.phase += dt * (vl < 1.7f ? .7f + vl * 3.1f : 2.6f + vl * 1.95f) / z.scale; if (int(old / PI) != int(z.phase / PI) && dist < 22 && vl > .7f) ev.sounds.push_back({i, 3}); if (z.attack >= 0 && (z.attack += dt * 1.5f) >= 1) z.attack = -1; if ((z.growlIn -= dt) < 0) { z.growlIn = z.kind == Kind::Howler ? rng.range(8, 12) : rng.range(2.5f, 8); if (z.human == 0) ev.sounds.push_back({i, z.kind == Kind::Howler && dist < 38 ? 2 : 0}); else if (z.human == 1 && z.fear > .5f) ev.sounds.push_back({i, 4}); } pose(z);
    }
    for (size_t i = 0; i < list.size();) if (list[i].dead ? list[i].infect <= 0 && list[i].dead_t > 26 : list[i].seen > 1.5f) { list[i] = list.back(); list.pop_back(); } else i++;
}
void Zombies::update(float dt, const World& w, const std::vector<Prey>& T, ZombieEvents& ev, Rng& rng) {
    w0_ = &w; static std::vector<int> civ; civ.clear(); for (int i = 0; i < (int)list.size(); i++) if (list[i].human == 1 && !list[i].dead) civ.push_back(i); static std::vector<int> cell[64 * 64]; static std::vector<int> used; for (int c : used) cell[c].clear(); used.clear();
    auto cid = [](vec3 p) { return ((int)floorf(p.z / 2) & 63) * 64 + ((int)floorf(p.x / 2) & 63); };
    for (int i = 0; i < (int)list.size(); i++) if (!list[i].dead) { int c = cid(list[i].pos); if (cell[c].empty()) used.push_back(c); cell[c].push_back(i); }
    int corpses = 0;
    for (int i = 0; i < (int)list.size(); i++) {
        Zombie& z = list[i]; z.flash = std::max(0.f, z.flash - dt * 7); z.stagger = std::max(0.f, z.stagger - dt * 2.4f); z.boost = std::max(0.f, z.boost - dt); if (frozen && !z.dead && z.human != 2) { z.vel = {}; pose(z); continue; }
        int tk = 0; float td = 1e9f; for (int k = 0; k < (int)T.size(); k++) { float d = length(z.pos - T[k].pos) + (T[k].alive ? 0 : 1e6f); if (d < td) { td = d; tk = k; } } vec3 pl = T[tk].pos; bool alive = T[tk].alive; float dist = length(z.pos - T[0].pos); z.lod = dist < 9 ? 0 : dist < 24 ? 1 : 2;
        if (z.dead) { corpses++; ragStep(z, dt, w);
            if (z.infect > 0 && (z.infect -= dt) <= 0) { z.dead = false; z.human = 0; z.rise = 1; z.hp = z.maxHp = 60 * hpMul; z.speed = rng.range(3.4f, 5.f); z.dead_t = 0; z.vel = {}; z.aware = 1; z.idle = false; z.fear = 0; ev.sounds.push_back({i, 2 + 4}); } continue; }
        if (z.rise > 0) { z.rise = std::max(0.f, z.rise - dt / 1.5f); z.vel = {}; z.phase += dt; pose(z); if (z.rise <= 0) z.rag.reset(); continue; }
        if (z.emerge > 0) { z.emerge -= dt * .75f; z.pos.y = mix(.16f, -2.3f, sat(z.emerge)); z.climb = 1; z.phase += dt * 6; z.vel = {}; z.pos.z = mix(World::QUAY - 1.6f, World::QUAY + .9f, sat(z.emerge * 1.6f)); z.yaw = 0; pose(z); if (z.emerge <= 0) z.climb = 0; continue; }
        if (z.human) { // Zivilist: weg von der naechsten Gefahr; Verbuendeter: bleibt am Platz
            vec3 aw; float near = 1e9f; if (z.human == 1) for (auto& o : list) if (!o.dead && !o.human && o.rise <= 0) { vec3 e = z.pos - o.pos; float l = length(e); near = std::min(near, l); if (l < 14 && l > .01f) aw += e / (l * l); }
            z.fear = damp(z.fear, near < 14 ? 1.f : 0.f, 4, dt); if (near < 12 && (z.growlIn -= dt) < 0) { z.growlIn = rng.range(3, 7); ev.sounds.push_back({i, 4}); } vec3 dir = near < 14 ? normalize(aw) : vec3(); float sp = near < 14 ? 4.4f : 0; if (z.human == 2) { vec3 e = pl - z.pos; e.y = 0; if (length(e) < 6) z.yaw += remainderf(atan2f(-e.x, -e.z) - z.yaw, 2 * PI) * (1 - expf(-4 * dt)); sp = 0; }
            if (z.dodge != 0) { dir = normalize(dir * .2f + vec3(-dir.z, 0, dir.x) * (z.dodge > 0 ? 1.f : -1.f)); z.dodge = z.dodge > 0 ? std::max(0.f, z.dodge - dt) : std::min(0.f, z.dodge + dt); } if (sp > 0 && (z.stuckT += dt) > .7f) { if (length(z.pos - z.stuckAt) < 1) z.dodge = rng.f() < .5f ? 1.1f : -1.1f; z.stuckT = 0; z.stuckAt = z.pos; }
            z.vel.x = damp(z.vel.x, dir.x * sp, 7, dt); z.vel.z = damp(z.vel.z, dir.z * sp, 7, dt); vec3 p = z.pos + vec3(z.vel.x, 0, z.vel.z) * dt; w.push(p, .34f, 1.6f, .35f, false); vec3 e = p - pl; e.y = 0; float l = length(e); if (l < .8f && l > .01f) p += e / l * (.8f - l); if (!w.walkable(p)) p = z.pos; float g = w.ground(p.x, p.z, p.y, .4f); p.y = p.y > g ? std::max(g, p.y - 6 * dt) : damp(p.y, g, 18, dt); z.pos = p; z.floorY = g; float vl = length(vec3(z.vel.x, 0, z.vel.z)); if (vl > .5f) z.yaw += remainderf(atan2f(-z.vel.x, -z.vel.z) - z.yaw, 2 * PI) * (1 - expf(-8 * dt)); float old = z.phase; z.phase += dt * (vl < 1.7f ? .7f + vl * 3.1f : 2.6f + vl * 1.95f); if (int(old / PI) != int(z.phase / PI) && dist < 20 && vl > .7f) ev.sounds.push_back({i, 3}); pose(z); continue; }
        int prey = -1; float pd = std::min(16.f, length(z.pos - pl)); for (int c : civ) { float d = length(list[c].pos - z.pos); if (!list[c].dead && d < pd) { pd = d; prey = c; } } const bool onPl = prey < 0; const vec3 PL = pl; const bool AL = alive; struct Back { vec3& a; bool& b; vec3 A; bool B; ~Back() { a = A; b = B; } } back{pl, alive, PL, AL}; if (!onPl) { pl = list[prey].pos; alive = true; if (z.idle && pd < 12) z.idle = false; }
        vec3 to = pl - z.pos; to.y = 0; float d2 = length(to); if (z.idle && alive && (d2 < 5 || (d2 < 16 && w.sight(z.pos + vec3(0, 1.5f, 0), pl + vec3(0, 1.4f, 0))))) { z.idle = false; ev.sounds.push_back({i, 1}); alert(z.pos, 7); }
        vec3 dir = z.idle ? vec3(sinf(z.seed * 40 + floorf(z.phase * .08f) * 2.4f), 0, cosf(z.seed * 40 + floorf(z.phase * .08f) * 2.4f)) : d2 < 7 && w.sight(z.pos + vec3(0, 1.45f, 0), pl + vec3(0, 1.2f, 0)) && w.sight(z.pos + vec3(0, .5f, 0), pl + vec3(0, .5f, 0)) ? normalize(to) : onPl ? w.flow(z.pos, T[tk].field) : normalize(to); if (length(dir) < .01f) dir = normalize(to); if (z.idle) d2 = 50;
        if (z.idle || (d2 < 3 && w.sight(z.pos + vec3(0, 1.35f, 0), pl + vec3(0, 1.25f, 0))) || !alive) { z.stuckT = 0; z.stuckAt = z.pos; } else if ((z.stuckT += dt) > 2.5f) { bool st = length(vec3(z.pos.x - z.stuckAt.x, 0, z.pos.z - z.stuckAt.z)) < .8f; z.stuckN = st ? z.stuckN + 1 : 0; z.stuckT = 0; z.stuckAt = z.pos; if (st) z.dodge = rng.range(-1, 1) > 0 ? .8f : -.8f; }
        if (z.climb > 0) z.dodge = 0; if (z.dodge != 0) { dir = normalize(dir * .3f + vec3(-dir.z, 0, dir.x) * (z.dodge > 0 ? 1.f : -1.f)); z.dodge = z.dodge > 0 ? std::max(0.f, z.dodge - dt) : std::min(0.f, z.dodge + dt); }
        z.aware = damp(z.aware, alive && d2 < 7 + z.seed * 5 ? 1.f : 0.f, 3, dt);
        if (d2 > 6) dir = normalize(dir + vec3(-dir.z, 0, dir.x) * (.30f * z.strafe * sinf(z.phase * .13f + z.seed * 9)));
        vec3 sep; int c = cid(z.pos), cx = c % 64, cz = c / 64; float rad = .46f * z.scale;
        for (int j = -1; j <= 1; j++) for (int k = -1; k <= 1; k++) { int x = (cx + k) & 63, y = (cz + j) & 63; for (int o : cell[y * 64 + x]) if (o != i) { vec3 e = z.pos - list[o].pos; e.y = 0; float l = length(e), m = rad + .44f * list[o].scale; if (l < m) sep += (l > .01f ? e / l : vec3(rng.range(-1, 1), 0, rng.range(-1, 1))) * (1 - l / m); } }
        float reach = 1.25f * z.scale; const bool wall = alive && d2 < reach * 1.3f && !w.sight(z.pos + vec3(0, 1.35f, 0), pl + vec3(0, 1.25f, 0)); /* nicht durch Waende schlagen */ float sp = z.speed * (z.boost > 0 ? 1.6f : 1) * (1 - .85f * z.stagger); if (z.idle) sp = sinf(z.phase * .05f + z.seed * 30) > 0 ? .7f : 0; if (d2 < 5 && sp < 2.2f && alive) sp = std::max(sp, 2.0f); if (z.attack >= 0) sp *= .35f; if (!alive) sp *= .3f; if (d2 < reach * .7f && !wall) sp = 0;
        if (z.climb > 0) sp = std::max(sp, 1.9f); vec3 want = dir * sp + sep * 4.5f; z.vel.x = damp(z.vel.x, want.x, 7, dt); z.vel.z = damp(z.vel.z, want.z, 7, dt);
        vec3 p = z.pos + vec3(z.vel.x, 0, z.vel.z) * dt; float top = w.push(p, .36f * z.scale, z.climb > 0 ? 1.1f : 1.6f, .35f, false);
        if (top > 0) { z.climb = .32f; z.vel.y = 0; z.pos.y += 2.6f * dt; p.y = z.pos.y; p += dir * (.5f * dt); } else z.climb = std::max(0.f, z.climb - dt);
        float g = w.ground(p.x, p.z, p.y, .4f); if (p.y > g) { if (top <= 0 && z.climb <= 0) { z.vel.y -= 18 * dt; p.y = std::max(g, p.y + z.vel.y * dt); } } else { p.y = damp(p.y, g, 18, dt); z.vel.y = 0; } if (w.map == 0 && p.z > World::QUAY - .5f && p.z < World::QUAY + 3 && fabsf(p.x) < 46) p.z = World::QUAY - .5f;
        if (alive) { vec3 e = p - pl; e.y = 0; float l = length(e), m = .62f + .36f * z.scale; if (l < m && l > .01f && fabsf(p.y - pl.y) < 1.6f) { p += e / l * (m - l); w.push(p, .36f * z.scale, 1.6f, .35f, false); } } // Abstand zur Kamera halten
        z.pos = p; z.floorY = g;
        float vl = length(vec3(z.vel.x, 0, z.vel.z)); vec3 face = d2 < 4 ? normalize(to) : vl > .4f ? vec3(z.vel.x, 0, z.vel.z) / vl : dir; float ty = atan2f(-face.x, -face.z), dy = remainderf(ty - z.yaw, 2 * PI); z.yaw += dy * (1 - expf(-6 * dt));
        float old = z.phase; z.phase += dt * (vl < 1.7f ? .7f + vl * 3.1f : 2.6f + vl * 1.95f) / z.scale; if (int(old / PI) != int(z.phase / PI) && dist < 22 && vl > .7f) ev.sounds.push_back({i, 3});
        if (z.attack >= 0) {
            z.attack += dt * (z.kind == Kind::Brute ? 1.15f : 1.5f); if (!z.didHit && z.attack > .42f) { z.didHit = true; if (alive && !wall && d2 < reach * 1.25f && fabsf(pl.y - z.pos.y) < 1.7f) { if (onPl) ev.hits.push_back({tk, z.kind == Kind::Brute ? 30.f : 9.f, z.pos}); else { Zombie& h = list[prey]; if (!h.dead) { kill(h, normalize(h.pos - z.pos), 1.6f, false, h.chest); h.infect = rng.range(4.5f, 7.5f); ev.sounds.push_back({prey, 5}); } } } } if (z.attack >= 1) z.attack = -1;
        } else if (alive && !wall && d2 < reach && fabsf(pl.y - z.pos.y) < 1.7f && z.stagger < .3f) { z.attack = 0; z.didHit = false; ev.sounds.push_back({i, 1}); }
        if ((z.growlIn -= dt) < 0) { if (z.kind == Kind::Howler && length(z.pos - pl) < 38) { z.growlIn = rng.range(8, 12); z.stagger = .6f; ev.sounds.push_back({i, 2}); for (auto& o : list) if (!o.dead && length(o.pos - z.pos) < 16) o.boost = 5; } else { z.growlIn = rng.range(2.5f, 8); ev.sounds.push_back({i, 0}); } }
        pose(z);
    }
    for (size_t i = 0; i < list.size();) if (list[i].dead && list[i].infect <= 0 && list[i].dead_t > (corpses > 45 ? 8.f : 26.f)) { list[i] = list.back(); list.pop_back(); } else i++;
}
int Zombies::raycast(vec3 o, vec3 d, float maxT, float& t, bool& head) const {
    int best = -1; t = maxT;
    auto sphere = [&](vec3 c, float r, float& h) { vec3 m = o - c; float b = dot(m, d), q = dot(m, m) - r * r, D = b * b - q; if (D < 0) return false; h = -b - sqrtf(D); return h > 0; };
    for (int i = 0; i < (int)list.size(); i++) { auto& z = list[i]; if (z.dead || z.human) continue; float h; if (!sphere(z.chest, 1.4f * z.scale, h) && length(z.chest - o) > 1.4f * z.scale) continue;
        if (sphere(z.head, .125f * z.scale, h) && h < t) { t = h; best = i; head = true; }
        float w = z.kind == Kind::Brute ? 1.35f : 1; const struct { vec3 c; float r; } q[] = {{z.chest, .19f * w}, {(z.chest + z.pelvis) * .5f, .17f * w}, {z.pelvis, .17f * w}, {(z.pelvis + z.knee[0]) * .5f, .12f * w}, {(z.pelvis + z.knee[1]) * .5f, .12f * w}, {z.knee[0], .1f * w}, {z.knee[1], .1f * w}, {(z.knee[0] + z.foot[0]) * .5f, .08f}, {(z.knee[1] + z.foot[1]) * .5f, .08f}};
        for (auto& s : q) if (sphere(s.c, s.r * z.scale, h) && h < t) { t = h; best = i; head = false; } }
    return best;
}
void Zombies::draw(Scene& s) const {
    for (int k = 0; k < MODELS; k++) for (int l = 0; l < 3; l++) { int first = (int)s.skins.size() / SKIN_STRIDE, n = 0;
        for (auto* L : {&list, &mates}) for (auto& z : *L) { if (z.model != k || z.lod != l) continue; vec3 v = z.pos + vec3(0, 1, 0) - s.camPos; if (dot(v, s.camFwd) < -6) continue; size_t o = s.skins.size(); s.skins.resize(o + SKIN_STRIDE); vec4* q = &s.skins[o]; for (int b = 0; b < B_COUNT; b++) for (int r = 0; r < 3; r++) q[b * 3 + r] = {z.skin[b].m[r], z.skin[b].m[4 + r], z.skin[b].m[8 + r], z.skin[b].m[12 + r]};
            static const vec3 TONE[6] = {{1, .97f, .92f}, {.82f, .80f, .76f}, {.70f, .74f, .80f}, {.95f, .84f, .70f}, {.62f, .60f, .56f}, {.80f, .86f, .78f}}; vec3 tn = TONE[(int)(z.seed * 97) % 6];
            q[120] = {.001f + z.seed * .998f, z.flash, z.dead ? smooth(23.5f, 26, z.dead_t) : 0, z.human ? .2f : .35f + .65f * fmodf(z.seed * 5.7f, 1)}; if (z.human && !(z.dead && z.infect > 0 && z.infect < 2.5f)) q[120].w = z.skinT, q[121] = {z.tone, -1}; else q[121] = {tn, z.dead ? 0.f : 1.f}; n++; }
        if (n) for (auto& p : fig_[k].lod[l]) s.batches.push_back({&p.mesh, p.diff, p.nor, p.kind, first, n, fig_[k].mouth, fig_[k].eye, p.kind < 2, true}); }
    for (auto& z : list) if (z.dead && z.dead_t > .7f && z.dead_t < 26 && z.rag && z.rag->t > .7f) { float g = smooth(.7f, 5, z.dead_t) * .62f * z.scale; vec3 c = z.chest; s.items.push_back({&pool_, translate({c.x, z.floorY + .012f + z.seed * .006f, c.z}) * rotY(z.seed * 6) * scale({g, 1, g * .8f}), 0, false}); }
}
