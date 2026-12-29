#include "assets.h"
#include "platform.h"
#include <cguid.h>
#include <wincodec.h>
#include <unordered_map>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

static std::wstring widen(const std::string& s) { int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0); std::wstring w(n ? n - 1 : 0, 0); if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), n); return w; }
static std::string narrow(const std::wstring& s) { int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, nullptr, 0, nullptr, nullptr); std::string r(n ? n - 1 : 0, 0); if (n > 1) WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, r.data(), n, nullptr, nullptr); return r; }

std::string assetPath(const std::string& rel) {
    static std::string base;
    if (base.empty()) {
        wchar_t p[1024]; GetModuleFileNameW(nullptr, p, 1024); std::wstring d = p; d = d.substr(0, d.find_last_of(L'\\'));
        for (auto c : {d + L"\\assets", d + L"\\..\\assets"}) if (GetFileAttributesW((c + L"\\tex").c_str()) != INVALID_FILE_ATTRIBUTES) { base = narrow(c) + "\\"; break; }
        if (base.empty()) fatal("Der Ordner 'assets' fehlt neben Nachtflut.exe.");
    }
    return base + rel;
}
bool decodeImage(const std::string& file, int& w, int& h, std::vector<uint8_t>& px, int force) {
    thread_local IWICImagingFactory* f = nullptr;
    if (!f && FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f)))) return false;
    IWICBitmapDecoder* dec = nullptr; IWICBitmapFrameDecode* fr = nullptr; IWICFormatConverter* cv = nullptr; IWICBitmapScaler* sc = nullptr; bool ok = false; UINT W = 0, H = 0;
    if (SUCCEEDED(f->CreateDecoderFromFilename(widen(file).c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec)) && SUCCEEDED(dec->GetFrame(0, &fr)) && SUCCEEDED(f->CreateFormatConverter(&cv)) && SUCCEEDED(cv->Initialize(fr, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom))) {
        IWICBitmapSource* src = cv; cv->GetSize(&W, &H);
        if (force && (W != (UINT)force || H != (UINT)force) && SUCCEEDED(f->CreateBitmapScaler(&sc)) && SUCCEEDED(sc->Initialize(cv, force, force, WICBitmapInterpolationModeFant))) { src = sc; W = H = force; }
        px.resize((size_t)W * H * 4); ok = SUCCEEDED(src->CopyPixels(nullptr, W * 4, (UINT)px.size(), px.data())); w = (int)W; h = (int)H;
    }
    if (sc) sc->Release(); if (cv) cv->Release(); if (fr) fr->Release(); if (dec) dec->Release(); return ok;
}
// Vorausladen: Arbeiter dekodieren, der Hauptthread holt fertige Bilder ab oder dekodiert Unerledigtes selbst
namespace {
struct Pending { int state = 0, w = 0, h = 0; std::vector<uint8_t> px; }; // 0 offen, 1 in Arbeit, 2 fertig, 3 abgeholt
struct Prefetch { std::mutex m; std::condition_variable cv; std::unordered_map<std::string, Pending> map; std::vector<std::string> order; size_t next = 0; int ready = 0; } gPre;
}
void prefetchImages() {
    std::vector<std::string> l; auto scan = [&](auto&& self, const std::string& rel) -> void { WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(widen(assetPath(rel) + "*").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return; do { std::string n = narrow(fd.cFileName); if (n[0] == '.') continue; if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) self(self, rel + n + (rel.find("models") == 0 && n == "textures" ? "/" : "\\")); else if (n.size() > 4 && (n.substr(n.size() - 4) == ".jpg" || n.substr(n.size() - 4) == ".png")) l.push_back(assetPath(rel + n)); } while (FindNextFileW(h, &fd)); FindClose(h); };
    scan(scan, "tex\\"); scan(scan, "models\\"); scan(scan, "chars\\"); { std::lock_guard g(gPre.m); for (auto& f : l) gPre.map[f]; gPre.order = l; }
    int n = std::clamp((int)std::thread::hardware_concurrency() - 2, 2, 8); for (int i = 0; i < n; i++) std::thread([] { CoInitializeEx(nullptr, COINIT_MULTITHREADED); std::unique_lock g(gPre.m); while (gPre.next < gPre.order.size()) { gPre.cv.wait(g, [] { return gPre.ready < 48; }); if (gPre.next >= gPre.order.size()) break; std::string f = gPre.order[gPre.next++]; Pending& p = gPre.map[f]; if (p.state) continue; p.state = 1; g.unlock(); int w = 0, h = 0; std::vector<uint8_t> px; bool ok = decodeImage(f, w, h, px); g.lock(); p.w = ok ? w : 0; p.h = h; p.px = std::move(px); p.state = 2; gPre.ready++; gPre.cv.notify_all(); } }).detach();
}
static bool fetchImage(const std::string& f, int& w, int& h, std::vector<uint8_t>& px) {
    { std::unique_lock g(gPre.m); auto it = gPre.map.find(f); if (it != gPre.map.end()) { Pending& p = it->second; if (p.state == 0) p.state = 3; else if (p.state != 3) { gPre.cv.wait(g, [&] { return p.state == 2; }); w = p.w; h = p.h; px = std::move(p.px); p.state = 3; gPre.ready--; gPre.cv.notify_all(); return w > 0; } } }
    return decodeImage(f, w, h, px);
}
static int mips(int w, int h) { int n = 1; for (int s = std::max(w, h); s > 1; s >>= 1) n++; return n; }
static void sampling(GLuint t) {
    glTextureParameteri(t, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTextureParameteri(t, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTextureParameteri(t, 0x84FE /*ANISOTROPY*/, 8);
    glTextureParameteri(t, GL_TEXTURE_WRAP_S, GL_REPEAT); glTextureParameteri(t, GL_TEXTURE_WRAP_T, GL_REPEAT); }
GLuint loadTexture(const std::string& file, bool srgb) {
    static std::unordered_map<std::string, GLuint> cache; if (file.empty()) return 0; auto it = cache.find(file); if (it != cache.end()) return it->second;
    int w, h; std::vector<uint8_t> px; if (!fetchImage(file, w, h, px)) { logLine("Textur fehlt: " + file); return cache[file] = 0; }
    GLuint t; glCreateTextures(GL_TEXTURE_2D, 1, &t); glTextureStorage2D(t, mips(w, h), srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, w, h); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTextureSubImage2D(t, 0, 0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); glGenerateTextureMipmap(t); sampling(t); return cache[file] = t;
}
GLuint loadTextureArray(const std::vector<std::string>& files, bool srgb, int size) {
    GLuint t; glCreateTextures(GL_TEXTURE_2D_ARRAY, 1, &t); glTextureStorage3D(t, mips(size, size), srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, size, size, (GLsizei)files.size());
    for (size_t i = 0; i < files.size(); i++) { int w, h; std::vector<uint8_t> px; if (!fetchImage(files[i], w, h, px) || w != size || h != size) { logLine("Textur fehlt: " + files[i]); continue; } glTextureSubImage3D(t, 0, 0, 0, (GLint)i, size, size, 1, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); }
    glGenerateTextureMipmap(t); sampling(t); return t;
}
Reader::Reader(const std::string& file) { FILE* f = _wfopen(widen(file).c_str(), L"rb"); if (!f) fatal("Datei fehlt: " + file); fseek(f, 0, SEEK_END); d.resize(ftell(f)); fseek(f, 0, SEEK_SET); size_t n = fread(d.data(), 1, d.size(), f); fclose(f); if (n != d.size()) fatal("Lesefehler: " + file); }
void Reader::raw(void* p, size_t n) { if (n > d.size() - o) fatal("Beschaedigte Modelldatei"); memcpy(p, d.data() + o, n); o += n; }
std::string Reader::str() { uint16_t n; raw(&n, 2); std::string s(n, 0); raw(s.data(), n); return s; }

static GpuMesh make(const void* v, size_t bytes, GLsizei stride, const std::vector<uint32_t>& i) {
    GpuMesh g; GLuint b[2]; glCreateBuffers(2, b); glNamedBufferData(b[0], bytes, v, GL_STATIC_DRAW); glNamedBufferData(b[1], i.size() * 4, i.data(), GL_STATIC_DRAW); glCreateVertexArrays(1, &g.vao); glVertexArrayVertexBuffer(g.vao, 0, b[0], 0, stride); glVertexArrayElementBuffer(g.vao, b[1]); g.count = (GLsizei)i.size();
    const int n[3] = {3, 3, 2}, o[3] = {0, 12, 24}; for (int k = 0; k < 3; k++) { glEnableVertexArrayAttrib(g.vao, k); glVertexArrayAttribFormat(g.vao, k, n[k], GL_FLOAT, GL_FALSE, o[k]); glVertexArrayAttribBinding(g.vao, k, 0); } return g;
}
GpuMesh uploadTexMesh(const std::vector<TexVertex>& v, const std::vector<uint32_t>& i) { return make(v.data(), v.size() * sizeof(TexVertex), sizeof(TexVertex), i); }
GpuMesh uploadCharMesh(const std::vector<CharVertex>& v, const std::vector<uint32_t>& i) {
    GpuMesh g = make(v.data(), v.size() * sizeof(CharVertex), sizeof(CharVertex), i);
    glEnableVertexArrayAttrib(g.vao, 4); glVertexArrayAttribIFormat(g.vao, 4, 4, GL_UNSIGNED_BYTE, 32); glVertexArrayAttribBinding(g.vao, 4, 0); glEnableVertexArrayAttrib(g.vao, 5); glVertexArrayAttribFormat(g.vao, 5, 4, GL_UNSIGNED_BYTE, GL_TRUE, 36); glVertexArrayAttribBinding(g.vao, 5, 0); return g;
}
Model loadModel(const std::string& name) {
    Reader r(assetPath("models\\" + name + "\\" + name + ".nfm")); Model m; if (r.u32() != 0x314D464E) fatal("Kein Modell: " + name); uint32_t n = r.u32();
    struct Raw { std::vector<TexVertex> v; std::vector<uint32_t> i; }; std::vector<Raw> raw;
    for (uint32_t k = 0; k < n; k++) {
        ModelPart p; std::string t[3]; for (auto& s : t) s = r.str(); auto tex = [&](const std::string& s, bool c) { return s.empty() ? 0u : loadTexture(assetPath("models\\" + s), c); };
        p.mat.diff = tex(t[0], true); p.mat.nor = tex(t[1], false); p.mat.arm = tex(t[2], false); p.mat.metal = r.f32(); p.mat.rough = r.f32(); p.mat.alpha = r.u32() != 0; uint32_t nv = r.u32(), ni = r.u32(); auto v = r.arr<TexVertex>(nv); auto i = r.arr<uint32_t>(ni);
        for (auto& q : v) { m.lo = vmin(m.lo, q.p); m.hi = vmax(m.hi, q.p); } raw.push_back({std::move(v), std::move(i)}); m.parts.push_back(p);
    }
    vec3 c((m.lo.x + m.hi.x) / 2, 0, (m.lo.z + m.hi.z) / 2); m.lo -= c; m.hi -= c; for (size_t k = 0; k < raw.size(); k++) { for (auto& q : raw[k].v) q.p -= c; m.parts[k].mesh = uploadTexMesh(raw[k].v, raw[k].i); } // Ursprung unter die Mitte
    m.radius = length(vmax(m.hi, -m.lo)); return m;
}
