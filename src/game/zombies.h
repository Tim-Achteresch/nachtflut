// Die Infizierten: Figuren (assets/chars), Animation (Gehclip + prozedural) und Hordenverhalten.
#pragma once
#include "world.h"
#include "../engine/spatial_audio.h"
#include "ragdoll.h"
#include <memory>
#include <vector>

enum Bone { B_PELVIS, B_SPINE, B_CHEST, B_NECK, B_HEAD, B_JAW,
    B_LCLAV, B_LUARM, B_LFARM, B_LHAND, B_LFING1, B_LFING2, B_LTHUMB1, B_LTHUMB2, B_RCLAV, B_RUARM, B_RFARM, B_RHAND, B_RFING1, B_RFING2, B_RTHUMB1, B_RTHUMB2,
    B_LTHIGH, B_LSHIN, B_LFOOT, B_LTOE, B_RTHIGH, B_RSHIN, B_RFOOT, B_RTOE, B_COUNT };
enum class Kind { Runner, Brute, Howler };

struct Zombie {
    vec3 pos, vel; float yaw = 0, hp = 1, maxHp = 1, speed = 5, scale = 1, seed = 0, phase = 0;
    Kind kind = Kind::Runner; int model = 0; bool dead = false;
    float dead_t = 0, fall = 1, flash = 0, attack = -1, stagger = 0, emerge = 0, growlIn = 0, boost = 0, strafe = 0, aware = 0; bool didHit = false, idle = false;
    float climb = 0, floorY = 0, stuckT = 0, dodge = 0; vec3 stuckAt; int stuckN = 0; VoiceId voice = 0; vec3 head, chest, pelvis, knee[2], foot[2]; int lod = 0; int human = 0; /* 1 Zivilist, 2 Verbuendeter */ float infect = 0, rise = 0, fear = 0; vec3 tone{1, 1, 1}, jp[RP], home; std::shared_ptr<Ragdoll> rag;
    mat4 skin[B_COUNT];
};
struct ZombieEvents { // Rueckmeldungen an das Spiel
    float damage = 0; vec3 from;
    std::vector<std::pair<int, int>> sounds; // (Index, Art): 0 Knurren, 1 Angriff, 2 Heulen, 3 Schritt, 4 Schrei eines Menschen, 5 Biss
};
class Zombies {
public:
    void init(Renderer& r);
    void spawn(vec3 p, Kind k, int wave, Rng& rng, float runners = .25f);
    void update(float dt, const World& w, vec3 player, float playerY, bool playerAlive, ZombieEvents& ev, Rng& rng);
    void draw(Scene& s) const;
    void kill(Zombie& z, vec3 dir, float force, bool head, vec3 at); float hpMul = 1;
    void alert(vec3 p, float radius) { for (auto& z : list) if (z.idle && length(z.pos - p) < radius) z.idle = false; }
    // Trefferpruefung: Index oder -1, head = Kopftreffer
    int raycast(vec3 o, vec3 d, float maxT, float& t, bool& head) const;
    int alive() const { int n = 0; for (auto& z : list) n += !z.dead && !z.human; return n; }
    void pose(Zombie& z) const;
    std::vector<Zombie> list;
private:
    static constexpr int MODELS = 9;
    struct Part { GpuMesh mesh; GLuint diff, nor; int kind; };
    struct Figure { vec3 joint[B_COUNT]; mat4 rest[B_COUNT]; std::vector<Part> lod[3]; vec3 mouth, eye; } fig_[MODELS];
    int parent_[B_COUNT]{}; std::vector<mat4> clip_; int frames_ = 0; std::vector<vec3> root_;
    GpuMesh pool_; const World* w0_ = nullptr;
};
