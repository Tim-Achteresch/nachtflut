// Schauplatz: Pier 9, die Stadt Brackhaven, Flugfeld, Fregatte und Insel in einer durchgehenden Welt. Kollision, Strahltests (Schuesse, Sicht, Schall) und Flussfeld fuer die Horde.
#pragma once
#include "../engine/mesh.h"
#include "../engine/renderer.h"
#include <unordered_map>
#include <string>
#include <map>
#include <vector>

struct Solid { vec3 lo, hi; int mat; float absorbDb; bool walk = true, terrace = false, rail = false; }; // absorbDb: Schalldaempfung
struct RayHit { float t; vec3 n; int mat; };

class World {
public:
    static constexpr float HALF = 45;    // Kante des begehbaren Gelaendes
    static constexpr float QUAY = 45;    // dahinter liegt das Wasser
    static constexpr int X0 = -256, Z0 = -448, GX = 512, GZ = 960; // Gesamtraster, 1 m je Zelle
    static constexpr int TX = GX / 4, TZ = GZ / 4, WIN = 176;      // Kollisionskacheln, Fenster der Flussfelder
    static constexpr int GOAL = 4;                                 // Feld 0..3: Spieler, 4: Auftragsziel ueber die ganze Welt
    static constexpr float DECK = 3.2f, SHIPZ = 112, ISLZ = 390;   // Fregatte und Insel
    int map = 0; const wchar_t* mapName = L"Brackhaven"; vec4 atmo, bounds; vec3 sun, sunCol, skyAmb; float fogDay = .0155f; // atmo: x klarer Himmel, y Schnee, z Staub
    void build(int map = 0);
    void freeMesh() { b_.d = {}; }
    float base(float x, float z) const;                           // Hoehe des Untergrunds ohne Bauteile, -2.2 ist Wasser
    std::vector<vec3> smokes; bool wet(float x, float z) const { float b = base(x, z); return map != 4 && b < -1 && b > -3; }
    bool walkable(vec3 p) const { int i = (int)floorf(p.x) - X0, j = (int)floorf(p.z) - Z0; return i >= 0 && j >= 0 && i < GX && j < GZ && cost_[j * GX + i]; }
    float flowDist(vec3 p, int field) const;
    void dump(vec3 p, int r) const; // Wegraster als Text (Test)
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
    bool indoor(vec3 p) const { for (auto& r : rooms) if (p.y > r.first.y - .5f && p.x > r.first.x && p.x < r.second.x && p.z > r.first.z && p.z < r.second.z && p.y < r.second.y) return true; return false; }
    void block(int i, bool on); // Strassensperre i
    std::vector<vec3> spawns;                        // Wasserkante und Gassen
    struct Lamp { vec3 pos, color; float radius; int flicker; };
    std::vector<Lamp> lamps;
    vec3 generator{0, 0, 0}, beacon{36, 23.4f, 66};
    std::vector<PropDraw> props;                     // Moebel, Autos, Laternen ...
    std::vector<std::pair<vec3, vec3>> rooms;        // Innenraeume der Haeuser
    const Model* model(const std::string& name);
    struct Place { vec3 pos; float yaw = 0; };
    std::map<std::string, std::vector<Place>> spots;  // benannte Orte der Kampagne
    const std::vector<Place>& at(const char* n) const { static const std::vector<Place> none{{{0, 0, 0}, 0}}; auto it = spots.find(n); return it == spots.end() ? none : it->second; }
    struct Car { vec3 pos; float yaw; int kind; vec3 color; int solid = -1; bool open = false, wreck = false; float alarm = 0; int loot = 0, tint = 0; }; // kind siehe vehicles.h
    std::vector<Car> cars; static vec3 carHalf(int kind); void parkCar(float x, float z, float yaw, int kind, int seed, bool wreck = false); void placeCar(int i, vec3 p, float yaw, bool on); // Kollision des Autos an- oder abmelden
    struct Zone { const wchar_t* name; float x0, z0, x1, z1; }; std::vector<Zone> zones; vec3 gate(const Zone& z) const { vec3 p{z.x0, 0, z.z0}; if (map || !walkable(p) || wet(p.x, p.z)) p = {(z.x0 + z.x1) / 2, 0, (z.z0 + z.z1) / 2}; p.y = base(p.x, p.z) + .2f; return p; } /* Anreisepunkt eines Viertels */ const wchar_t* zoneName(vec3 p) const;
    struct Foot { float x0, z0, x1, z1; int kind; }; std::vector<Foot> foots; // Grundrisse fuer die Karte: 0 geschlossen, 1 begehbar, 2 Park, 3 Strasse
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
    std::vector<uint8_t> cost_, edge_; /* 1 = nach rechts versperrt, 2 = nach unten */ int barrSolid_[3]{};
    struct Field { int x0 = 0, z0 = 0, w = 0, h = 0; std::vector<float> d; int last = -1; } fld_[5];
    std::vector<std::vector<uint32_t>> grid_; // Solids je 4-m-Kachel fuer schnelle Kollision
    const std::vector<uint32_t>& near_(float x, float z) const;
    // ---- Stadtgenerator (city.cpp)
    struct Loc { vec3 o, U, V; float W, D; int front; vec3 at(float u, float v, float y = 0) const { return o + U * u + V * v + vec3(0, y, 0); } float yaw(float fu, float fv) const { vec3 d = U * fu + V * fv; return atan2f(d.x, d.z); } };
    enum Room { R_LIVING, R_KITCHEN, R_BED, R_SHOP, R_STORE, R_OFFICE, R_CAFE, R_PHARM, R_WARD, R_LAB, R_LOBBY, R_CLASS, R_WORK, R_BARBER, R_LOCKER, R_EMPTY };
    Loc loc(float x0, float z0, float w, float d, float y, int front) const;
    void lwall(const Loc& L, bool alongU, float c, float a0, float a1, float y0, float y1, std::vector<Opening> op, int em, vec3 ec, int im, vec3 ic, float out);
    bool lprop(const Loc& L, const char* n, float u, float v, float yaw, float sc = 1, bool guard = true, float y = 0, bool col = true);
    void lbox(const Loc& L, vec3 a, vec3 b, int m, vec3 c, float ch = 0, bool solid = false, bool walk = true);
    void furnish(const Loc& L, float u0, float v0, float u1, float v1, int type, Rng& r);
    void windows(float x0, float z0, float w, float d, float y0, int floors, float fh, vec3 frame, Rng& r);
    void roof(float x0, float z0, float w, float d, float y, Rng& r);
    void sign(const Loc& L, float u, float y, const char* text, float size, vec3 col, vec3 back);
    void tower(float x0, float z0, float w, float d, int floors, int mat, vec3 col, int front, int room, const char* name, int seed);
    void complexe(float x0, float z0, float w, float d, int floors, int mat, vec3 col, int front, std::vector<int> frontRooms, std::vector<int> backRooms, const char* name, int seed, float y = 0, float C = 3.2f);
    void temple(); void fortress(); void winter(); void terrace(float x0, float z0, float x1, float z1, float y, int side, vec3 sc, int top, vec3 tc); void ground2(float x0, float z0, float x1, float z1, float y, int m, vec3 c); void stairs(float x0, float z0, float x1, float z1, float y0, float y1, bool ax, int m, vec3 c, bool cheeks = true);
    void makeBench(float x, float y, float z, float yaw); void tree(float x, float y, float z, float sc, vec3 tint); void tent(float x, float y, float z, vec3 c, Rng& r); void pagoda(float x0, float z0, float w, float d, float y, float h, float ov, vec3 trim); void torii(float x, float y, float z, float s); void lantern(float x, float y, float z); void hills(float r0, float r1, float h, int m, vec3 c, int seed, bool south); void watchtower(float x, float y, float z); void hedge(float x0, float z0, float x1, float z1, float y, int n, int seed);
    void bastion(); void bunker(); void sandbags(float x0, float z0, float x1, float z1, float y, int rows, int seed); void wire(vec3 a, vec3 c, float rad, bool block = true); void tpanels(float x0, float z0, float x1, float z1, float h);
    struct Plat { float x0, z0, x1, z1, y0, y1; int axis; bool cut = false; }; std::vector<uint32_t> propSolid_; std::vector<vec3> allDoors_; std::vector<Plat> plat_; std::vector<float> flr_; float waterZ_ = 1e9f; void pier();
    void city(); void block(int type, float x, float z, int seed); void airfield(); void ship(); void island(); void ground(); void backdrop();
    void addSolid(uint32_t k); void finishGrid(); std::vector<vec3> doors_; std::vector<std::pair<vec3, vec3>> taken_; mutable std::vector<uint32_t> seen_; mutable uint32_t stamp_ = 0;
};
