#pragma once
#include "../engine/mesh.h"
// kind 0 Limousine, 1 Kombi, 2 Transporter, 3 Polizei, 4 Krankenwagen, 5 Gelaendewagen, 6 Lastwagen, 7 Radpanzer. Front zeigt nach +z.
constexpr int CAR_KINDS = 9, CAR_SPORT = 8; // 8: roter Sportwagen mit Kohlefaser
inline bool carMil(int k) { return k >= 5 && k <= 7; } inline bool carHeavy(int k) { return k == 6 || k == 7; }
inline float carTop(int k) { return k == CAR_SPORT ? 44.5f : carHeavy(k) ? 11.f : k == 2 || k >= 4 ? 15.f : 19.f; } // Hoechsttempo in m/s
vec3 carPalette(int kind, int i);
void buildVehicle(int kind, vec3 col, MeshData<Vertex>& body, MeshData<Vertex>& glass);
