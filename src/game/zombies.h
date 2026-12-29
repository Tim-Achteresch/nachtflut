// Die "Ertrunkenen": Koerperbau aus Distanzfeldern, prozedurale Animation, Hordenverhalten.
#pragma once
#include "world.h"
#include "../engine/spatial_audio.h"
#include <vector>

enum Bone { B_PELVIS, B_CHEST, B_HEAD, B_LUARM, B_LFARM, B_RUARM, B_RFARM, B_LTHIGH, B_LSHIN, B_RTHIGH, B_RSHIN, B_LFOOT, B_RFOOT, B_COUNT };
enum class Kind { Runner, Brute, Howler };

struct Zombie {
    vec3 pos, vel; float yaw = 0, hp = 1, maxHp = 1, speed = 5, scale = 1, seed = 0, phase = 0;
    Kind kind = Kind::Runner; bool dead = false;
    float dead_t = 0, fall = 1, flash = 0, attack = -1, stagger = 0, emerge = 0, growlIn = 0, boost = 0, skill = 3, strafe = 0; bool didHit = false;
    float climb = 0; VoiceId voice = 0; vec3 head, chest; int lod = 0;
    mat4 bones[B_COUNT];
};
struct ZombieEvents { // Rueckmeldungen an das Spiel
    float damage = 0; vec3 from;
    std::vector<std::pair<int, int>> sounds; // (Index, Art): 0 Knurren, 1 Angriff, 2 Heulen, 3 Schritt
};
class Zombies {
public:
    void init(Renderer& r);
    void spawn(vec3 p, Kind k, int wave, Rng& rng);
    void update(float dt, const World& w, vec3 player, float playerY, bool playerAlive, ZombieEvents& ev, Rng& rng);
    void draw(Scene& s) const;
    // Trefferpruefung: Index oder -1, head = Kopftreffer
    int raycast(vec3 o, vec3 d, float maxT, float& t, bool& head) const;
    int alive() const { int n = 0; for (auto& z : list) n += !z.dead; return n; }
    std::vector<Zombie> list;
private:
    void pose(Zombie& z) const;
    GpuMesh mesh_[3][3];
};
