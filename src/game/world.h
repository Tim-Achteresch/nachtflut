// Schauplatz "Pier 9": Kollision, Strahltests (Schuesse, Sicht, Schall) und Flussfeld fuer die Horde.
#pragma once
#include "../engine/mesh.h"
#include "../engine/renderer.h"
#include <vector>

struct Solid { vec3 lo, hi; int mat; float absorbDb; bool walk = true; }; // absorbDb: Schalldaempfung
struct RayHit { float t; vec3 n; int mat; };

class World {
public:
    static constexpr float HALF = 45;    // Kante des begehbaren Gelaendes
    static constexpr float QUAY = 45;    // dahinter liegt das Wasser
    static constexpr int G = 128;        // Flussfeld, 1 m je Zelle
    void build();
    const MeshData<Vertex>& mesh() const { return b_.d; }
    bool raycast(vec3 o, vec3 d, float maxT, RayHit& h) const;
    bool sight(vec3 a, vec3 b) const;
    float soundLoss(vec3 a, vec3 b) const;           // dB durch alle Waende auf der Strecke
    float ground(float x, float z, float feet, float step) const;
    // Kreis aus Waenden schieben. Liefert die Oberkante eines uebersteigbaren Hindernisses oder 0.
    float push(vec3& p, float r, float height, float step, bool player) const;
    void flowTo(vec3 target);
    vec3 flow(vec3 p) const;
    std::vector<vec3> spawns;                        // Wasserkante und Gassen
    struct Lamp { vec3 pos, color; float radius; int flicker; };
    std::vector<Lamp> lamps;
    vec3 generator{0, 0, 0}, beacon{36, 23.4f, 66};
private:
    void solid(vec3 lo, vec3 hi, int mat, vec3 color, float db, float chamfer = .02f, bool draw = true, bool walk = true);
    void container(float x, float z, float y, bool alongX, bool big, vec3 color, bool open = false);
    void crate(float x, float z, float s, float y = 0);
    void lamp(float x, float z, vec3 color, float dx, float dz, int flicker);
    void building(float x0, float z0, float x1, float z1, float h, vec3 c);
    MeshBuilder b_; std::vector<Solid> s_;
    std::vector<uint8_t> cost_; std::vector<float> dist_;
    std::vector<uint16_t> grid_[32 * 32]; // Solids je 4-m-Kachel fuer schnelle Kollision
    const std::vector<uint16_t>& near_(float x, float z) const;
};
