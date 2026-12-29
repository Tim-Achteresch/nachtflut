#include "assets.h"
#include "platform.h"
#include "blockpack.h"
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
static int mips(int w, int h) { int n = 1; for (int s = std::max(w, h); s > 1; s >>= 1) n++; return n; }
static void sampling(GLuint t) {
    glTextureParameteri(t, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTextureParameteri(t, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTextureParameteri(t, 0x84FE /*ANISOTROPY*/, 8);
    glTextureParameteri(t, GL_TEXTURE_WRAP_S, GL_REPEAT); glTextureParameteri(t, GL_TEXTURE_WRAP_T, GL_REPEAT); }
// Blockkomprimierte Texturen: beim ersten Start auf allen Kernen packen, danach aus dem Zwischenspeicher lesen
static int gSkip = 0; void setTextureDetail(int n) { gSkip = n; }
struct CTex { uint32_t w = 0, h = 0, fmt = 0; std::vector<std::vector<uint8_t>> lv; }; // fmt in der Datei: 0x83F0 BC1, 0x83F3 BC3, 0x8DBD BC5
static bool isNormal(const std::string& f) { return f.find("_nor") != std::string::npos; }
static bool isData(const std::string& f) { return isNormal(f) || f.find("_arm") != std::string::npos; }
static std::wstring dataSub(const wchar_t* n) { static std::wstring dir; if (dir.empty()) { wchar_t p[MAX_PATH]; SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, p); dir = std::wstring(p) + L"\\Nachtflut"; CreateDirectoryW(dir.c_str(), nullptr); } return dir + L"\\" + n; }
static std::wstring cacheFile(const std::string& f, int size) {
    static const std::wstring dir = [] { std::wstring d = dataSub(L"texturen"); CreateDirectoryW(d.c_str(), nullptr); return d; }();
    WIN32_FILE_ATTRIBUTE_DATA a{}; GetFileAttributesExW(widen(f).c_str(), GetFileExInfoStandard, &a); std::string rel = f.substr(assetPath("").size()); uint64_t k = 1469598103934665603ull; auto mixIn = [&](uint64_t v) { k = (k ^ v) * 1099511628211ull; }; for (unsigned char c : rel) mixIn(c == '/' ? '\\' : c); mixIn(a.nFileSizeLow); mixIn(size); mixIn(3);
    wchar_t n[40]; swprintf(n, 40, L"\\%016llx.btx", (unsigned long long)k); return dir + n;
}
static size_t lvSize(uint32_t fmt, uint32_t w, uint32_t h) { return size_t(std::max(1u, (w + 3) / 4)) * std::max(1u, (h + 3) / 4) * (fmt == 0x8C4C || fmt == 0x83F0 ? 8 : 16); }
static bool readCache(const std::wstring& n, CTex& t, int skip) {
    FILE* f = _wfopen(n.c_str(), L"rb"); if (!f) return false; uint32_t hd[5]; bool ok = fread(hd, 4, 5, f) == 5 && hd[0] == 0x3158544E && hd[1] > 0 && hd[1] <= 8192 && hd[2] > 0 && hd[2] <= 8192 && hd[4] > 0 && hd[4] < 16; uint32_t w = hd[1], h = hd[2]; t.fmt = hd[3];
    for (uint32_t l = 0; ok && l < hd[4]; l++) { size_t z = lvSize(t.fmt, w, h); if ((int)l < skip && l + 1 < hd[4]) fseek(f, (long)z, SEEK_CUR); else { if (t.lv.empty()) { t.w = w; t.h = h; } std::vector<uint8_t> d(z); ok = fread(d.data(), 1, z, f) == z; t.lv.push_back(std::move(d)); } w = std::max(1u, w / 2); h = std::max(1u, h / 2); }
    fclose(f); if (!ok) t = {}; return ok;
}
static bool packTexture(const std::string& file, int size, CTex* out) { // dekodieren, verkleinern, packen, speichern
    int w, h; std::vector<uint8_t> px; if (!decodeImage(file, w, h, px, size) || w < 1 || h < 1) return false; bool alpha = false; for (size_t i = 3; i < px.size() && !alpha; i += 4) alpha = px[i] < 250;
    const pack::Kind k = isNormal(file) ? pack::BC5 : alpha ? pack::BC3 : pack::BC1; const uint32_t fmt = k == pack::BC5 ? 0x8DBD : k == pack::BC3 ? 0x83F3 : 0x83F0; const int n = mips(w, h); std::wstring cn = cacheFile(file, size), tmp = cn + L"." + std::to_wstring(GetCurrentThreadId()) + L".tmp"; FILE* f = _wfopen(tmp.c_str(), L"wb"); uint32_t hd[5] = {0x3158544E, (uint32_t)w, (uint32_t)h, fmt, (uint32_t)n}; bool ok = f && fwrite(hd, 4, 5, f) == 5;
    for (int l = 0; l < n; l++) { auto d = pack::level(px, w, h, k); if (ok) ok = fwrite(d.data(), 1, d.size(), f) == d.size(); if (out && (l >= gSkip || l == n - 1)) { if (out->lv.empty()) { out->w = w; out->h = h; } out->lv.push_back(std::move(d)); } if (l + 1 < n) { px = pack::half(px, w, h, !isData(file)); w = std::max(1, w / 2); h = std::max(1, h / 2); } }
    if (out) out->fmt = fmt; if (f) ok = !fclose(f) && ok; if (ok) MoveFileExW(tmp.c_str(), cn.c_str(), MOVEFILE_REPLACE_EXISTING); else DeleteFileW(tmp.c_str()); return true;
}
namespace {
struct Job { int state = 0, size = 0; }; // 0 offen, 1 in Arbeit, 2 fertig
struct Pool { std::mutex m; std::condition_variable cv; std::unordered_map<std::string, Job> map; std::vector<std::string> order; size_t next = 0; } gPool;
}
static void sweep(const std::wstring& dir, const std::vector<std::wstring>* keep) { // eigene Zwischendateien, die niemand mehr braucht
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return; do { std::wstring n = fd.cFileName, p = dir + L"\\" + n; bool btx = n.size() == 20 && n.substr(16) == L".btx", tmp = n.size() > 24 && n.substr(16, 5) == L".btx." && n.substr(n.size() - 4) == L".tmp"; if ((btx && !(keep && std::binary_search(keep->begin(), keep->end(), p))) || (tmp && !keep) || (n.size() == 24 && n.substr(16) == L".btx.tmp")) DeleteFileW(p.c_str()); } while (FindNextFileW(h, &fd)); FindClose(h); if (!keep) RemoveDirectoryW(dir.c_str());
}
void prefetchImages() {
    std::vector<std::string> l; std::vector<std::wstring> all; auto scan = [&](auto&& self, const std::string& rel) -> void { WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(widen(assetPath(rel) + "*").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return; do { std::string n = narrow(fd.cFileName); if (n[0] == '.') continue; if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) self(self, rel + n + (rel.find("models") == 0 && n == "textures" ? "/" : "\\")); else if (n.size() > 4 && (n.substr(n.size() - 4) == ".jpg" || n.substr(n.size() - 4) == ".png")) { std::string f = assetPath(rel + n); int z = rel == "tex\\" ? 2048 : 0; std::wstring c = cacheFile(f, z); all.push_back(c); if (GetFileAttributesW(c.c_str()) == INVALID_FILE_ATTRIBUTES) { l.push_back(f); gPool.map[f].size = z; } } } while (FindNextFileW(h, &fd)); FindClose(h); };
    scan(scan, "tex\\"); scan(scan, "models\\"); scan(scan, "chars\\"); scan(scan, "ui\\"); gPool.order = l; std::sort(all.begin(), all.end()); sweep(dataSub(L"texturen"), &all); sweep(dataSub(L"cache"), nullptr); if (l.empty()) return; logLine("Texturen werden gepackt: " + std::to_string(l.size()));
    int n = std::clamp((int)std::thread::hardware_concurrency() - 2, 2, 8); for (int i = 0; i < n; i++) std::thread([] { CoInitializeEx(nullptr, COINIT_MULTITHREADED); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); std::unique_lock g(gPool.m); while (gPool.next < gPool.order.size()) { std::string f = gPool.order[gPool.next++]; Job& j = gPool.map[f]; if (j.state) continue; j.state = 1; int z = j.size; g.unlock(); packTexture(f, z, nullptr); g.lock(); gPool.map[f].state = 2; gPool.cv.notify_all(); } }).detach();
}
std::function<void(bool)> onTexture;
static bool compressed(const std::string& file, bool srgb, int size, CTex& out) {
    const std::wstring cn = cacheFile(file, size); bool fresh = false, ok = readCache(cn, out, gSkip);
    if (!ok) { fresh = true; bool mine = true; { std::unique_lock g(gPool.m); auto it = gPool.map.find(file); if (it != gPool.map.end() && it->second.size == size) { Job& j = it->second; if (j.state == 0) j.state = 1; else { mine = false; while (j.state != 2) if (gPool.cv.wait_for(g, std::chrono::milliseconds(60)) == std::cv_status::timeout && onTexture) { g.unlock(); onTexture(true); g.lock(); } } } } // waehrenddessen bleibt das Fenster ansprechbar
        if (!mine) ok = readCache(cn, out, gSkip); if (!ok) { out = {}; ok = packTexture(file, size, &out); } if (mine) { std::lock_guard g(gPool.m); auto it = gPool.map.find(file); if (it != gPool.map.end()) it->second.state = 2; } }
    if (ok && srgb) out.fmt = out.fmt == 0x83F0 ? 0x8C4C : out.fmt == 0x83F3 ? 0x8C4F : out.fmt; if (onTexture) onTexture(fresh); return ok;
}
GLuint loadTexture(const std::string& file, bool srgb) {
    static std::unordered_map<std::string, GLuint> cache; if (file.empty()) return 0; auto it = cache.find(file); if (it != cache.end()) return it->second;
    CTex c; if (!compressed(file, srgb, 0, c)) { logLine("Textur fehlt: " + file); return cache[file] = 0; }
    GLuint t; glCreateTextures(GL_TEXTURE_2D, 1, &t); glTextureStorage2D(t, (GLsizei)c.lv.size(), c.fmt, c.w, c.h); for (size_t l = 0; l < c.lv.size(); l++) glCompressedTextureSubImage2D(t, (GLint)l, 0, 0, std::max(1u, c.w >> l), std::max(1u, c.h >> l), c.fmt, (GLsizei)c.lv[l].size(), c.lv[l].data()); sampling(t); return cache[file] = t;
}
GLuint loadTextureArray(const std::vector<std::string>& files, bool srgb, int size) {
    GLuint t = 0; size_t lv = 0; uint32_t fmt = 0;
    for (size_t i = 0; i < files.size(); i++) { CTex c; if (!compressed(files[i], srgb, size, c)) { logLine("Textur fehlt: " + files[i]); continue; } if (!t) { glCreateTextures(GL_TEXTURE_2D_ARRAY, 1, &t); lv = c.lv.size(); fmt = c.fmt; glTextureStorage3D(t, (GLsizei)lv, fmt, c.w, c.h, (GLsizei)files.size()); } if (c.fmt != fmt || c.lv.size() != lv) { logLine("Texturformat passt nicht: " + files[i]); continue; }
        for (size_t l = 0; l < lv; l++) glCompressedTextureSubImage3D(t, (GLint)l, 0, 0, (GLint)i, std::max(1u, c.w >> l), std::max(1u, c.h >> l), 1, fmt, (GLsizei)c.lv[l].size(), c.lv[l].data()); }
    sampling(t); return t;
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
