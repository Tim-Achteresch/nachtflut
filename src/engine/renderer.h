// Deferred Renderer. Ablauf: Schatten -> G-Buffer -> SSAO -> Licht -> Nebel -> Spiegelung/Mischen -> Partikel -> Bloom -> Tonemap -> FXAA -> UI
#pragma once
#include "gl.h"
#include "mesh.h"
#include <string>
#include <unordered_map>
#include <vector>

struct GpuMesh { GLuint vao = 0; GLsizei count = 0; };
struct PointLight { vec3 pos; float radius; vec3 color; };
struct DrawItem { const GpuMesh* mesh; mat4 model; float glow = 0; bool shadow = true; };
struct SkinInstance { // muss zu SKIN_VS passen: 13 Knochen a 3 Zeilen + Zusatzdaten
    vec4 rows[39]; vec4 info;
};
struct SkinBatch { const GpuMesh* mesh; const GpuMesh* shadowMesh; int first, count; };
struct Particle { vec3 pos, vel, color; float alpha, size, life, maxLife, gravity, grow; int kind; bool additive; }; // kind 0 weich, 1 Rauch, 2 Streifen

struct Scene {
    vec3 camPos, camFwd{0, 0, -1}, camUp{0, 1, 0};
    float fov = 75, time = 0;
    float dawn = 0, lightning = 0, fog = .03f, exposure = 1;
    vec3 flashPos, flashDir{0, 0, -1}; float flash = 0;
    vec3 beamPos; float beamAngle = 0, beam = 0;
    float hurt = 0, stun = 0, desat = 0, fade = 0;
    bool rain = true;
    std::vector<PointLight> lights;
    std::vector<DrawItem> items;
    std::vector<SkinInstance> skins;
    std::vector<SkinBatch> batches;
    const std::vector<Particle>* particles = nullptr;
};

class Ui;
class Renderer {
public:
    void init();
    void resize(int w, int h, float scale);
    GpuMesh upload(const MeshData<Vertex>& m);
    GpuMesh upload(const MeshData<SkinVertex>& m);
    void setWorld(const MeshData<Vertex>& m) { world_ = upload(m); }
    void render(const Scene& s);
    void present(Ui& ui, bool toScreen);
    void readPixels(std::vector<unsigned char>& rgb);
    int width() const { return outW_; }
    int height() const { return outH_; }
    std::string gpu;
private:
    GLuint program(const char* name, const char* vs, const char* fs);
    GLint loc(GLuint p, const char* n);
    void use(GLuint p);
    void fullscreen(GLuint p, GLuint fbo, int w, int h, std::initializer_list<GLuint> tex);
    void geometry(const Scene& s, const mat4& vp, bool shadow, vec3 center, float radius);
    GLuint target(GLenum fmt, int w, int h, bool linear = true);
    GLuint framebuffer(std::initializer_list<GLuint> col, GLuint depth);
    std::unordered_map<uint64_t, GLint> locs_;
    GLuint pStatic_, pSkin_, pStaticD_, pSkinD_, pSsao_, pBlur_, pLight_, pFog_, pComp_, pRain_, pPart_, pDown_, pUp_, pTone_, pFxaa_;
    GLuint ubo_ = 0, ssbo_ = 0, emptyVao_ = 0, partVao_ = 0, partVbo_ = 0;
    GLuint moonTex_ = 0, moonFbo_ = 0, flashTex_ = 0, flashFbo_ = 0;
    std::vector<GLuint> tex_, fbo_;
    GLuint tA_, tN_, tE_, tD_, fG_, tAO_, fAO_, tAO2_, fAO2_, tHdr_, fHdr_, tFog_, fFog_, tFog2_, fFog2_, tComp_, fComp_, tLdr_, fLdr_, tOut_, fOut_;
    static constexpr int BLOOM = 6;
    GLuint tB_[BLOOM], fB_[BLOOM]; int bw_[BLOOM], bh_[BLOOM];
    int w_ = 0, h_ = 0, outW_ = 0, outH_ = 0; unsigned frame_ = 0;
    GpuMesh world_;
};

// Einfache 2D-Oberflaeche: Rechtecke und Text (Schriftatlas ueber GDI)
class Ui {
public:
    void init();
    void begin(int w, int h) { v_.clear(); w_ = w; h_ = h; }
    void rect(float x, float y, float w, float h, vec4 c) { quad(x, y, w, h, c, c); }
    void quad(float x, float y, float w, float h, vec4 top, vec4 bottom);
    void line(vec2 a, vec2 b, float width, vec4 c);
    // align: 0 links, .5 mittig, 1 rechts. y = Oberkante
    void text(float x, float y, float size, const std::wstring& s, vec4 c, float align = 0, bool bold = false, float spacing = 0);
    float textWidth(float size, const std::wstring& s, bool bold = false, float spacing = 0) const;
    void flush();
private:
    struct V { vec2 p, u; vec4 c; };
    struct Glyph { float u0, v0, u1, v1, w, h, adv; };
    void push(vec2 a, vec2 b, vec2 c, vec2 d, vec2 ua, vec2 ub, vec4 top, vec4 bot);
    std::vector<V> v_; Glyph g_[2][256]{};
    GLuint tex_ = 0, vao_ = 0, vbo_ = 0, prog_ = 0; int w_ = 1, h_ = 1;
};
GLuint buildProgram(const char* name, const char* vs, const char* fs);
