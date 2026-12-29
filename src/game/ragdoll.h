// Koerperphysik nach dem Tod: 15 Punkte mit festen Abstaenden (Verlet), Boden, Waende, Reibung.
#pragma once
#include "world.h"
constexpr int RP = 15; // 0 Becken, 1 Hals, 2 Kopf, 3-5 linker Arm, 6-8 rechter Arm, 9-11 linkes Bein, 12-14 rechtes Bein
struct Ragdoll {
    vec3 p[RP], q[RP], p0[RP]; float len[32]{}, scale = 1, t = 0, acc = 0; bool sleep = false; mat4 skin0[40];
    void start(const vec3* pts, const mat4* skin, int bones, float sc, vec3 vel);
    void push(int i, vec3 v) { q[i] -= v * (1 / 120.f); sleep = false; }          // Geschwindigkeit auf einen Punkt geben
    void step(float dt, const World& w);
    void apply(mat4* skin, int bones, const int* group) const;                    // group: Koerperteil je Knochen
};
