// Handhaltung an Waffen: gemeinsam fuer die Ego-Arme und die Figuren der Mitspieler.
#pragma once
#include "../engine/math.h"
struct HandPose { vec3 wrist, fwd, thumb; float curl[5]; }; // Handgelenk, Fingerrichtung, Daumenseite, Beugung Daumen..kleiner Finger
struct Basis { vec3 a, b, c; };
inline Basis basis(vec3 f, vec3 t) { f = normalize(f); vec3 c = normalize(cross(f, t)); return {f, cross(c, f), c}; }
inline mat4 mapBasis(const Basis& from, const Basis& to) { mat4 r; for (int c = 0; c < 3; c++) for (int i = 0; i < 3; i++) r.m[c * 4 + i] = to.a[i] * from.a[c] + to.b[i] * from.b[c] + to.c[i] * from.c[c]; return r; }
inline mat4 rotAxis(vec3 u, float a) { u = normalize(u); float c = cosf(a), s = sinf(a), t = 1 - c; mat4 r; r.m[0] = t * u.x * u.x + c; r.m[4] = t * u.x * u.y - s * u.z; r.m[8] = t * u.x * u.z + s * u.y; r.m[1] = t * u.x * u.y + s * u.z; r.m[5] = t * u.y * u.y + c; r.m[9] = t * u.y * u.z - s * u.x; r.m[2] = t * u.x * u.z - s * u.y; r.m[6] = t * u.y * u.z + s * u.x; r.m[10] = t * u.z * u.z + c; return r; }
inline mat4 between(vec3 a, vec3 b) { a = normalize(a); b = normalize(b); vec3 c = cross(a, b); float l = length(c); return l < 1e-5f ? mat4() : rotAxis(c, atan2f(l, dot(a, b))); }
