#include "renderer.h"
#include "platform.h"
#include "shaders.h"
#include <cstring>
#include <cstdio>

namespace {
struct FrameUbo {
    mat4 view, proj, viewProj, invViewProj, moonVP, flashVP;
    vec4 camPos, moonDir, moonCol, ambCol, flashPos, flashDir, screen, misc, beamPos, post, atmo, roomLo[12], roomHi[12], lightPos[40], lightCol[40];
};
constexpr int MOON = 3072, FLASH = 1536;
}

GLuint buildProgram(const char* name, const char* vs, const char* fs) {
    auto comp = [&](GLenum t, const char* src) {
        GLuint s = glCreateShader(t); const char* parts[2] = {glsl::COMMON, src}; glShaderSource(s, 2, parts, nullptr); glCompileShader(s);
        GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) { char l[4096]; glGetShaderInfoLog(s, sizeof l, nullptr, l); fatal(std::string("Shader ") + name + (t == GL_VERTEX_SHADER ? " VS: " : " FS: ") + l); }
        return s;
    };
    GLuint a = comp(GL_VERTEX_SHADER, vs), b = comp(GL_FRAGMENT_SHADER, fs), p = glCreateProgram();
    glAttachShader(p, a); glAttachShader(p, b); glLinkProgram(p); glDeleteShader(a); glDeleteShader(b);
    GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { char l[4096]; glGetProgramInfoLog(p, sizeof l, nullptr, l); fatal(std::string("Link ") + name + ": " + l); }
    return p;
}
GLuint Renderer::program(const char* n, const char* v, const char* f) { return buildProgram(n, v, f); }
GLint Renderer::loc(GLuint p, const char* n) {
    uint64_t k = 1469598103934665603ull ^ p; for (const char* c = n; *c; c++) k = (k ^ (unsigned char)*c) * 1099511628211ull;
    auto it = locs_.find(k); if (it != locs_.end()) return it->second;
    return locs_[k] = glGetUniformLocation(p, n);
}
void Renderer::use(GLuint p) { glUseProgram(p); }

void Renderer::init() {
    gpu = (const char*)glGetString(GL_RENDERER);
    logLine("GPU: " + gpu + ", OpenGL " + (const char*)glGetString(GL_VERSION));
    glEnable(GL_DEBUG_OUTPUT);
    glDebugMessageCallback([](GLenum, GLenum type, GLuint, GLenum sev, GLsizei, const GLchar* m, const void*) {
        static int n = 0; if ((type == GL_DEBUG_TYPE_ERROR || sev == GL_DEBUG_SEVERITY_HIGH) && n++ < 30) logLine(std::string("GL: ") + m); }, nullptr);
    using namespace glsl;
    pStatic_ = program("static", STATIC_VS, GBUF_FS); pSkin_ = program("char", CHAR_VS, CHAR_FS); pProp_ = program("prop", PROP_VS, PROP_FS); pPropD_ = program("propDepth", PROP_VS, PROPDEPTH_FS);
    pStaticD_ = program("staticDepth", STATIC_VS, DEPTH_FS); pSkinD_ = program("charDepth", CHAR_VS, DEPTH_FS);
    pSsao_ = program("ssao", FULL_VS, SSAO_FS); pBlur_ = program("blur", FULL_VS, BLUR_FS); pLight_ = program("light", FULL_VS, LIGHT_FS);
    pFog_ = program("fog", FULL_VS, FOG_FS); pComp_ = program("comp", FULL_VS, COMP_FS); pRain_ = program("rain", RAIN_VS, RAIN_FS);
    pPart_ = program("particles", PART_VS, PART_FS); pDown_ = program("down", FULL_VS, DOWN_FS); pUp_ = program("up", FULL_VS, UP_FS);
    pTone_ = program("tone", FULL_VS, TONE_FS); pFxaa_ = program("fxaa", FULL_VS, FXAA_FS);
    { // Oberflaechen als Texturfelder; Reihenfolge wie LAYER im Shader
        const char* T[31] = {"worn_asphalt", "worn_corrugated_iron", "concrete_wall_006", "red_bricks_04", "weathered_planks", "rusty_metal_02", "damaged_plaster", "decrepit_wallpaper", "wood_floor_worn", "weathered_plank_siding", "grey_roof_tiles", "green_metal_rust", "brown_mud_leaves_01", "worn_plaster_wall", "wood_peeling_paint_weathered", "damaged_concrete_floor",
            "asphalt_02", "brick_pavement_02", "concrete_pavement", "yellow_bricks", "rectangular_facade_tiles", "concrete_panels", "large_grey_tiles", "dirty_carpet", "floor_tiles_06", "painted_plaster_wall", "metal_plate", "hangar_concrete_floor", "laminate_floor_02", "white_bricks", "grey_plaster_02"};
        auto arr = [&](const char* k, bool c) { std::vector<std::string> f; for (auto n : T) f.push_back(assetPath(std::string("tex\\") + n + "_" + k + ".jpg")); return loadTextureArray(f, c, 2048); };
        arrD_ = arr("diff", true); arrN_ = arr("nor", false); arrM_ = arr("arm", false);
        auto one = [](uint8_t r, uint8_t g, uint8_t b) { GLuint t; uint8_t p[4] = {r, g, b, 255}; glCreateTextures(GL_TEXTURE_2D, 1, &t); glTextureStorage2D(t, 1, GL_RGBA8, 1, 1); glTextureSubImage2D(t, 0, 0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p); return t; };
        flat_ = one(128, 128, 255); white_ = one(255, 255, 255);
    }
    glCreateBuffers(1, &ubo_); glCreateBuffers(1, &ssbo_); glCreateVertexArrays(1, &emptyVao_);
    auto shadow = [&](int size, GLuint& t, GLuint& f) {
        glCreateTextures(GL_TEXTURE_2D, 1, &t); glTextureStorage2D(t, 1, GL_DEPTH_COMPONENT32F, size, size);
        glTextureParameteri(t, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTextureParameteri(t, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTextureParameteri(t, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER); glTextureParameteri(t, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        float one[4] = {1, 1, 1, 1}; glTextureParameterfv(t, GL_TEXTURE_BORDER_COLOR, one);
        glTextureParameteri(t, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTextureParameteri(t, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        glCreateFramebuffers(1, &f); glNamedFramebufferTexture(f, GL_DEPTH_ATTACHMENT, t, 0); glNamedFramebufferDrawBuffers(f, 0, nullptr);
    };
    shadow(MOON, moonTex_, moonFbo_); shadow(FLASH, flashTex_, flashFbo_);
    glCreateBuffers(1, &partVbo_); glCreateVertexArrays(1, &partVao_); glVertexArrayVertexBuffer(partVao_, 0, partVbo_, 0, 40);
    const int n[3] = {3, 4, 3}, o[3] = {0, 12, 28};
    for (int i = 0; i < 3; i++) { glEnableVertexArrayAttrib(partVao_, i); glVertexArrayAttribFormat(partVao_, i, n[i], GL_FLOAT, GL_FALSE, o[i]); glVertexArrayAttribBinding(partVao_, i, 0); }
}

template <class V> static GpuMesh uploadBase(const MeshData<V>& m) {
    GpuMesh g; GLuint b[2]; glCreateBuffers(2, b); glNamedBufferData(b[0], m.v.size() * sizeof(V), m.v.data(), GL_STATIC_DRAW); glNamedBufferData(b[1], m.i.size() * 4, m.i.data(), GL_STATIC_DRAW);
    glCreateVertexArrays(1, &g.vao); glVertexArrayVertexBuffer(g.vao, 0, b[0], 0, sizeof(V)); glVertexArrayElementBuffer(g.vao, b[1]); g.count = (GLsizei)m.i.size();
    const int n[4] = {3, 3, 3, 1}, o[4] = {0, 12, 24, 36};
    for (int i = 0; i < 4; i++) { glEnableVertexArrayAttrib(g.vao, i); glVertexArrayAttribFormat(g.vao, i, n[i], GL_FLOAT, GL_FALSE, o[i]); glVertexArrayAttribBinding(g.vao, i, 0); }
    return g;
}
GpuMesh Renderer::upload(const MeshData<Vertex>& m) { return uploadBase(m); }
void Renderer::setWorld(const MeshData<Vertex>& m) { // Dreiecke nach 24-m-Kacheln ordnen
    constexpr int N = 64; constexpr float S = 24, O = -N * S / 2; std::vector<std::vector<uint32_t>> c(N * N); std::vector<uint32_t> far; MeshData<Vertex> d; d.v = m.v; chunks_.clear();
    for (size_t i = 0; i + 2 < m.i.size(); i += 3) { vec3 a = m.v[m.i[i]].p, b = m.v[m.i[i + 1]].p, e = m.v[m.i[i + 2]].p, q = (a + b + e) / 3.f; auto& t = c[(int)clampf((q.z - O) / S, 0, N - 1) * N + (int)clampf((q.x - O) / S, 0, N - 1)]; t.insert(t.end(), {m.i[i], m.i[i + 1], m.i[i + 2]}); }
    for (auto& t : c) if (!t.empty()) { Chunk k; k.first = (uint32_t)d.i.size(); k.count = (GLsizei)t.size(); k.lo = {1e9f, 1e9f, 1e9f}; k.hi = {-1e9f, -1e9f, -1e9f}; for (auto i : t) { k.lo = vmin(k.lo, m.v[i].p); k.hi = vmax(k.hi, m.v[i].p); } d.i.insert(d.i.end(), t.begin(), t.end()); chunks_.push_back(k); }
    world_ = uploadBase(d);
}
static bool boxVisible(const mat4& vp, vec3 lo, vec3 hi, bool depth) { // Kasten gegen die Ebenen des Sichtkoerpers
    const float* m = vp.m; for (int k = 0; k < (depth ? 6 : 4); k++) { int ax = k / 2; float s = k & 1 ? -1.f : 1.f; vec3 n(m[3] + s * m[ax], m[7] + s * m[4 + ax], m[11] + s * m[8 + ax]); float d = m[15] + s * m[12 + ax]; vec3 p(n.x > 0 ? hi.x : lo.x, n.y > 0 ? hi.y : lo.y, n.z > 0 ? hi.z : lo.z); if (dot(n, p) + d < 0) return false; } return true;
}

GLuint Renderer::target(GLenum fmt, int w, int h, bool linear) {
    GLuint t; glCreateTextures(GL_TEXTURE_2D, 1, &t); glTextureStorage2D(t, 1, fmt, w, h); GLint f = linear ? GL_LINEAR : GL_NEAREST;
    glTextureParameteri(t, GL_TEXTURE_MIN_FILTER, f); glTextureParameteri(t, GL_TEXTURE_MAG_FILTER, f);
    glTextureParameteri(t, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTextureParameteri(t, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    tex_.push_back(t); return t;
}
GLuint Renderer::framebuffer(std::initializer_list<GLuint> col, GLuint depth) {
    GLuint f; glCreateFramebuffers(1, &f); GLenum b[4]; int n = 0;
    for (GLuint t : col) { b[n] = GL_COLOR_ATTACHMENT0 + n; glNamedFramebufferTexture(f, b[n], t, 0); n++; }
    if (depth) glNamedFramebufferTexture(f, GL_DEPTH_ATTACHMENT, depth, 0);
    glNamedFramebufferDrawBuffers(f, n, b);
    if (glCheckNamedFramebufferStatus(f, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) fatal("Framebuffer unvollstaendig");
    fbo_.push_back(f); return f;
}
void Renderer::resize(int ow, int oh, float sc) {
    int w = std::max(64, int(ow * sc)), h = std::max(64, int(oh * sc));
    if (w == w_ && h == h_ && ow == outW_ && oh == outH_) return;
    w_ = w; h_ = h; outW_ = ow; outH_ = oh;
    if (!tex_.empty()) { glDeleteFramebuffers((GLsizei)fbo_.size(), fbo_.data()); glDeleteTextures((GLsizei)tex_.size(), tex_.data()); tex_.clear(); fbo_.clear(); }
    tA_ = target(GL_RGBA8, w, h, false); tN_ = target(GL_RGBA16F, w, h, false); tE_ = target(GL_R11F_G11F_B10F, w, h, false); tD_ = target(GL_DEPTH_COMPONENT32F, w, h, false);
    fG_ = framebuffer({tA_, tN_, tE_}, tD_);
    int hw = w / 2, hh = h / 2;
    tAO_ = target(GL_R8, hw, hh); fAO_ = framebuffer({tAO_}, 0); tAO2_ = target(GL_R8, hw, hh); fAO2_ = framebuffer({tAO2_}, 0);
    tHdr_ = target(GL_RGBA16F, w, h); fHdr_ = framebuffer({tHdr_}, 0);
    tFog_ = target(GL_RGBA16F, hw, hh); fFog_ = framebuffer({tFog_}, 0); tFog2_ = target(GL_RGBA16F, hw, hh); fFog2_ = framebuffer({tFog2_}, 0);
    tComp_ = target(GL_RGBA16F, w, h); fComp_ = framebuffer({tComp_}, tD_);
    for (int i = 0; i < BLOOM; i++) { bw_[i] = std::max(2, w >> (i + 1)); bh_[i] = std::max(2, h >> (i + 1)); tB_[i] = target(GL_R11F_G11F_B10F, bw_[i], bh_[i]); fB_[i] = framebuffer({tB_[i]}, 0); }
    tLdr_ = target(GL_RGBA8, w, h); fLdr_ = framebuffer({tLdr_}, 0); tOut_ = target(GL_RGBA8, ow, oh); fOut_ = framebuffer({tOut_}, 0);
}
void Renderer::fullscreen(GLuint p, GLuint fbo, int w, int h, std::initializer_list<GLuint> tex) {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, w, h); use(p); GLuint u = 0; for (GLuint t : tex) glBindTextureUnit(u++, t);
    glBindVertexArray(emptyVao_); glDrawArrays(GL_TRIANGLES, 0, 3);
}
void Renderer::geometry(const Scene& s, const mat4& vp, bool shadow, vec3 center, float radius) {
    GLuint p = shadow ? pStaticD_ : pStatic_; use(p); mat4 id;
    glUniformMatrix4fv(loc(p, "uVP"), 1, GL_FALSE, vp.m); glUniformMatrix4fv(loc(p, "uModel"), 1, GL_FALSE, id.m); glUniform1f(loc(p, "uGlow"), 0);
    if (!shadow) glUniform1f(loc(p, "uWorldPat"), 1);
    glBindVertexArray(world_.vao); { static std::vector<GLsizei> n; static std::vector<const void*> o; n.clear(); o.clear(); for (auto& c : chunks_) { if (!boxVisible(vp, c.lo, c.hi, !shadow)) continue; if (!shadow) { vec3 q = vmax(vmax(c.lo - s.camPos, s.camPos - c.hi), vec3()); if (length(q) > s.viewDist && c.hi.y - s.camPos.y < length(q) * .12f) continue; } if (!n.empty() && (uintptr_t)o.back() + n.back() * 4ull == c.first * 4ull) n.back() += c.count; else { n.push_back(c.count); o.push_back((const void*)(uintptr_t)(c.first * 4ull)); } } if (!n.empty()) glMultiDrawElements(GL_TRIANGLES, n.data(), GL_UNSIGNED_INT, o.data(), (GLsizei)n.size()); }
    if (!shadow) glUniform1f(loc(p, "uWorldPat"), 0);
    for (auto& it : s.items) {
        if (shadow && (!it.shadow || length(it.model.point({}) - center) > radius)) continue;
        glUniformMatrix4fv(loc(p, "uModel"), 1, GL_FALSE, it.model.m); glUniform1f(loc(p, "uGlow"), it.glow);
        glBindVertexArray(it.mesh->vao); glDrawElements(GL_TRIANGLES, it.mesh->count, GL_UNSIGNED_INT, nullptr);
    }
    // Modelle mit Texturen
    p = shadow ? pPropD_ : pProp_; use(p); glUniformMatrix4fv(loc(p, "uVP"), 1, GL_FALSE, vp.m); const GLint lm = loc(p, "uModel"), lt = loc(p, "uTint"), lp = loc(p, "uMat"); bool cull = true;
    auto prop = [&](const PropDraw& d) {
        vec3 c = d.m.point((d.model->lo + d.model->hi) * .5f); float r = length(d.model->hi - d.model->lo) * .5f * d.scale;
        if (shadow) { if (!d.shadow || r < .28f || length(c - center) > radius + r) return; } else { vec3 v = c - s.camPos; float z = dot(v, s.camFwd); if (z < -r) return; float side = sqrtf(std::max(0.f, dot(v, v) - z * z)); if (side > z * coneTan_ + r * coneK_) return; if (r / std::max(z, .1f) < .0045f * s.detail) return; }
        glUniformMatrix4fv(lm, 1, GL_FALSE, d.m.m); if (!shadow) glUniform3f(lt, d.tint.x, d.tint.y, d.tint.z);
        for (auto& q : d.model->parts) { if (!shadow || q.mat.alpha) glBindTextureUnit(0, q.mat.diff ? q.mat.diff : white_); if (!shadow) { glBindTextureUnit(1, q.mat.nor ? q.mat.nor : flat_); glBindTextureUnit(2, q.mat.arm ? q.mat.arm : white_); } glUniform4f(lp, q.mat.metal, q.mat.rough, q.mat.alpha, q.mat.arm ? 1.f : 0.f); if (cull == q.mat.alpha) { cull = !cull; if (cull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE); } glBindVertexArray(q.mesh.vao); glDrawElements(GL_TRIANGLES, q.mesh.count, GL_UNSIGNED_INT, nullptr); }
    };
    if (s.staticProps) for (auto& d : *s.staticProps) prop(d); for (auto& d : s.props) prop(d); if (!cull) glEnable(GL_CULL_FACE);
    if (s.batches.empty()) return;
    p = shadow ? pSkinD_ : pSkin_; use(p); glUniformMatrix4fv(loc(p, "uVP"), 1, GL_FALSE, vp.m); glDisable(GL_CULL_FACE);
    for (auto& b : s.batches) { if (shadow ? !b.shadow : !b.view) continue; glUniform1i(loc(p, "uBase"), b.first); glUniform1f(loc(p, "uPuff"), b.kind == 2 ? .0045f : 0); if (!shadow) { glUniform1i(loc(p, "uKind"), b.kind); glUniform3f(loc(p, "uMouth"), b.mouth.x, b.mouth.y, b.mouth.z); glUniform3f(loc(p, "uEye"), b.eye.x, b.eye.y, b.eye.z); glBindTextureUnit(0, b.diff ? b.diff : white_); glBindTextureUnit(1, b.nor ? b.nor : flat_); } glBindVertexArray(b.mesh->vao); glDrawElementsInstanced(GL_TRIANGLES, b.mesh->count, GL_UNSIGNED_INT, nullptr, b.count); }
    glEnable(GL_CULL_FACE);
}

void Renderer::mark(const char* n) { if (!profile) return; if (used_ == pool_.size()) { GLuint q; glCreateQueries(GL_TIMESTAMP, 1, &q); pool_.push_back(q); } glQueryCounter(pool_[used_], GL_TIMESTAMP); marks_.push_back({n, pool_[used_++]}); }
std::string Renderer::timings() { std::string r; GLuint64 p = 0; for (auto& m : marks_) { GLuint64 t; glGetQueryObjectui64v(m.second, GL_QUERY_RESULT, &t); if (p) { char b[64]; snprintf(b, sizeof b, "%s %.2f  ", m.first.c_str(), (t - p) / 1e6); r += b; } p = t; } return r; }
void Renderer::render(const Scene& s) {
    frame_++; marks_.clear(); used_ = 0; mark("start");
    FrameUbo f{}; float asp = float(w_) / h_;
    f.view = lookAt(s.camPos, s.camPos + s.camFwd, s.camUp); f.proj = perspective(2 * atanf(tanf(rad(s.fov) / 2) * 9 / 16), asp, .05f, 600); // fov = horizontal bei 16:9
    f.viewProj = f.proj * f.view; f.invViewProj = inverse(f.viewProj);
    vec3 md = normalize(s.sunDir); { float th = tanf(rad(s.fov) / 2), tv = th * 9 / 16; coneTan_ = sqrtf(th * th + tv * tv); coneK_ = sqrtf(1 + coneTan_ * coneTan_); }
    float R = 48; vec3 c = s.camPos + vec3(s.camFwd.x, 0, s.camFwd.z) * 22; // Ausschnitt an Schattentexel einrasten, sonst flimmern die Kanten
    mat4 lv = lookAt(md, vec3(), {0, 1, 0}); vec3 lc = lv.point(c); float tx = 2 * R / MOON; lc.x = floorf(lc.x / tx) * tx; lc.y = floorf(lc.y / tx) * tx;
    f.moonVP = ortho(lc.x - R, lc.x + R, lc.y - R, lc.y + R, -lc.z - 90, -lc.z + 90) * lv;
    vec3 fu = fabsf(s.flashDir.y) > .95f ? vec3(1, 0, 0) : vec3(0, 1, 0);
    f.flashVP = perspective(rad(64), 1, .12f, 60) * lookAt(s.flashPos, s.flashPos + s.flashDir, fu);
    f.camPos = vec4(s.camPos, s.time); f.moonDir = vec4(md, s.dawn);
    f.moonCol = vec4(mix(mix(vec3(.34f, .44f, .58f), vec3(.95f, .62f, .40f), s.dawn), s.sunCol, s.day), s.lightning);
    f.ambCol = vec4(mix(mix(vec3(.050f, .066f, .086f), vec3(.21f, .19f, .19f), s.dawn), s.skyAmb, s.day) + vec3(.10f, .125f, .16f) * s.lightning, s.fog);
    f.flashPos = vec4(s.flashPos, s.flash); f.flashDir = vec4(s.flashDir, 0); f.screen = vec4((float)w_, (float)h_, 1.f / w_, 1.f / h_);
    int nl = std::min<int>(40, (int)s.lights.size()); f.misc = vec4((float)nl, s.beamAngle, s.hurt, float(frame_ % 64));
    f.beamPos = vec4(s.beamPos, s.beam); f.post = vec4(s.fade, s.stun, s.desat, s.day); f.atmo = s.atmo; for (int i = 0; i < 12; i++) { bool on = i < (int)s.rooms.size(); f.roomLo[i] = on ? vec4(s.rooms[i].first, 1) : vec4(1e6f, 1e6f, 1e6f, 0); f.roomHi[i] = on ? vec4(s.rooms[i].second, 1) : vec4(-1e6f, -1e6f, -1e6f, 0); }
    for (int i = 0; i < nl; i++) { f.lightPos[i] = vec4(s.lights[i].pos, s.lights[i].radius); f.lightCol[i] = vec4(s.lights[i].color, 0); }
    glNamedBufferData(ubo_, sizeof f, &f, GL_STREAM_DRAW); glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo_);
    if (!s.skins.empty()) glNamedBufferData(ssbo_, s.skins.size() * sizeof(vec4), s.skins.data(), GL_STREAM_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, ssbo_);

    glBindTextureUnit(8, arrD_); glBindTextureUnit(9, arrN_); glBindTextureUnit(10, arrM_);
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDepthFunc(GL_LEQUAL); glEnable(GL_CULL_FACE); glCullFace(GL_BACK); glDisable(GL_BLEND);
    float one = 1; glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.6f, 3);
    glBindFramebuffer(GL_FRAMEBUFFER, moonFbo_); glViewport(0, 0, MOON, MOON); glClearBufferfv(GL_DEPTH, 0, &one); glEnable(GL_DEPTH_CLAMP); geometry(s, f.moonVP, true, c, 60); glDisable(GL_DEPTH_CLAMP); mark("Mondschatten");
    glBindFramebuffer(GL_FRAMEBUFFER, flashFbo_); glViewport(0, 0, FLASH, FLASH); glClearBufferfv(GL_DEPTH, 0, &one); if (s.flash > 0) geometry(s, f.flashVP, true, s.flashPos, 45);
    glDisable(GL_POLYGON_OFFSET_FILL); mark("Lampenschatten");

    glBindFramebuffer(GL_FRAMEBUFFER, fG_); glViewport(0, 0, w_, h_); float zero[4]{}; for (int i = 0; i < 3; i++) glClearBufferfv(GL_COLOR, i, zero); glClearBufferfv(GL_DEPTH, 0, &one);
    geometry(s, f.viewProj, false, {}, 0);
    glDisable(GL_CULL_FACE); glDisable(GL_DEPTH_TEST); glDepthMask(GL_FALSE); mark("Geometrie");

    fullscreen(pSsao_, fAO_, w_ / 2, h_ / 2, {tN_, tD_}); fullscreen(pBlur_, fAO2_, w_ / 2, h_ / 2, {tAO_, tD_});
    mark("SSAO"); fullscreen(pLight_, fHdr_, w_, h_, {tA_, tN_, tE_, tD_, tAO2_, moonTex_, flashTex_});
    mark("Licht"); fullscreen(pFog_, fFog_, w_ / 2, h_ / 2, {tD_, moonTex_, flashTex_}); fullscreen(pBlur_, fFog2_, w_ / 2, h_ / 2, {tFog_, tD_});
    mark("Nebel"); fullscreen(pComp_, fComp_, w_, h_, {tHdr_, tN_, tD_, tFog2_, tA_});

    mark("Spiegelung"); glEnable(GL_DEPTH_TEST); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    if (s.rain) { use(pRain_); glBindVertexArray(emptyVao_); glDrawArrays(GL_TRIANGLES, 0, 6 * 9000); }
    if (s.particles && !s.particles->empty()) {
        struct PV { vec3 p; vec4 c; vec3 u; }; static std::vector<PV> pv; pv.clear();
        vec3 r = normalize(cross(s.camFwd, s.camUp)), u = cross(r, s.camFwd);
        for (auto& q : *s.particles) {
            float t = q.life / q.maxLife, a = q.alpha * std::min(1.f, t * 2), sz = q.size * (1 + q.grow * (1 - t)); vec3 X = r * sz, Y = u * sz;
            if (q.kind == 2) { vec3 v = normalize(q.vel); Y = v * sz; X = normalize(cross(v, q.pos - s.camPos)) * std::min(sz * .08f, .012f); }
            vec4 col(q.color * a, q.additive ? 0 : a); float k = (float)q.kind;
            PV w[4] = {{q.pos - X - Y, col, {0, 0, k}}, {q.pos + X - Y, col, {1, 0, k}}, {q.pos + X + Y, col, {1, 1, k}}, {q.pos - X + Y, col, {0, 1, k}}};
            for (int i : {0, 1, 2, 0, 2, 3}) pv.push_back(w[i]);
        }
        glNamedBufferData(partVbo_, pv.size() * sizeof(PV), pv.data(), GL_STREAM_DRAW); use(pPart_); glBindVertexArray(partVao_); glDrawArrays(GL_TRIANGLES, 0, (GLsizei)pv.size());
    }
    glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND);

    mark("Regen/Partikel"); use(pDown_); glUniform1f(loc(pDown_, "uFirst"), 1); fullscreen(pDown_, fB_[0], bw_[0], bh_[0], {tComp_}); glUniform1f(loc(pDown_, "uFirst"), 0);
    for (int i = 1; i < BLOOM; i++) fullscreen(pDown_, fB_[i], bw_[i], bh_[i], {tB_[i - 1]});
    glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE); for (int i = BLOOM - 1; i > 0; i--) fullscreen(pUp_, fB_[i - 1], bw_[i - 1], bh_[i - 1], {tB_[i]}); glDisable(GL_BLEND);
    use(pTone_); glUniform1f(loc(pTone_, "uExp"), s.exposure); fullscreen(pTone_, fLdr_, w_, h_, {tComp_, tB_[0]});
    fullscreen(pFxaa_, fOut_, outW_, outH_, {tLdr_}); mark("Nachbearbeitung");
}
void Renderer::present(Ui& ui, bool toScreen) {
    glBindFramebuffer(GL_FRAMEBUFFER, fOut_); glViewport(0, 0, outW_, outH_); glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    ui.flush(); glDisable(GL_BLEND);
    if (toScreen) glBlitNamedFramebuffer(fOut_, 0, 0, 0, outW_, outH_, 0, 0, outW_, outH_, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}
void Renderer::direct(Ui& ui, int w, int h) { glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, w, h); glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); const float z[4] = {0, 0, 0, 1}; glClearBufferfv(GL_COLOR, 0, z); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); ui.flush(); glDisable(GL_BLEND); }
void Renderer::readPixels(std::vector<unsigned char>& rgb) {
    rgb.resize((size_t)outW_ * outH_ * 3); glBindFramebuffer(GL_FRAMEBUFFER, fOut_); glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, outW_, outH_, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
}

// ---------------------------------------------------------------- UI
static constexpr int ATLAS = 2048, FONT_PX = 104;
void Ui::init() {
    prog_ = buildProgram("ui", glsl::UI_VS, glsl::UI_FS);
    BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), ATLAS, -ATLAS, 1, 32, BI_RGB}; void* bits = nullptr;
    HDC dc = CreateCompatibleDC(nullptr); HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0); SelectObject(dc, bm);
    SetTextColor(dc, RGB(255, 255, 255)); SetBkMode(dc, TRANSPARENT); int x = 2, y = 2;
    for (int f = 0; f < 2; f++) {
        HFONT font = CreateFontW(-FONT_PX, 0, 0, 0, f ? FW_BOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, f ? L"Bahnschrift SemiCondensed" : L"Bahnschrift");
        SelectObject(dc, font); TEXTMETRICW tm; GetTextMetricsW(dc, &tm);
        for (int c = 32; c < 256; c++) {
            if (c >= 127 && c < 160) continue;
            wchar_t ch = (wchar_t)c; SIZE sz; GetTextExtentPoint32W(dc, &ch, 1, &sz);
            if (x + sz.cx + 8 > ATLAS) { x = 2; y += tm.tmHeight + 2; }
            if (y + tm.tmHeight > ATLAS) break; // bei FONT_PX=104 passt der Zeichensatz
            TextOutW(dc, x + 2, y, &ch, 1); float A = (float)ATLAS;
            g_[f][c] = {(x) / A, y / A, (x + sz.cx + 4) / A, (y + tm.tmHeight) / A, float(sz.cx + 4) / FONT_PX, float(tm.tmHeight) / FONT_PX, float(sz.cx) / FONT_PX}; x += sz.cx + 8;
        }
        SelectObject(dc, GetStockObject(SYSTEM_FONT)); DeleteObject(font);
        x = 2; y += tm.tmHeight + 2;
    }
    GdiFlush(); std::vector<unsigned char> a(ATLAS * ATLAS); for (size_t i = 0; i < a.size(); i++) a[i] = ((unsigned char*)bits)[i * 4 + 1];
    DeleteDC(dc); DeleteObject(bm);
    glCreateTextures(GL_TEXTURE_2D, 1, &tex_); glTextureStorage2D(tex_, 4, GL_R8, ATLAS, ATLAS); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTextureSubImage2D(tex_, 0, 0, 0, ATLAS, ATLAS, GL_RED, GL_UNSIGNED_BYTE, a.data());
    glGenerateTextureMipmap(tex_); glTextureParameteri(tex_, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTextureParameteri(tex_, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glCreateBuffers(1, &vbo_); glCreateVertexArrays(1, &vao_); glVertexArrayVertexBuffer(vao_, 0, vbo_, 0, sizeof(V));
    const int n[6] = {2, 2, 4, 4, 2, 3}, o[6] = {0, 8, 16, 32, 48, 56}; for (int i = 0; i < 6; i++) { glEnableVertexArrayAttrib(vao_, i); glVertexArrayAttribFormat(vao_, i, n[i], GL_FLOAT, GL_FALSE, o[i]); glVertexArrayAttribBinding(vao_, i, 0); }
}
void Ui::push(vec2 a, vec2 b, vec2 c, vec2 d, vec2 ua, vec2 ub, vec4 t, vec4 bo) {
    V q[4] = {{a, ua, t, {}, {}, clip_}, {b, {ub.x, ua.y}, t, {}, {}, clip_}, {c, ub, bo, {}, {}, clip_}, {d, {ua.x, ub.y}, bo, {}, {}, clip_}}; for (int i : {0, 1, 2, 0, 2, 3}) v_.push_back(q[i]);
}
void Ui::shape(float x, float y, float w, float h, vec4 k, float g, vec4 t, vec4 bo, vec2 ua, vec2 ub) {
    if (w <= 0 || h <= 0) return; k.z = std::min(k.z, std::min(k.x, k.y)); const float X[2] = {x - g, x + w + g}, Y[2] = {y - g, y + h + g}, cx = x + w / 2, cy = y + h / 2; const bool im = ua.x >= 0; const float du = im ? (ub.x - ua.x) / w * g : 0, dv = im ? (ub.y - ua.y) / h * g : 0;
    auto V_ = [&](int i, int j) { return V{{X[i], Y[j]}, im ? vec2{std::max(0.f, i ? ub.x + du : ua.x - du), j ? ub.y + dv : ua.y - dv} : vec2{-1, -1}, j ? bo : t, k, {X[i] - cx, Y[j] - cy}, clip_}; }; V q[4] = {V_(0, 0), V_(1, 0), V_(1, 1), V_(0, 1)}; for (int i : {0, 1, 2, 0, 2, 3}) v_.push_back(q[i]);
}
void Ui::arc(vec2 c, float r, float t, float a0, float a1, vec4 col) { int n = std::max(2, (int)(fabsf(a1 - a0) * r / 7)); auto P = [&](float a) { return vec2{c.x + sinf(a) * r, c.y - cosf(a) * r}; }; const float hw = t / 2; for (int i = 0; i < n; i++) { float a = mix(a0, a1, (float)i / n), b = mix(a0, a1, (i + 1.f) / n); vec2 p = P(a), q = P(b), u{sinf(a), -cosf(a)}, v{sinf(b), -cosf(b)}; push({p.x + u.x * hw, p.y + u.y * hw}, {q.x + v.x * hw, q.y + v.y * hw}, {q.x - v.x * hw, q.y - v.y * hw}, {p.x - u.x * hw, p.y - u.y * hw}, {-1, -1}, {-1, -1}, col, col); } }
void Ui::image(GLuint tex, float x, float y, float w, float h, float r, vec4 tint, float zoom, float aspect) {
    if (!tex) { round(x, y, w, h, r, {.05f, .06f, .065f, tint.w}); return; } if (img_ != tex) { cut_.push_back({v_.size(), tex}); img_ = tex; } float su = 1, sv = 1, a = w / h; if (a > aspect) sv = aspect / a; else su = a / aspect; su /= zoom; sv /= zoom; shape(x, y, w, h, {w / 2, h / 2, r, 0}, 1, tint, tint, {.5f - su / 2, .5f - sv / 2}, {.5f + su / 2, .5f + sv / 2});
}
void Ui::quad(float x, float y, float w, float h, vec4 t, vec4 b) { push({x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, {-1, -1}, {-1, -1}, t, b); }
void Ui::grad(float x, float y, float w, float h, vec4 l, vec4 r) { push({x, y + h}, {x, y}, {x + w, y}, {x + w, y + h}, {-1, -1}, {-1, -1}, l, r); }
void Ui::line(vec2 a, vec2 b, float w, vec4 c) {
    float dx = b.x - a.x, dy = b.y - a.y, l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) return; float nx = -dy / l * w * .5f, ny = dx / l * w * .5f;
    const float g = (w * .5f + 1) / (w * .5f), H = l / 2; nx *= g; ny *= g; const float ex = dx / l, ey = dy / l; const vec4 k{H + .5f, w / 2, 0, 0}; a = {a.x - ex, a.y - ey}; b = {b.x + ex, b.y + ey}; const float L = H + 1, h = w / 2 + 1;
    V q[4] = {{{a.x + nx, a.y + ny}, {-1, -1}, c, k, {-L, h}, clip_}, {{b.x + nx, b.y + ny}, {-1, -1}, c, k, {L, h}, clip_}, {{b.x - nx, b.y - ny}, {-1, -1}, c, k, {L, -h}, clip_}, {{a.x - nx, a.y - ny}, {-1, -1}, c, k, {-L, -h}, clip_}}; for (int i : {0, 1, 2, 0, 2, 3}) v_.push_back(q[i]);
}
float Ui::textWidth(float s, const std::wstring& t, bool b, float sp) const { float w = 0; for (wchar_t c : t) w += g_[b][c < 256 ? c : '?'].adv * s + sp; return w - (t.empty() ? 0 : sp); }
void Ui::text(float x, float y, float s, const std::wstring& t, vec4 c, float al, bool b, float sp) {
    x -= textWidth(s, t, b, sp) * al;
    for (wchar_t ch : t) { const Glyph& g = g_[b][ch < 256 ? ch : '?']; float X = x - 2 * s / FONT_PX; push({X, y}, {X + g.w * s, y}, {X + g.w * s, y + g.h * s}, {X, y + g.h * s}, {g.u0, g.v0}, {g.u1, g.v1}, c, c); x += g.adv * s + sp; }
}
void Ui::flush() {
    if (v_.empty()) return; glNamedBufferData(vbo_, v_.size() * sizeof(V), v_.data(), GL_STREAM_DRAW); glUseProgram(prog_); glUniform2f(glGetUniformLocation(prog_, "uSize"), (float)w_, (float)h_);
    glBindTextureUnit(0, tex_); glBindVertexArray(vao_); size_t from = 0; for (size_t i = 0; i <= cut_.size(); i++) { size_t to = i < cut_.size() ? cut_[i].first : v_.size(); if (to > from) glDrawArrays(GL_TRIANGLES, (GLint)from, (GLsizei)(to - from)); if (i < cut_.size()) glBindTextureUnit(1, cut_[i].second); from = to; }
}
