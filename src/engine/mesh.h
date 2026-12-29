// Geometrie wird vollstaendig im Code erzeugt: Bauteile (Quader, Zylinder) und organische Formen aus Distanzfeldern.
#pragma once
#include "math.h"
#include <functional>
#include <vector>

enum Mat { M_ASPHALT, M_CORRUGATED, M_CONCRETE, M_BRICK, M_WOOD, M_METAL, M_EMISSIVE, M_SKIN, M_CLOTH, M_GUN, M_GLOWEYE, M_WATER, M_WINDOW, M_HAZARD, M_RUBBER,
    M_PLASTER, M_WALLPAPER, M_FLOORWOOD, M_SIDING, M_ROOF, M_GREENMETAL, M_MUD, M_PLASTER2, M_PAINTWOOD, M_CONCFLOOR, M_BRICKRAW, M_GLASS, M_POLYMER, M_ROADMARK, M_BLOOD, M_STOCK,
    M_ASPHALT2, M_PAVE, M_SIDEWALK, M_YBRICK, M_FACADE, M_PANEL, M_TILE, M_CARPET, M_FTILE, M_PPLASTER, M_DECK, M_HANGAR, M_LAMINATE, M_WBRICK, M_GPLASTER, /* 31..45: Fotooberflaechen 16..30 */ M_CARPAINT, M_TOWER, M_SEAT, M_CARBON, M_LACK }; // ab M_PLASTER: Texturfarbe mal Farbe

struct Vertex { vec3 p, n, c; float mat; };
template <class V> struct MeshData { std::vector<V> v; std::vector<uint32_t> i; };

struct MeshBuilder {
    MeshData<Vertex> d;
    mat4 xf; vec3 color{1, 1, 1}; float mat = M_METAL;
    MeshBuilder& use(int m, vec3 c) { mat = (float)m; color = c; return *this; }
    void quad(vec3 a, vec3 b, vec3 c, vec3 e);                       // gegen den Uhrzeigersinn
    void box(vec3 lo, vec3 hi, float chamfer = 0);
    void cyl(vec3 a, vec3 b, float r0, float r1, int seg = 16, bool caps = true);
    void sphere(vec3 c, float r, int seg = 14);
    void append(const MeshData<Vertex>& m);
    // Seitenprofil (z, y) zwischen x0 und x1 ausziehen, Kanten mit Fase
    void extrude(std::vector<vec2> poly, float x0, float x1, float bevel);
    void strip(const std::vector<vec2>& path, float thick, float x0, float x1, float bevel); // Buegel, z. B. Abzugsbuegel
    void lathe(vec3 a, vec3 axis, const std::vector<vec2>& prof, int seg = 24);             // (Laenge, Radius)
};

using Sdf = std::function<float(vec3)>;
// Surface Nets: glattes Dreiecksnetz aus der Nullflaeche eines Distanzfeldes
void surfaceNets(const Sdf& f, vec3 lo, vec3 hi, float cell, std::vector<vec3>& pos, std::vector<vec3>& nrm, std::vector<uint32_t>& idx);
float sdCapsule(vec3 p, vec3 a, vec3 b, float ra, float rb);
float sdEllipsoid(vec3 p, vec3 c, vec3 r);
float smin(float a, float b, float k);
