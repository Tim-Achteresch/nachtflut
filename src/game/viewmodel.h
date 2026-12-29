// Ego-Ansicht: Waffenmodelle (Eigenentwuerfe, keine Hersteller), Arme mit Fingern und alle Handanimationen.
#pragma once
#include "../engine/renderer.h"

enum WeaponId { W_PISTOL, W_SMG, W_RIFLE, W_SHOTGUN, W_LAUNCHER, W_REVOLVER, W_AK, W_DMR, W_SNIPER, W_DOUBLE, W_LMG, W_COUNT };
inline bool ammoGun(int w) { return w != W_PISTOL && w != W_LAUNCHER; } inline bool scoped(int w) { return w == W_DMR || w == W_SNIPER; } inline bool handGun(int w) { return w == W_PISTOL || w == W_REVOLVER; }
struct HandPose { vec3 wrist, fwd, thumb; float curl[5]; }; // Handgelenk, Fingerrichtung, Daumenseite, Beugung Daumen..kleiner Finger

struct ViewState {
    int weapon = 0; float ads = 0, kick = 0, reload = -1, swap = 0, bobT = 0, bobA = 0, swayX = 0, swayY = 0, sprint = 0, pump = 0, slide = 0, melee = -1, toss = -1, wall = 0, time = 0, draw = 1, use = 0; float reloadT = 2; bool empty = false, loaded = true;
};
class ViewModel {
public:
    void init(Renderer& r);
    void draw(Scene& s, const mat4& cam, const ViewState& v);
    void drawWorld(Scene& s, int weapon, const mat4& m) const; // Waffe als Gegenstand (Shop, Werkbank)
    vec3 muzzle, eject, ejectDir, cloth{.42f, .46f, .34f}; float skin = .1f; int glove = 0; // Aussehen der eigenen Figur
    vec3 grip(int w) const { return gun_[w].left.wrist - gun_[w].right.wrist; } // linke Hand von der rechten aus
    vec3 drawHeld(Scene& s, int weapon, vec3 hand, float yaw, float pitch) const; // Waffe in der Hand eines Mitspielers, liefert die Muendung
    static const wchar_t* name(int w);
private:
    struct Gun { GpuMesh body, mag, slide; vec3 muzzle, sight, eject, hip; HandPose right, left, magHand, bolt; float travel; vec3 magDir; };
    void build(Renderer& r); void buildMore(Renderer& r); void loadArms();
    mat4 macheteFix() const { return mat4(); }
    void arm(vec4* out, const mat4& weapon, const HandPose& h, int side, const mat4& cam) const;
    Gun gun_[W_COUNT]; GpuMesh sleeve_, glove_, skin_; GLuint skinTex_ = 0;
    static constexpr int NB = 36; vec3 J_[NB], T_[NB]; int P_[NB]; Model machete_, nade_;
};
