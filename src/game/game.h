// Spielablauf von NACHTFLUT: Zustaende, Spieler, Waffen, Wellen, Versorgung, HUD.
#pragma once
#include "../engine/platform.h"
#include "../engine/renderer.h"
#include "../engine/spatial_audio.h"
#include "world.h"
#include "zombies.h"

struct Settings {
    float sens = 1, volume = .8f, music = .6f, fov = 90, scale = 1; int hrtf = 1, fullscreen = 1; int best = 0, bestWave = 0;
    void load(); void save() const;
};
struct Weapon {
    const wchar_t* name; int mag, reserveMax, pellets; float dmg, rpm, spread, recoil, reloadT, range; bool autoFire;
    bool owned = false; int ammo = 0, reserve = 0, level = 0;
};
class Game {
public:
    enum class State { Menu, Play, Shop, Pause, Options, Dead, Win };
    void init(Platform& p, Renderer& r, SpatialAudio& a, Ui& ui);
    void frame(float dt);
    bool quit = false, bot = false, headless = false; // bot: Selbsttest spielt automatisch
    // fuer den Testmodus
    void startRun(int wave = 1);
    void setState(State s);
    State state() const { return st_; }
    void debugView(vec3 pos, float yaw, float pitch) { pos_ = pos; yaw_ = yaw; pitch_ = pitch; vel_ = {}; }
    void debugSeed(uint32_t s) { rng_ = Rng(s); }
    void debugWeapon(int w) { wp_[w].owned = true; if (!wp_[w].ammo) wp_[w].ammo = wp_[w].mag; cur_ = w; }
    std::string stats() const;
    Zombies zombies; Settings set; float botGod = 0;
private:
    struct Grenade { vec3 pos, vel; float t; };
    struct Turret { vec3 pos; float yaw, cd, flash; int ammo; };
    void loadSounds(); void buildMeshes();
    void updatePlayer(float dt); void updateWeapon(float dt); void fire(); void updateWaves(float dt); void updateDrone(float dt); void updateWorldFx(float dt);
    void explode(vec3 p); void hitZombie(int i, float dmg, bool head, vec3 dir, vec3 at, float force); void killZombie(int i, bool head, vec3 dir, float force);
    void damage(float d, vec3 from); void botInput(float dt); void particle(const Particle& p) { if (parts_.size() < 2600) parts_.push_back(p); }
    void burst(vec3 p, vec3 n, int kind); void buildScene(float dt); void hud(); void menus(); void buy(int k);
    bool button(float x, float y, float w, const std::wstring& s, bool enabled = true); void slider(float x, float y, float w, const std::wstring& s, float& v, float lo, float hi, const std::wstring& val);
    VoiceId sfx(const Sound& s, vec3 p, float gain, float pitch = 1, float ref = 2, int prio = 2, vec3 vel = {});
    void say(const std::wstring& a, const std::wstring& b, float t) { msg_ = a; msg2_ = b; msgT_ = t; }
    float rnd(float a, float b) { return rng_.range(a, b); }

    Platform* pf_; Renderer* rd_; SpatialAudio* au_; Ui* ui_; World world_; Scene sc_; Rng rng_{4711};
    State st_ = State::Menu, back_ = State::Menu; double clock_ = 0;
    vec3 pos_{0, 0, 14}, vel_; float yaw_ = 0, pitch_ = 0, eye_ = 1.68f, bobT_ = 0, bobA_ = 0, land_ = 0, stepD_ = 0, stamina_ = 1; bool ground_ = true, sprint_ = false;
    float hp_ = 100, armor_ = 0, hpMax_ = 100, regen_ = 0, hurt_ = 0, stun_ = 0, hurtYaw_ = 0, hurtDir_ = 0, fade_ = 0, deadT_ = 0, heart_ = 0;
    Weapon wp_[3]; int cur_ = 0; float cd_ = 0, reload_ = -1, ads_ = 0, kick_ = 0, kickP_ = 0, swapT_ = 0, muzzle_ = 0, hitMark_ = 0, swayX_ = 0, swayY_ = 0, spreadX_ = 0; bool hitHead_ = false, light_ = true; vec3 muzzlePos_;
    int grenades_ = 2; std::vector<Grenade> gren_; std::vector<Turret> tur_; float boom_ = 0; vec3 boomPos_;
    int wave_ = 0, toSpawn_ = 0, score_ = 0, scrap_ = 0, kills_ = 0, heads_ = 0, shots_ = 0, hits_ = 0; float spawnT_ = 0, breakT_ = 0, waveT_ = 0, flowT_ = 0; bool inBreak_ = false, endless_ = false, newBest_ = false;
    bool droneOn_ = false, crateOn_ = false; float droneT_ = 0; vec3 dronePos_, droneVel_, cratePos_; float crateY_ = 0; int healed_ = 0;
    float flashT_ = 6, lightning_ = 0, thunderT_ = -1, shake_ = 0, beam_ = 0, dawn_ = 0, combat_ = 0; std::wstring msg_, msg2_; float msgT_ = 0; std::vector<Particle> parts_; std::vector<std::pair<std::wstring, float>> pops_;
    bool debug_ = false; float fps_ = 60, hitGrace_ = 0; float drag_ = 0; bool click_ = false; int botStrafe_ = 1, botWave_ = 0; float botT_ = 0;
    GpuMesh mGun_[3], mMag_[3], mDrone_, mRotor_, mCrate_, mGren_, mTurB_, mTurH_;
    Sound sGun_[4][3], sBoom_, sGrowl_[8], sAtk_[4], sDeath_[5], sScream_, sStep_[4], sWet_[4], sClick_, sDry_, sReload_, sHit_[3], sHurt_, sPick_, sHorn_, sThunder_[2], sHeart_, sHum_, sDrone_, sRain_, sWaves_, sPad_, sPulse_;
    VoiceId vRain_ = 0, vPad_ = 0, vPulse_ = 0, vHum_ = 0, vWaves_[2]{}, vDrone_ = 0; vec3 lisVel_;
};
