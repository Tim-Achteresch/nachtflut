#pragma once
#include "../engine/mesh.h"
// kind 0 Limousine, 1 Kombi, 2 Transporter, 3 Polizei, 4 Krankenwagen, 5 Gelaendewagen, 6 Lastwagen, 7 Radpanzer. Front zeigt nach +z.
constexpr int CAR_KINDS = 8;
vec3 carPalette(int kind, int i);
void buildVehicle(int kind, vec3 col, MeshData<Vertex>& body, MeshData<Vertex>& glass);
