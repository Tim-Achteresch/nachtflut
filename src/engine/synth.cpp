#include "synth.h"
#include "math.h"
namespace synth {
namespace {
struct Svf { // Zustandsvariablenfilter
    float ic1 = 0, ic2 = 0, lp = 0, bp = 0, hp = 0;
    void run(float x, float fc, float q) {
        float g = tanf(PI * clampf(fc, 20, 19000) / RATE), k = 1 / q, a1 = 1 / (1 + g * (g + k)), v3 = x - ic2;
        float v1 = a1 * ic1 + g * a1 * v3, v2 = ic2 + g * v1;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
};
Buf make(float s, int ch = 1) { return Buf((size_t)(s * RATE) * ch); }
void normalizeTo(Buf& b, float peak) { float m = 1e-6f; for (float v : b) m = std::max(m, fabsf(v)); for (float& v : b) v *= peak / m; }
void fadeEnds(Buf& b) { size_t n = std::min<size_t>(b.size() / 2, 300); for (size_t i = 0; i < n; i++) { b[i] *= std::min(1.f, i / 20.f); b[b.size() - 1 - i] *= float(i) / n; } }
// Schleife nahtlos machen: Ende ueber den Anfang blenden
Buf seamless(const Buf& b, int ch, float sec) {
    size_t n = (size_t)(sec * RATE) * ch, len = b.size() - n; Buf r(b.begin(), b.begin() + len);
    for (size_t i = 0; i < n; i++) { float t = float(i) / n; r[i] = b[i] * sqrtf(t) + b[len + i] * sqrtf(1 - t); }
    return r;
}
float nz(Rng& r) { return r.f() * 2 - 1; }

// Stimme: Glottis-Saegezahn + Rauschen durch drei wandernde Formanten
Buf voice(int seed, float len, float f0, float f1, float rough, const float form[3], float open, float breath) {
    Rng r(seed); Buf b = make(len); Svf s[3], pre; float ph = 0, jit = 0, sub = 0, wob = r.range(3, 7), wp = r.range(0, 6);
    for (size_t i = 0; i < b.size(); i++) {
        float t = float(i) / b.size(), sec = float(i) / RATE;
        if (i % 90 == 0) jit = damp(jit, nz(r), 40, 90.f / RATE);
        float env = smooth(0, .12f, t) * (1 - smooth(.6f, 1, t)) * (.75f + .25f * sinf(sec * wob * 2 * PI + wp));
        float f = mix(f0, f1, t) * (1 + rough * .5f * jit + .05f * sinf(sec * wob * 5));
        ph += f / RATE; if (ph >= 1) { ph -= 1; sub = r.f() < rough ? r.range(.2f, .8f) : 1; }
        float g = (1 - 2 * ph) * sub + .6f * (ph < .12f ? 1.f : 0.f) + breath * nz(r);
        float v = 0, mv = 1 + open * sinf(PI * t);
        for (int k = 0; k < 3; k++) { s[k].run(g, form[k] * mv, 6.f); v += s[k].bp * (k == 0 ? 1.f : k == 1 ? .6f : .35f); }
        pre.run(v, 6000, .7f);
        b[i] = tanhf(pre.lp * 2.2f) * env;
    }
    normalizeTo(b, .8f); fadeEnds(b); return b;
}
}

Buf gunshot(Gun g, int seed) {
    struct P { float len, body, crack, tail, low, cut; };
    P p = g == Gun::Pistol ? P{.7f, 26, 120, 7, 150, 5200} : g == Gun::Rifle ? P{.8f, 22, 90, 6, 120, 7000} : g == Gun::Shotgun ? P{1.1f, 13, 60, 4.2f, 85, 4200} : P{.45f, 34, 130, 10, 190, 6500};
    Rng r(seed + 77); Buf b = make(p.len); Svf a, c, t; float ph = 0;
    for (size_t i = 0; i < b.size(); i++) {
        float s = float(i) / RATE, n = nz(r);
        a.run(n, p.cut * expf(-s * 14) + 350, .8f); c.run(n, 3500, .6f); t.run(n, 900 * expf(-s * 2.5f) + 160, .7f);
        ph += (p.low * expf(-s * 18) + 42) / RATE;
        float v = a.lp * expf(-s * p.body) * 2.4f + c.hp * expf(-s * p.crack) * 1.5f + sinf(ph * 2 * PI) * expf(-s * p.body * .55f) * 1.5f + t.lp * expf(-s * p.tail) * .8f;
        // Mechanik: Verschluss klackt kurz nach dem Schuss
        float m = s - .055f; if (m > 0 && g != Gun::Turret) v += sinf(m * 2 * PI * 2600) * expf(-m * 160) * .16f;
        b[i] = tanhf(v * 1.7f);
    }
    normalizeTo(b, .95f); fadeEnds(b); return b;
}
Buf explosion() {
    Rng r(5); Buf b = make(2.8f); Svf a, c; float ph = 0;
    for (size_t i = 0; i < b.size(); i++) {
        float s = float(i) / RATE, n = nz(r); a.run(n, 2600 * expf(-s * 3) + 90, .8f); c.run(n, 2500, .7f);
        ph += (75 * expf(-s * 5) + 26) / RATE;
        float deb = r.f() < .0012f * expf(-s) ? 1.f : 0.f;
        b[i] = tanhf(a.lp * 3.5f * expf(-s * 2.1f) + sinf(ph * 2 * PI) * 1.8f * expf(-s * 3) + c.hp * expf(-s * 30) + deb);
    }
    normalizeTo(b, .98f); fadeEnds(b); return b;
}
Buf growl(int seed) {
    Rng r(seed * 13 + 3); float f = r.range(58, 105); const float fm[3] = {r.range(280, 520), r.range(780, 1250), r.range(2100, 2700)};
    return voice(seed + 10, r.range(1.1f, 2.0f), f, f * r.range(.7f, 1.25f), .5f, fm, r.range(-.2f, .5f), .3f);
}
Buf attack(int seed) {
    Rng r(seed * 7 + 9); float f = r.range(120, 190); const float fm[3] = {620, 1350, 2700};
    return voice(seed + 40, .55f, f * 1.3f, f * .7f, .6f, fm, .5f, .45f);
}
Buf death(int seed) {
    Rng r(seed * 3 + 1); float f = r.range(95, 150); const float fm[3] = {520, 1100, 2400};
    return voice(seed + 70, 1.0f, f * 1.3f, f * .4f, .7f, fm, -.45f, .55f);
}
Buf scream() {
    const float fm[3] = {850, 1700, 3300}; Buf a = voice(301, 2.1f, 390, 620, .35f, fm, .35f, .5f), b = voice(302, 2.1f, 405, 660, .4f, fm, .2f, .3f);
    for (size_t i = 0; i < a.size(); i++) a[i] = tanhf(a[i] + b[i] * .8f);
    normalizeTo(a, .95f); return a;
}
Buf footstep(int seed, bool wet) {
    Rng r(seed + 500); Buf b = make(.26f); Svf a, c; float f = r.range(260, 420);
    for (size_t i = 0; i < b.size(); i++) {
        float s = float(i) / RATE, n = nz(r); a.run(n, f, .9f); c.run(n, 2400 + 2500 * s / .26f, 1.6f);
        b[i] = a.lp * expf(-s * 45) * 1.6f + (wet ? c.bp * .55f * smooth(0, .03f, s) * expf(-s * 24) : 0);
    }
    normalizeTo(b, .7f); fadeEnds(b); return b;
}
Buf click(float fr, float len, float noise) {
    Rng r(9); Buf b = make(len);
    for (size_t i = 0; i < b.size(); i++) { float s = float(i) / RATE; b[i] = (sinf(s * 2 * PI * fr) * (1 - noise) + nz(r) * noise) * expf(-s * 7 / len); }
    normalizeTo(b, .6f); fadeEnds(b); return b;
}
Buf reload() {
    Rng r(3); Buf b = make(1.35f); const float at[5] = {.08f, .42f, .82f, 1.06f, 1.14f}, fr[5] = {1500, 700, 1150, 2100, 1300}; Svf f[5];
    for (size_t i = 0; i < b.size(); i++) for (int k = 0; k < 5; k++) {
        float s = float(i) / RATE - at[k]; if (s < 0) continue;
        f[k].run(nz(r) * expf(-s * 60), fr[k] * 1.6f, 5); b[i] += f[k].bp * 1.5f + sinf(s * 2 * PI * fr[k]) * expf(-s * 90) * .5f;
    }
    normalizeTo(b, .55f); fadeEnds(b); return b;
}
Buf fleshHit(int seed) {
    Rng r(seed + 900); Buf b = make(.2f); Svf a; float ph = 0;
    for (size_t i = 0; i < b.size(); i++) { float s = float(i) / RATE; a.run(nz(r), 1500 * expf(-s * 22) + 200, 2); ph += (170 * expf(-s * 25) + 50) / RATE; b[i] = (a.lp * 1.6f + sinf(ph * 2 * PI) * .7f) * expf(-s * 26); }
    normalizeTo(b, .75f); fadeEnds(b); return b;
}
Buf hurt() { const float fm[3] = {560, 1150, 2500}; return voice(888, .32f, 165, 115, .12f, fm, -.2f, .25f); }
Buf swish() { // Luftzug: Machete, Wurf
    Rng r(61); Buf b = make(.32f); Svf f; for (size_t i = 0; i < b.size(); i++) { float t = i / (float)b.size(), e = sinf(PI * powf(t, .6f)); f.run(nz(r), 500 + 2600 * e, .9f); b[i] = f.bp * e * e * .8f; } return b;
}
Buf radioBurst() { // Rauschen und Quittungston des Funkgeraets
    Rng r(62); Buf b = make(.7f); Svf f; float p = 0; for (size_t i = 0; i < b.size(); i++) { float t = i / 44100.f; f.run(nz(r), 1900, .8f); p += 2 * PI * 1180 / 44100; float n = t < .5f ? .35f * (.6f + .4f * sinf(t * 90)) : 0, q = t > .5f && t < .64f ? .22f * sinf(p) : 0; b[i] = f.bp * n * std::min(1.f, t * 60) + q; } return b;
}
Buf pickup() {
    Buf b = make(.5f); const float n[3] = {440, 554.4f, 659.3f};
    for (size_t i = 0; i < b.size(); i++) for (int k = 0; k < 3; k++) { float s = float(i) / RATE - k * .07f; if (s > 0) b[i] += (sinf(s * 2 * PI * n[k]) + .3f * sinf(s * 4 * PI * n[k])) * expf(-s * 9); }
    normalizeTo(b, .45f); fadeEnds(b); return b;
}
Buf foghorn() {
    Buf b = make(5.f); Rng r(4); Svf f; float p1 = 0, p2 = 0;
    for (size_t i = 0; i < b.size(); i++) {
        float s = float(i) / RATE, e = smooth(0, .5f, s) * (1 - smooth(3.6f, 5, s)); p1 = fmodf(p1 + 73.4f / RATE, 1); p2 = fmodf(p2 + 110.3f / RATE, 1);
        f.run((p1 * 2 - 1) + (p2 * 2 - 1) * .7f + nz(r) * .12f, 260 + 380 * e, 1.1f); b[i] = tanhf(f.lp * 1.5f) * e;
    }
    normalizeTo(b, .9f); fadeEnds(b); return b;
}
Buf thunder(int seed) {
    Rng r(seed + 60); Buf b = make(6.f); Svf f; float g = 1;
    for (size_t i = 0; i < b.size(); i++) { float s = float(i) / RATE; if (i % 3500 == 0) g = r.range(.3f, 1.2f); f.run(nz(r), 420 * expf(-s * .8f) + 60, .8f); b[i] = tanhf(f.lp * 5 * damp(1, g, 3, .3f)) * smooth(0, .08f, s) * expf(-s * .65f); }
    normalizeTo(b, .9f); fadeEnds(b); return b;
}
Buf heartbeat() {
    Buf b = make(.9f); for (size_t i = 0; i < b.size(); i++) for (int k = 0; k < 2; k++) { float s = float(i) / RATE - k * .24f; if (s > 0) b[i] += sinf(2 * PI * (48 * s + 2.2f * (1 - expf(-s * 30)))) * expf(-s * 17) * (k ? .7f : 1.f); }
    normalizeTo(b, .9f); fadeEnds(b); return b;
}
Buf hum() {
    Rng r(8); Buf b = make(4.5f); Svf f, g;
    for (size_t i = 0; i < b.size(); i++) { float s = float(i) / RATE, put = powf(.5f + .5f * sinf(s * 2 * PI * 22), 3); f.run(nz(r), 500, 1); g.run(nz(r), 1800, 2); b[i] = sinf(s * 2 * PI * 50) * .5f + sinf(s * 2 * PI * 100) * .35f + sinf(s * 2 * PI * 150) * .15f + put * f.lp * 1.3f + g.bp * put * .15f; }
    normalizeTo(b, .6f); return seamless(b, 1, .5f);
}
Buf engine() { // Zuendfolge eines Sechszylinders: Grundton 60 Hz, tiefe Huellkurve je Umdrehung, etwas Ansauggeraeusch
    Rng r(12); Buf b = make(4.0f); Svf f, g; float ph = 0;
    for (size_t i = 0; i < b.size(); i++) { float s = float(i) / RATE; ph = fmodf(ph + 60.f * (1 + .004f * sinf(s * 2 * PI * 7)) / RATE, 1); float cyl = floorf(fmodf(s * 60, 6)), a = .82f + .18f * sinf(cyl * 2.3f), t = (powf(1 - ph, 2.2f) * 2 - .62f) * a; float w = t + .35f * sinf(2 * PI * ph * 2 + .6f) + .22f * sinf(2 * PI * ph * 3) + .10f * sinf(2 * PI * ph * 5); f.run(w + nz(r) * .10f, 1300, .9f); g.run(nz(r), 700, 1.2f); b[i] = tanhf(f.lp * 1.4f) + g.bp * .06f * (1 - ph); }
    normalizeTo(b, .6f); return seamless(b, 1, .5f);
}
Buf drone() {
    Rng r(18); Buf b = make(3.4f); Svf f; float p[4]{};
    for (size_t i = 0; i < b.size(); i++) { float s = float(i) / RATE, v = 0; for (int k = 0; k < 4; k++) { p[k] = fmodf(p[k] + (148 + k * 3.7f + 2 * sinf(s * (2 + k))) / RATE, 1); v += p[k] * 2 - 1; } f.run(v * .4f + nz(r) * .4f, 1700, 1); b[i] = f.lp; }
    normalizeTo(b, .7f); return seamless(b, 1, .4f);
}
Buf rainStereo() {
    Rng r(21); Buf b = make(9, 2); Svf f[2], g[2]; float dr[2]{}, df[2]{2000, 2000};
    for (size_t i = 0; i < b.size() / 2; i++) for (int c = 0; c < 2; c++) {
        float s = float(i) / RATE; f[c].run(nz(r), 5200, .5f); g[c].run(nz(r), 420 + 160 * sinf(s * .7f + c * 2), .6f);
        if (r.f() < .0009f) { dr[c] = r.range(.1f, .5f); df[c] = r.range(1200, 4500); }
        dr[c] *= .994f; b[i * 2 + c] = f[c].lp * .14f + g[c].lp * .28f * (1 + .4f * sinf(s * .9f)) + dr[c] * sinf(s * 2 * PI * df[c]) * .16f;
    }
    normalizeTo(b, .55f); return seamless(b, 2, 1);
}
Buf wavesLoop() {
    Rng r(31); Buf b = make(11); Svf f;
    for (size_t i = 0; i < b.size(); i++) { float s = float(i) / RATE, e = .25f + .75f * powf(.5f + .5f * sinf(s * 2 * PI / 5), 2.5f); f.run(nz(r), 300 + 1100 * e, .6f); b[i] = f.lp * e; }
    normalizeTo(b, .7f); return seamless(b, 1, 1);
}
Buf padStereo() {
    Buf b = make(26, 2); Rng r(55); const float ch[4][3] = {{55, 82.4f, 130.8f}, {51.9f, 77.8f, 123.5f}, {43.65f, 87.3f, 130.8f}, {49, 73.4f, 116.5f}}; Svf f[2]; float ph[2][3][2]{};
    for (size_t i = 0; i < b.size() / 2; i++) {
        float s = float(i) / RATE; int k = int(s / 6) % 4; float u = fmodf(s, 6), e = smooth(0, 1.6f, u) * (1 - smooth(4.4f, 6, u));
        for (int c = 0; c < 2; c++) {
            float v = 0; for (int n = 0; n < 3; n++) for (int d = 0; d < 2; d++) { float& p = ph[c][n][d]; p = fmodf(p + ch[k][n] * (1 + (d ? .004f : -.003f) * (c ? 1.f : 1.4f)) / RATE, 1); v += p * 2 - 1; }
            f[c].run(v * .16f * e + nz(r) * .008f, 190 + 170 * sinf(s * .5f + c), 1.4f); b[i * 2 + c] = f[c].lp;
        }
    }
    normalizeTo(b, .6f); return seamless(b, 2, 2);
}
Buf pulseStereo() { // 132 BPM, 4 Takte: tiefe Trommel, Metall, Bass
    const float beat = 60 / 132.f; Buf b((size_t)(beat * 16 * RATE) * 2); Rng r(66); const int kick[16] = {1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 0}; Svf h, bs; float bp = 0;
    const float bn[4] = {55, 55, 51.9f, 58.3f};
    for (size_t i = 0; i < b.size() / 2; i++) {
        float s = float(i) / RATE, st = beat / 4; int n = int(s / st); float u = s - n * st; float v = 0;
        for (int k = 0; k < 6 && n - k >= 0; k++) if (kick[(n - k) % 16]) { float q = u + k * st; v += sinf(2 * PI * (46 * q + 2.6f * (1 - expf(-q * 35)))) * expf(-q * 11) * .9f; break; }
        h.run(nz(r), 7000, .8f); float hat = h.hp * expf(-u * 70) * (n % 4 == 2 ? .22f : .08f);
        float q = fmodf(s, beat * 4) - beat * 2; if (q > 0) v += (sinf(q * 2 * PI * 317) + sinf(q * 2 * PI * 463)) * expf(-q * 9) * .1f;
        bp = fmodf(bp + bn[int(s / (beat * 4)) % 4] / RATE, 1); bs.run(bp * 2 - 1, 130 + 500 * expf(-u * 16), 2.2f); v += bs.lp * .33f;
        float pan = n & 1 ? .7f : 1.3f; b[i * 2] = tanhf(v + hat * pan); b[i * 2 + 1] = tanhf(v + hat * (2 - pan));
    }
    normalizeTo(b, .7f); return b;
}
}
