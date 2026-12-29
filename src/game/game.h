// Spielablauf von NACHTFLUT: Kampagne mit Auftraegen, Endlosmodus, Spieler, Waffen, Laden und HUD.
#pragma once
#include <map>
#include "../engine/platform.h"
#include "../engine/renderer.h"
#include "../engine/spatial_audio.h"
#include "../engine/net.h"
#include "world.h"
#include "zombies.h"
#include "viewmodel.h"
#include <functional>

enum Act { A_FWD, A_LEFT, A_BACK, A_RIGHT, A_RUN, A_JUMP, A_DUCK, A_RELOAD, A_MELEE, A_NADE, A_USE, A_LIGHT, A_MAP, A_COUNT };
struct ActInfo { const wchar_t* name; int key; }; extern const ActInfo ACTS[A_COUNT]; std::wstring keyName(int vk);
struct Look { int body = 0, skin = 1, cloth = 0, glove = 0; }; constexpr int LOOK_N[4] = {5, 6, 10, 6}; // eigene Figur
struct Settings {
    std::wstring name; Look look;
    float sens = 1, volume = .8f, music = .6f, fov = 90, scale = 1; int hrtf = 1, fullscreen = 1; int best = 0, bestWave = 0;
    int epic = 0; // Online ueber Epic: 0 noch nicht gefragt, 1 ja, 2 direkt
    int reach = 0, mission = 0, scrap = 0, owned = 1, armor = 0, done = 0, levels[W_COUNT]{}; // Spielstand der Kampagne
    int minimap = 1, diff = 1, view = 2, detail = 2, tex = 1, vsync = 1, keys[A_COUNT]; Settings() { for (int i = 0; i < A_COUNT; i++) keys[i] = ACTS[i].key; }
    void load(); void save() const;
};
struct Weapon {
    int mag, reserveMax, pellets; float dmg, rpm, spread, recoil, reloadT, range; bool autoFire; int cost, ammoCost;
    bool owned = false; int ammo = 0, reserve = 0, level = 0;
};
struct Objective {
    enum Type { Collect, Hold, Survive, Hunt, Destroy, Reach, Break } type; std::wstring text; std::string where; // Ortsname, siehe Game::places
     int need = 1; float time = 0; std::wstring action, after; const char* item = nullptr; float itemScale = 1; std::vector<World::Place> spots; // Hunt: need Kolosse, Hold/Survive: time Sekunden
    std::vector<char> got; int have = 0; float t = 0;
};
struct Npc { std::string where; int model; std::wstring name; vec3 tone; };
struct Mission { std::wstring name, radio; float day; int level, crowd, reward; std::vector<Objective> goals; int chapter = 1, map = 0, special = -1; std::string start; float startYaw = 0; int civ = 0; std::vector<Npc> npcs; }; // special 0..5: Ablauf an Pier 9
constexpr int PIER = 2, MISSIONS = 18, CHAPTERS = 7; struct Chapter { const wchar_t* name; const wchar_t* place; const wchar_t* story; }; extern const Chapter CHAP[CHAPTERS + 1];

class Game {
public:
    struct MapRect { float x0, z0, x1, z1; int kind; };
    struct Cheat { bool god = false, ammo = false, stamina = false, ghost = false, fly = false, stop = false, noSpawn = false; float speed = 1, jump = 1, time = 1, dmg = 1, day = -1; int crowd = 0; };
    enum class State { Menu, Play, Shop, Pause, Options, Dead, Win, Map, Brief, Pick, Skin, Lobby, Admin };
    void init(Platform& p, Renderer& r, SpatialAudio& a, Ui& ui);
    void frame(float dt);
    bool quit = false, bot = false, headless = false; // bot: Selbsttest spielt automatisch
    void loadMap(int m); void startRun(int wave = 1, int map = 0);                      // Endlosmodus
    void startMission(int m, bool fresh);
    void setState(State s);
    State state() const { return st_; }
    // Testmodus
    void debugView(vec3 pos, float yaw, float pitch) { pos_ = pos; yaw_ = yaw; pitch_ = pitch; vel_ = {}; fade_ = 0; }
    void debugSeed(uint32_t s) { rng_ = Rng(s); }
    void debugWeapon(int w) { wp_[w].owned = true; if (!wp_[w].ammo) wp_[w].ammo = wp_[w].mag; wp_[w].reserve = wp_[w].reserveMax; cur_ = w; swapT_ = 0; reload_ = -1; }
    void debugGoal() { nextGoal(); }
    void netFrame(float dt); void netStop(); void netHost(bool local); bool netJoin(const std::wstring& c, bool local); std::wstring netText() const; void debugDown() { hp_ = 1; damage(500, pos_); }
    Cheat& debugCheat() { return cheat_; } bool unlocked() const { return admin_; } bool freeMode() const { return free_; } float health() const { return hp_; } void debugTeleport(vec3 p) { teleport(p); } void openAdmin(); void startFree(int map); void debugAdmin(bool on, int tab) { admin_ = on; adminTab_ = tab; } void debugSpawn(int kind) { spawnCar(kind); }
    static void drawLoading(Ui& u, float W, float H, int map, float t, const std::wstring& what, float time, int tip); static void showLoading(Platform& p, Ui& u, int map, float t, const std::wstring& what, float time, int tip); std::function<void(float, const wchar_t*)> onLoad; // Fortschritt beim Start
    void debugShop(int sel) { shopSel_ = sel; }
    int mission() const { return mi_; } int goal() const { return goal_; } vec3 playerPos() const { return pos_; } World& world() { return world_; } bool driving() const { return drive_ >= 0; } void debugMap() { openMap(); } void debugPage(int p) { page_ = p; } int debugCar() const { return nearCar(); } const Mission& missionAt(int m) const { return missions_[m]; }
    void applyLook(); std::string stats() const; float dayTest = -1; bool freeze = false; std::function<void(Scene&, const mat4&)> debugDraw;
    Net net; Zombies zombies; ViewModel vm; Settings set; float botGod = 0; void setMap(int m) { loadMap(m); }
private:
    struct Grenade { vec3 pos, vel; float t; bool ghost = false; }; // ghost: gehoert einem Mitspieler, nur zur Anzeige
    struct Rocket { vec3 pos, vel; float t; bool ghost = false; };
    struct Casing { vec3 pos, vel; float t, a, spin; bool shell; };
    struct Turret { vec3 pos; float yaw, cd, flash; int ammo; bool ghost = false; };
    struct Mate { bool on = false, down = false, light = false, duck = false, pass = false; std::wstring name; Look look; vec3 to, vel; float yaw = 0, pitch = 0, hp = 100, flash = 0, grace = 0, seen = 0, carV = 0, carYaw = 0; vec3 carPos; int gun = 0, car = -1, shots = -1; Zombie b; };
    std::vector<World::Place> places(const std::string& n) const; bool spawnPoint(float lo, float hi, vec3& out, bool hidden = true); void populate(float dt); void cars(float dt); void driveCar(float dt); void exitCar(); void openMap(); void drawMap(); void brief(); void pick(); void options(); int sp() const { return mi_ >= 0 ? missions_[mi_].special : -1; }
    int drive_ = -1, carNear_ = -1, page_ = 0, bind_ = -1, broke_ = 0; float carV_ = 0, carSteer_ = 0, popT_ = 0, briefT_ = 0, mapZoom_ = 1; vec2 mapPan_; std::vector<vec3> route_; vec3 routeTo_; std::vector<int> npcs_; VoiceId vCar_ = 0; float frameDt_ = 0, alarmT_ = 0, plumeT_ = 0; vec3 droneTgt_; int mapFor_ = -1; std::vector<MapRect> mapRects_; vec3 spot(float minD); int nearCar() const; int bestGun() const; std::wstring useKeyName() const { return keyName(set.keys[A_USE]); }
    void loadSounds(); void buildMeshes(); void buildMissions(); void resetRun();
    void updatePlayer(float dt); void fly(vec3 w, float dt); void updateWeapon(float dt); void fire(); void melee(); void updateWaves(float dt); void updateMission(float dt); void updatePickups(); void updateDrone(float dt); void updateWorldFx(float dt);
    void spawnGroup(int n, int level, float runners, float minDist); void wander(int n, int level); void nextGoal(); void finishMission(); void saveProgress(); bool inReach(vec3 p) const; bool useKey(vec3 p, float r, const std::wstring& txt, float hold, float dt);
    void explode(vec3 p, float radius = 7.5f, float dmg = 330); void hitZombie(int i, float dmg, bool head, vec3 dir, vec3 at, float force); void killZombie(int i, bool head, vec3 dir, float force, vec3 at);
    void damage(float d, vec3 from); void botInput(float dt); void particle(const Particle& p) { if (parts_.size() < 2600) parts_.push_back(p); }
    void burst(vec3 p, vec3 n, int kind); void buildScene(float dt); void hud(); void menus(); void shop(); void buy(int k); int price(int k) const; bool has(int k) const;
    bool button(float x, float y, float w, const std::wstring& s, bool enabled = true, bool primary = false); void slider(float x, float y, float w, const std::wstring& s, float& v, float lo, float hi, const std::wstring& val);
    void marker(vec3 p, const std::wstring& label, vec4 c); std::vector<vec3> marks_;
    VoiceId sfx(const Sound& s, vec3 p, float gain, float pitch = 1, float ref = 2, int prio = 2, vec3 vel = {}); VoiceId own(const Sound& s, float gain, float pitch = 1, vec3 at = {.1f, -.2f, -.4f});
    void say(const std::wstring& a, const std::wstring& b, float t) { msg_ = a; msg2_ = b; msgT_ = t; } void radio(const std::wstring& s) { radio_ = s; radioT_ = 0; radioLen_ = 4.5f + s.size() * .055f; }
    // Online: der Gastgeber rechnet Infizierte und Auftraege, jeder Gast seine eigene Figur
    bool guest() const { return net.role == Net::Guest; } bool coop() const { return net.role != Net::Off && inRun_; } float crowd() const; bool isLive() const { return st_ == State::Play || (coop() && (st_ == State::Shop || st_ == State::Map || st_ == State::Pause || (st_ == State::Options && back_ == State::Pause))); }
    Mate mates_[Net::MAXP]; bool inRun_ = false, pass_ = false, codeBad_ = false; int epoch_ = 0, hitter_ = -1, fired_ = 0, ownDiff_ = -1, field_ = 0; float down_ = 0, sendT_ = 0, snapT_ = 0; std::wstring codeIn_; int focus_ = -1;
    void netMsg(int from, NetReader& r); void netLeft(int i); void netStart(int to, bool fresh); void netState(int to); void putPlayer(NetWriter& w) const; void getPlayer(int i, NetReader& r, NetWriter* copy); void roster(); void moveMates(float dt); void putMates(); void throwMsg(int kind, vec3 p, vec3 v, float t); void guestMission(float dt); void boat(float dt); bool anyAlive() const; float playerDist(vec3 p) const; void boomFx(vec3 p); void reward(Kind k, bool head); void toMenu(); void getUp(); void mateCar(Mate& m, int car, bool pass);
    Zombie avatar(const Look& l) const; void skinScreen(); void lobby(); bool field(float x, float y, float w, const std::wstring& label, std::wstring& v, size_t max, int id);
    float rnd(float a, float b) { return rng_.range(a, b); } bool campaign() const { return mi_ >= 0; }

    // Admin-Menue und freies Spiel, Minimap, Ladebildschirm
    Cheat cheat_;
    bool admin_ = false, free_ = false, agree_ = false, pwBad_ = false; std::wstring adminPw_; int adminTab_ = 0, adminCar_ = -1; float mapR_ = 46, hpShow_ = 1, freeT_ = 0;
    void spawnCar(int kind); void teleport(vec3 p); bool toggle(float x, float y, float w, const std::wstring& s, bool& v); bool chip(float x, float y, float w, const std::wstring& s, bool on, bool en = true); void adminScreen(); void updateFree(float dt); void noCheats();
    bool card(float x, float y, float w, float h, const char* img, const std::wstring& title, const std::wstring& sub, bool en, bool on = false); void mapData(); void minimap(float cx, float cy, float R, float k); void loadingPause(int map, float from, float sec);

    Platform* pf_; Renderer* rd_; SpatialAudio* au_; Ui* ui_; World world_; Scene sc_; Rng rng_{4711};
    State st_ = State::Menu, back_ = State::Menu; double clock_ = 0;
    // Spieler
    vec3 pos_{0, 0, 14}, vel_; float yaw_ = 0, pitch_ = 0, eye_ = 1.68f, bobT_ = 0, bobA_ = 0, land_ = 0, stepD_ = 0, stamina_ = 1, vault_ = 0, bodyH_ = 1.75f, sprintA_ = 0; bool ground_ = true, sprint_ = false, inside_ = false;
    float mob_ = 0, keep_ = 0; /* Treffer der letzten Zeit; gemerkter Stand beim Nachladen */ float hp_ = 100, armor_ = 0, hpMax_ = 100, regen_ = 0, hurt_ = 0, stun_ = 0, hurtYaw_ = 0, hurtDir_ = 0, deadT_ = 0, heart_ = 0, fade_ = 0;
    // Waffen
    Weapon wp_[W_COUNT]; int cur_ = 0, next_ = -1; float cd_ = 0, reload_ = -1, ads_ = 0, kick_ = 0, kickP_ = 0, swapT_ = 0, muzzle_ = 0, hitMark_ = 0, swayX_ = 0, swayY_ = 0, spreadX_ = 0, slide_ = 0, melee_ = -1, toss_ = -1, useA_ = 0, slotT_ = 0; bool hitHead_ = false, hitKill_ = false, light_ = false, emptyReload_ = false, tossed_ = false, struck_ = false, pumped_ = true;
    int grenades_ = 2; std::vector<Grenade> gren_; std::vector<Rocket> rock_; std::vector<Casing> cas_; std::vector<Turret> tur_; float boom_ = 0; vec3 boomPos_;
    // Auftraege
    std::vector<Mission> missions_; int mi_ = -1, goal_ = 0; float breakM_ = 0, hold_ = 0, spawnM_ = 0, clearT_ = 0; std::vector<char> ammoGot_; bool barr_[3]{}, power_ = false; std::wstring prompt_; float promptHold_ = 0; int huntLeft_ = 0; vec3 boatPos_; float boatA_ = 0;
    std::wstring radio_; float radioT_ = 0, radioLen_ = 0;
    // Endlosmodus
    int wave_ = 0, toSpawn_ = 0, score_ = 0, scrap_ = 0, kills_ = 0, heads_ = 0, shots_ = 0, hits_ = 0; float spawnT_ = 0, breakT_ = 0, flowT_ = 0; bool inBreak_ = false, newBest_ = false;
    bool droneOn_ = false, crateOn_ = false; float droneT_ = 0; vec3 dronePos_, droneVel_, cratePos_; float crateY_ = 0; int shopSel_ = 0;
    float flashT_ = 6, lightning_ = 0, thunderT_ = -1, shake_ = 0, beam_ = 0, dawn_ = 0, day_ = 1, combat_ = 0; std::wstring msg_, msg2_; float msgT_ = 0; std::vector<Particle> parts_; std::vector<std::pair<std::wstring, float>> pops_;
    bool debug_ = false; float fps_ = 60, hitGrace_ = 0; bool click_ = false; bool botBack_ = false; int botStrafe_ = 1, botBuy_ = -1; float botT_ = 0, botFlow_ = 0, botStuck_ = 0; vec3 botLast_;
    GpuMesh mDrone_, mRotor_, mCrate_, mTurB_, mTurH_, mCase_, mShell_, mBoat_, mRocket_; std::map<int, std::pair<GpuMesh, GpuMesh>> carMesh_; float smokeT_ = 0;
    Sound sGun_[W_COUNT + 1][3], sBoom_, sGrowl_[8], sAtk_[4], sDeath_[5], sScream_, sStep_[4], sWet_[4], sClick_, sDry_, sHit_[3], sHurt_, sPick_, sHorn_, sThunder_[2], sHeart_, sHum_, sEngine_, sDrone_, sRain_, sWaves_, sPad_, sPulse_, sSwish_, sRadio_;
    VoiceId vRain_ = 0, vPad_ = 0, vPulse_ = 0, vHum_ = 0, vWaves_[2]{}, vDrone_ = 0, vBoat_ = 0; vec3 lisVel_;
};
std::wstring fmt(const wchar_t* f, ...);
vec3 fwdOf(float yaw, float pitch);
struct ShopItem { const wchar_t* name; const wchar_t* text; int cost; };
constexpr int S_AMMO = W_COUNT, S_UP = W_COUNT + 1, S_HEAL = W_COUNT + 2, S_VEST = W_COUNT + 3, S_NADE = W_COUNT + 4, S_TURRET = W_COUNT + 5, SHOP_N = W_COUNT + 6; extern const ShopItem SHOP[SHOP_N]; // erst die Waffen, dann Vorraete
