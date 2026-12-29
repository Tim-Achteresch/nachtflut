// Schauplatz "Pier 9": Kollision, Strahltests (Schuesse, Sicht, Schall) und Flussfeld fuer die Horde.
#pragma once
#include "../engine/mesh.h"
#include "../engine/renderer.h"
#include <unordered_map>
#include <string>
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
    const std::vector<Solid>& solids() const { return s_; }
    bool raycast(vec3 o, vec3 d, float maxT, RayHit& h) const;
    bool sight(vec3 a, vec3 b) const;
    float soundLoss(vec3 a, vec3 b) const;           // dB durch alle Waende auf der Strecke
    float ground(float x, float z, float feet, float step) const;
    // Kreis aus Waenden schieben. Liefert die Oberkante eines uebersteigbaren Hindernisses oder 0.
    float push(vec3& p, float r, float height, float step, bool player) const;
    void flowTo(vec3 target, int field = 0);
    vec3 flow(vec3 p, int field = 0) const;
    bool indoor(vec3 p) const { for (auto& r : rooms) if (p.x > r.first.x && p.x < r.second.x && p.z > r.first.z && p.z < r.second.z && p.y < r.second.y) return true; return false; }
    void block(int i, bool on); // Strassensperre i
    std::vector<vec3> spawns;                        // Wasserkante und Gassen
    struct Lamp { vec3 pos, color; float radius; int flicker; };
    std::vector<Lamp> lamps;
    vec3 generator{0, 0, 0}, beacon{36, 23.4f, 66};
    std::vector<PropDraw> props;                     // Moebel, Autos, Laternen ...
    std::vector<std::pair<vec3, vec3>> rooms;        // Innenraeume der Haeuser
    const Model* model(const std::string& name);
    struct Place { vec3 pos; float yaw = 0; };
    std::vector<Place> radioParts, meds, cans, barricades, ammo; Place bench, radio, console, start, boat; // Orte der Auftraege
private:
    void solid(vec3 lo, vec3 hi, int mat, vec3 color, float db, float chamfer = .02f, bool draw = true, bool walk = true);
    void container(float x, float z, float y, bool alongX, bool big, vec3 color, bool open = false);
    void crate(float x, float z, float s, float y = 0);
    void lamp(float x, float z, vec3 color, float dx, float dz, int flicker);
    void building(float x0, float z0, float x1, float z1, float h, vec3 c);
    struct Opening { float at, half, lo, hi; int kind; }; // 0 Tuer, 1 Fenster, 2 vernagelt
    void wall(bool alongX, float c, float a0, float a1, float y0, float y1, std::vector<Opening> op, int ext, vec3 extCol, int inner, vec3 inCol, float out);
    void house(float x0, float z0, float w, float d, int style, bool frontNorth, int seed);
    void prop(const char* name, float x, float y, float z, float yaw, float sc = 1, bool collide = true, vec3 tint = {1, 1, 1});
    void street();
    template <class F> void along(vec3 o, vec3 d, float len, F f) const;
    std::unordered_map<std::string, Model> models_;
    MeshBuilder b_; std::vector<Solid> s_;
    std::vector<uint8_t> cost_, edge_; /* 1 = nach rechts versperrt, 2 = nach unten */ std::vector<float> dist_[2]; int barrSolid_[3]{};
    std::vector<uint16_t> grid_[32 * 32]; // Solids je 4-m-Kachel fuer schnelle Kollision
    const std::vector<uint16_t>& near_(float x, float z) const;
};
