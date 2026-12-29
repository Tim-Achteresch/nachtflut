// Deferred Renderer. Ablauf: Schatten -> G-Buffer -> SSAO -> Licht -> Nebel -> Spiegelung/Mischen -> Partikel -> Bloom -> Tonemap -> FXAA -> UI
#pragma once
#include "gl.h"
#include "mesh.h"
#include "assets.h"
#include <string>
#include <unordered_map>
#include <vector>

struct PointLight { vec3 pos; float radius; vec3 color; };
struct DrawItem { const GpuMesh* mesh; mat4 model; float glow = 0; bool shadow = true; };
constexpr int SKIN_BONES = 40, SKIN_STRIDE = SKIN_BONES * 3 + 2; // vec4 je Figur, muss zu CHAR_VS passen
enum CharKind { CK_SKIN, CK_CLOTH, CK_HAIR, CK_EYE, CK_TEETH, CK_ARM };
struct SkinBatch { const GpuMesh* mesh; GLuint diff, nor; int kind, first, count; vec3 mouth, eye; bool shadow = true, view = true; };
struct PropDraw { const Model* model; mat4 m; vec3 tint{1, 1, 1}; bool shadow = true; float scale = 1; };
struct Particle { vec3 pos, vel, color; float alpha, size, life, maxLife, gravity, grow; int kind; bool additive; }; // kind 0 weich, 1 Rauch, 2 Streifen

struct Scene {
    vec3 camPos, camFwd{0, 0, -1}, camUp{0, 1, 0};
    float fov = 75, time = 0;
    float day = 0; vec3 sunDir{-.42f, .62f, .55f}; // 0 Nacht, 1 bedeckter Tag
    float dawn = 0, lightning = 0, fog = .03f, exposure = 1;
    vec3 flashPos, flashDir{0, 0, -1}; float flash = 0;
    vec3 beamPos; float beamAngle = 0, beam = 0;
    vec4 atmo; vec3 sunCol{1.55f, 1.46f, 1.30f}, skyAmb{.52f, .56f, .60f}; float hurt = 0, stun = 0, desat = 0, fade = 0;
    bool rain = true; float viewDist = 260, detail = 1; // Sichtweite, Grenze fuer kleine Objekte
    std::vector<PointLight> lights;
    std::vector<DrawItem> items;
    std::vector<PropDraw> props;
    const std::vector<PropDraw>* staticProps = nullptr;
    std::vector<vec4> skins; // SKIN_STRIDE je Figur
    std::vector<std::pair<vec3, vec3>> rooms; // Innenraeume: kein Himmelslicht, kein Regen
    std::vector<SkinBatch> batches;
    const std::vector<Particle>* particles = nullptr;
};

class Ui;
class Renderer {
public:
    void init();
    void resize(int w, int h, float scale);
    GpuMesh upload(const MeshData<Vertex>& m);
    void setWorld(const MeshData<Vertex>& m);
    void render(const Scene& s);
    void present(Ui& ui, bool toScreen); static void direct(Ui& ui, int w, int h); // direct: nur die Oberflaeche ins Fenster (Ladebildschirm)
    void readPixels(std::vector<unsigned char>& rgb);
    int width() const { return outW_; }
    int height() const { return outH_; }
    bool profile = false; std::string gpu; std::string timings(); // Millisekunden je Abschnitt des letzten Bildes
private:
    void mark(const char* n); std::vector<std::pair<std::string, GLuint>> marks_; std::vector<GLuint> pool_; size_t used_ = 0;
    GLuint program(const char* name, const char* vs, const char* fs);
    GLint loc(GLuint p, const char* n);
    void use(GLuint p);
    void fullscreen(GLuint p, GLuint fbo, int w, int h, std::initializer_list<GLuint> tex);
    void geometry(const Scene& s, const mat4& vp, bool shadow, vec3 center, float radius);
    GLuint target(GLenum fmt, int w, int h, bool linear = true);
    GLuint framebuffer(std::initializer_list<GLuint> col, GLuint depth);
    std::unordered_map<uint64_t, GLint> locs_;
    GLuint pStatic_, pSkin_, pProp_, pPropD_, pStaticD_, pSkinD_, pSsao_, pBlur_, pLight_, pFog_, pComp_, pRain_, pPart_, pDown_, pUp_, pTone_, pFxaa_;
    GLuint arrD_ = 0, arrN_ = 0, arrM_ = 0, flat_ = 0, white_ = 0;
    GLuint ubo_ = 0, ssbo_ = 0, emptyVao_ = 0, partVao_ = 0, partVbo_ = 0;
    GLuint moonTex_ = 0, moonFbo_ = 0, flashTex_ = 0, flashFbo_ = 0;
    std::vector<GLuint> tex_, fbo_;
    GLuint tA_, tN_, tE_, tD_, fG_, tAO_, fAO_, tAO2_, fAO2_, tHdr_, fHdr_, tFog_, fFog_, tFog2_, fFog2_, tComp_, fComp_, tLdr_, fLdr_, tOut_, fOut_;
    static constexpr int BLOOM = 6;
    GLuint tB_[BLOOM], fB_[BLOOM]; int bw_[BLOOM], bh_[BLOOM];
    int w_ = 0, h_ = 0, outW_ = 0, outH_ = 0; unsigned frame_ = 0; float coneTan_ = 1, coneK_ = 1.4f;
    GpuMesh world_; struct Chunk { uint32_t first; GLsizei count; vec3 lo, hi; }; std::vector<Chunk> chunks_;
};

// Einfache 2D-Oberflaeche: Rechtecke und Text (Schriftatlas ueber GDI)
class Ui {
public:
    void init();
    void begin(int w, int h) { v_.clear(); cut_.clear(); img_ = 0; clip_ = {}; w_ = w; h_ = h; }
    void rect(float x, float y, float w, float h, vec4 c) { quad(x, y, w, h, c, c); }
    void quad(float x, float y, float w, float h, vec4 top, vec4 bottom);
    void grad(float x, float y, float w, float h, vec4 l, vec4 r); // Verlauf von links nach rechts
    void line(vec2 a, vec2 b, float width, vec4 c);
    // Flaechen mit runden Ecken, Rahmen, weicher Schatten, Kreisbogen und Bilder. Alle Kanten sind geglaettet
    void round(float x, float y, float w, float h, float r, vec4 top, vec4 bottom) { shape(x, y, w, h, {w / 2, h / 2, r, 0}, 1, top, bottom); }
    void round(float x, float y, float w, float h, float r, vec4 c) { round(x, y, w, h, r, c, c); }
    void border(float x, float y, float w, float h, float r, float t, vec4 c) { shape(x, y, w, h, {w / 2, h / 2, r, t}, 1, c, c); }
    void shadow(float x, float y, float w, float h, float r, float soft, vec4 c) { shape(x, y, w, h, {w / 2, h / 2, r, -soft}, soft + 1, c, c); }
    void disc(vec2 c, float r, vec4 col) { round(c.x - r, c.y - r, 2 * r, 2 * r, r, col); }
    void ring(vec2 c, float r, float t, vec4 col) { border(c.x - r, c.y - r, 2 * r, 2 * r, r, t, col); }
    void arc(vec2 c, float r, float t, float a0, float a1, vec4 col); // Winkel im Uhrzeigersinn, 0 = oben
    void poly(vec2 a, vec2 b, vec2 c, vec2 d, vec4 col) { push(a, b, c, d, {-1, -1}, {-1, -1}, col, col); }
    void image(GLuint tex, float x, float y, float w, float h, float r, vec4 tint, float zoom = 1, float aspect = 16 / 9.f); // Ausschnitt fuellt die Flaeche
    void clip(vec2 c, float r) { clip_ = {c.x, c.y, r}; } // r = 0: aus
    // align: 0 links, .5 mittig, 1 rechts. y = Oberkante
    void text(float x, float y, float size, const std::wstring& s, vec4 c, float align = 0, bool bold = false, float spacing = 0);
    float textWidth(float size, const std::wstring& s, bool bold = false, float spacing = 0) const;
    void flush();
private:
    struct V { vec2 p, u; vec4 c, k; vec2 l; vec3 q; }; void shape(float x, float y, float w, float h, vec4 k, float grow, vec4 top, vec4 bot, vec2 ua = {-1, -1}, vec2 ub = {-1, -1}); std::vector<std::pair<size_t, GLuint>> cut_; GLuint img_ = 0; vec3 clip_;
    struct Glyph { float u0, v0, u1, v1, w, h, adv; };
    void push(vec2 a, vec2 b, vec2 c, vec2 d, vec2 ua, vec2 ub, vec4 top, vec4 bot);
    std::vector<V> v_; Glyph g_[2][256]{};
    GLuint tex_ = 0, vao_ = 0, vbo_ = 0, prog_ = 0; int w_ = 1, h_ = 1;
};
GLuint buildProgram(const char* name, const char* vs, const char* fs);
