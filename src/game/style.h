// Farben und Bausteine der Oberflaeche: dunkles Glas, runde Ecken, ein warmer Akzent.
#pragma once
#include "game.h"
static const vec4 INK{.93f, .95f, .94f, 1}, DIM{.80f, .85f, .85f, .66f}, SODIUM{1, .62f, .22f, 1}, GLOW{.42f, .90f, .76f, 1}, RED{.98f, .28f, .22f, 1}, SHADE{0, 0, 0, .42f}, GLASS{.035f, .048f, .055f, .74f};
static inline vec4 al(vec4 c, float a) { c.w *= a; return c; }
static inline void panel(Ui& u, float x, float y, float w, float h, float k, float a = 1, float r = 14) { // Glasflaeche mit Schatten und feinem Rand
    u.shadow(x - 2 * k, y + 5 * k, w + 4 * k, h + 4 * k, (r + 4) * k, 16 * k, {0, 0, 0, .42f * a}); u.round(x, y, w, h, r * k, {.062f, .080f, .088f, .80f * a}, {.026f, .036f, .042f, .84f * a}); u.border(x, y, w, h, r * k, std::max(1.f, 1.4f * k), {1, 1, 1, .10f * a});
}
static inline void bar(Ui& u, float x, float y, float w, float h, float t, vec4 c) { u.round(x, y, w, h, h / 2, {1, 1, 1, .13f}); t = sat(t); if (t > .004f) u.round(x, y, std::max(h, w * t), h, h / 2, c, al(c, .80f)); }
static inline void keycap(Ui& u, float x, float y, float w, float h, float k, const std::wstring& s) { u.round(x, y + 2 * k, w, h, 7 * k, {.45f, .47f, .47f, 1}); u.round(x, y, w, h - 2 * k, 7 * k, {.97f, .98f, .97f, 1}, {.84f, .86f, .85f, 1}); u.text(x + w / 2, y + h / 2 - 16 * k, 25 * k, s, {.05f, .06f, .07f, 1}, .5f, true); }
