#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <natupnp.h>
#include <random>
#include <thread>
#include "eos.h"
#include "net.h"
#include "platform.h"

static constexpr uint32_t MAGIC = 0x314C464E; static constexpr double TIMEOUT = 15; static constexpr size_t MTU = 1160; // Epic nimmt hoechstens 1170 Bytes
static constexpr uint32_t EPIC = 0xFFFFFFFF; // NetAddr.ip fuer Gegenstellen ueber Epic, port ist dann ihre Nummer
static uint16_t keyOf(const std::string& id) { uint32_t h = 2166136261u; for (char c : id) h = (h ^ (uint8_t)c) * 16777619u; return uint16_t(h ^ h >> 16); }
enum { K_HELLO, K_WELCOME, K_DATA, K_BYE, K_FULL, K_WRONG };
static uint32_t rnd32() { static std::random_device r; return r(); }
static sockaddr_in sa(const NetAddr& a) { sockaddr_in s{}; s.sin_family = AF_INET; s.sin_addr.s_addr = htonl(a.ip); s.sin_port = htons(a.port); return s; }
// 32 Zeichen ohne die leicht verwechselbaren 0/O und 1/I
static const char* ALPH = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";

std::wstring clipboardText() { std::wstring s; if (!OpenClipboard(nullptr)) return s; if (HANDLE h = GetClipboardData(CF_UNICODETEXT)) if (auto* p = (const wchar_t*)GlobalLock(h)) { size_t n = GlobalSize(h) / 2; for (size_t i = 0; i < n && p[i] && s.size() < 200; i++) s += p[i]; GlobalUnlock(h); } CloseClipboard(); return s; }
void setClipboard(const std::wstring& s) { if (!OpenClipboard(nullptr)) return; EmptyClipboard(); if (HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (s.size() + 1) * 2)) { memcpy(GlobalLock(h), s.c_str(), (s.size() + 1) * 2); GlobalUnlock(h); if (!SetClipboardData(CF_UNICODETEXT, h)) GlobalFree(h); } CloseClipboard(); }

bool Net::open(uint16_t port, bool local) {
    WSADATA w; if (!wsa_) { if (WSAStartup(MAKEWORD(2, 2), &w)) return false; wsa_ = true; } SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); if (s == INVALID_SOCKET) return false;
    u_long nb = 1; ioctlsocket(s, FIONBIO, &nb); int buf = 1 << 20; setsockopt(s, SOL_SOCKET, SO_RCVBUF, (char*)&buf, sizeof buf); setsockopt(s, SOL_SOCKET, SO_SNDBUF, (char*)&buf, sizeof buf); BOOL off = FALSE; DWORD got = 0; WSAIoctl(s, _WSAIOW(IOC_VENDOR, 12), &off, sizeof off, nullptr, 0, &got, nullptr, nullptr); // ICMP-Fehler nicht als Empfangsfehler melden
    NetAddr a{local ? 0x7F000001u : 0u, port}; sockaddr_in q = sa(a); if (bind(s, (sockaddr*)&q, sizeof q)) { q.sin_port = 0; if (bind(s, (sockaddr*)&q, sizeof q)) { closesocket(s); return false; } }
    int n = sizeof q; getsockname(s, (sockaddr*)&q, &n); port_ = ntohs(q.sin_port); s_ = (uint64_t)s; return true;
}
bool Net::host(bool local, bool epic) {
    stop(); epicFailed_ = false; if (local || !epic || !eos::available()) return hostDirect(local); std::string id = eos::newId(); role = Host; status = Connected; me = 0; eos_ = true; key_ = keyOf(id); eos::host(id); return true;
}
bool Net::hostDirect(bool local) {
    if (!open(27960, local)) return false; role = Host; status = Connected; me = 0; local_ = local; key_ = (uint16_t)rnd32(); lan_ = {0x7F000001u, port_};
    if (!local) { // eigene Adresse im Heimnetz: Weg nach draussen bestimmen, ohne etwas zu senden
        SOCKET t = socket(AF_INET, SOCK_DGRAM, 0); sockaddr_in q = sa({0xC0000201u, 9}); int n = sizeof q; if (t != INVALID_SOCKET) { if (!connect(t, (sockaddr*)&q, sizeof q) && !getsockname(t, (sockaddr*)&q, &n)) lan_.ip = ntohl(q.sin_addr.s_addr); closesocket(t); }
        map_ = std::make_shared<Mapping>(); std::thread([m = map_, port = port_, ip = lan_.ip] { // Portfreigabe am eigenen Router (UPnP), dauert ein paar Sekunden
            CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); { IUPnPNAT* nat = nullptr; IStaticPortMappingCollection* col = nullptr; IStaticPortMapping* pm = nullptr; int st = 2;
                if (SUCCEEDED(CoCreateInstance(__uuidof(UPnPNAT), nullptr, CLSCTX_ALL, __uuidof(IUPnPNAT), (void**)&nat)) && nat) { nat->get_StaticPortMappingCollection(&col); if (col && !m->quit) { in_addr a; a.s_addr = htonl(ip); wchar_t t[32]; InetNtopW(AF_INET, &a, t, 32); BSTR pr = SysAllocString(L"UDP"), cl = SysAllocString(t), ds = SysAllocString(L"Nachtflut"); if (SUCCEEDED(col->Add(port, pr, port, cl, VARIANT_TRUE, ds, &pm)) && pm) { BSTR ex = nullptr; pm->get_ExternalIPAddress(&ex); in_addr e{}; if (ex && InetPtonW(AF_INET, ex, &e) == 1) { uint32_t x = ntohl(e.s_addr); bool priv = x >> 24 == 10 || x >> 20 == 0xAC1 || x >> 16 == 0xC0A8 || x >> 22 == (0x64400000u >> 22) || !x; m->ip = x; st = priv ? 3 : 1; } if (ex) SysFreeString(ex); pm->Release(); }
                        m->state = st; while (!m->quit) Sleep(100); col->Remove(port, pr); SysFreeString(pr); SysFreeString(cl); SysFreeString(ds); } }
                m->state = st; if (col) col->Release(); if (nat) nat->Release(); } CoUninitialize(); }).detach(); }
    makeCode(); return true;
}
std::wstring Net::routerText() const {
    if (eos_) return code.empty() ? L"Epic wird gefragt ..." : L"Bereit: Der Code gilt überall, ohne Router-Einstellung."; if (epicFailed_ && map_ && map_->state != 1) return map_->state ? L"Epic ist nicht erreichbar. Der Code gilt nur im Heimnetz." : L"Epic ist nicht erreichbar, der Router wird gefragt ..."; if (!map_) return L"Nur auf diesem Rechner"; switch (map_->state) { case 0: return L"Router wird gefragt ..."; case 1: return L"Bereit: Der Code gilt im Internet und im Heimnetz."; case 3: return L"Dein Anschluss hat keine eigene Internetadresse. Der Code gilt nur im Heimnetz."; default: return L"Der Router gibt den Port nicht frei. Der Code gilt nur im Heimnetz."; }
}
void Net::makeCode() { // 12 Bytes: Internetadresse, Heimadresse, Port, Schluessel
    uint8_t b[13]{}; uint32_t w = map_ && map_->state == 1 ? map_->ip.load() : 0; for (int i = 0; i < 4; i++) { b[i] = uint8_t(w >> (24 - 8 * i)); b[4 + i] = uint8_t(lan_.ip >> (24 - 8 * i)); } b[8] = uint8_t(port_ >> 8); b[9] = (uint8_t)port_; b[10] = uint8_t(key_ >> 8); b[11] = (uint8_t)key_; uint8_t c = 0x5A; for (int i = 0; i < 12; i++) c = uint8_t((c << 3 | c >> 5) ^ b[i]); b[12] = c;
    code.clear(); for (int i = 0; i < 20; i++) { int v = 0; for (int k = 0; k < 5; k++) { int q = i * 5 + k; v = v << 1 | (b[q / 8] >> (7 - q % 8) & 1); } if (i && i % 5 == 0) code += L'-'; code += (wchar_t)ALPH[v]; }
}
static std::string plain(const std::wstring& t) { std::string s; for (wchar_t c : t) { if (c >= L'a' && c <= L'z') c -= 32; if (c && c < 128 && strchr(ALPH, (char)c)) s += (char)c; } return s; }
bool Net::epicCode(const std::wstring& t) { return plain(t).size() == 8; }
bool Net::join(const std::wstring& text, bool local) {
    if (epicCode(text)) { // sieben Zeichen und ein Pruefzeichen
        std::string id = plain(text); int c = 7; for (int i = 0; i < 7; i++) c = (c * 5 + int(strchr(ALPH, id[i]) - ALPH) + i) & 31; if (ALPH[c] != id[7]) return false; stop(); role = Guest; token_ = rnd32(); me = -1; helloT_ = start_ = 0; code = text; key_ = keyOf(id); cand_.clear(); eos_ = true; status = eos::available() ? Searching : NoEpic; if (status == Searching) eos::join(id); return true;
    }
    std::vector<int> v; for (wchar_t c : text) { if (c >= L'a' && c <= L'z') c -= 32; if (c < 128) if (const char* p = c ? strchr(ALPH, (char)c) : nullptr) v.push_back(int(p - ALPH)); } if (v.size() != 20) return false;
    uint8_t b[13]{}; for (int i = 0; i < 100; i++) if (v[i / 5] >> (4 - i % 5) & 1) b[i / 8] |= 128 >> (i % 8); uint8_t c = 0x5A; for (int i = 0; i < 12; i++) c = uint8_t((c << 3 | c >> 5) ^ b[i]); if ((c ^ b[12]) & 0xF0) return false; // vier Pruefbits gegen Tippfehler
    auto ip = [&](int o) { return uint32_t(b[o]) << 24 | uint32_t(b[o + 1]) << 16 | uint32_t(b[o + 2]) << 8 | b[o + 3]; }; stop(); if (!open(0, local)) return false; uint16_t port = uint16_t(b[8] << 8 | b[9]); key_ = uint16_t(b[10] << 8 | b[11]); cand_.clear(); for (int o : {4, 0}) if (ip(o)) cand_.push_back({ip(o), port});
    role = Guest; status = Searching; token_ = rnd32(); local_ = local; me = -1; helloT_ = start_ = 0; code = text; return true;
}
std::vector<uint8_t> Net::head(uint8_t kind, uint32_t token, uint16_t ack, uint8_t extra) const { NetWriter w; w.put(MAGIC).put(PROTO).put(key_).put(token).put(kind).put(extra).put(ack); return w.d; }
void Net::raw(const NetAddr& a, const std::vector<uint8_t>& d) { if (testLoss > 0 && (rnd32() & 0xFFFF) < testLoss * 65536) return; if (a.ip == EPIC) { eos::send(a.port, d.data(), d.size(), role == Guest && status == Searching); return; } sockaddr_in q = sa(a); sendto((SOCKET)s_, (const char*)d.data(), (int)d.size(), 0, (sockaddr*)&q, sizeof q); }
void Net::stop() {
    if (eos_ || s_ != ~0ull) for (auto& p : peer_) if (p.on) for (int i = 0; i < 3; i++) raw(p.a, head(K_BYE, p.token, 0, 0)); if (eos_) { eos::stop(); eos_ = false; } if (s_ != ~0ull) { closesocket((SOCKET)s_); s_ = ~0ull; } if (map_) { map_->quit = true; map_.reset(); } for (auto& p : peer_) p = Peer(); role = Off; status = Idle; me = 0; code.clear();
}
void Net::drop(int i) { if (peer_[i].on) raw(peer_[i].a, head(K_BYE, peer_[i].token, 0, 0)); peer_[i] = Peer(); }
void Net::send(int i, const NetWriter& m) { auto& p = peer_[i]; if (!p.on || m.d.empty() || m.d.size() > MTU - 40) return; if (p.q.size() > 4000) { drop(i); return; } p.q.push_back({p.next++, -1, m.d}); }
void Net::fast(int i, const NetWriter& m) { auto& p = peer_[i]; if (!p.on || m.d.size() > MTU - 20) return; auto d = head(K_DATA, p.token, p.in, 0); uint16_t n = (uint16_t)m.d.size(); d.push_back((uint8_t)n); d.push_back(uint8_t(n >> 8)); d.insert(d.end(), m.d.begin(), m.d.end()); raw(p.a, d); }
void Net::tick(double now) {
    eos::tick(now); if (!eos_ || role != Host) return; auto s = eos::state(); if (s == eos::Ready && code.empty()) { std::string id = eos::id(); key_ = keyOf(id); for (int i = 0; i < 8; i++) { if (i == 4) code += L'-'; code += (wchar_t)id[i]; } }
    if (s == eos::Failed && !peers()) { eos::stop(); eos_ = false; epicFailed_ = true; if (!hostDirect(testNoLan)) { stop(); status = NoEpic; } }
}
int Net::receive(uint8_t* buf, size_t cap, NetAddr& from) { // Bytes oder -1, wenn nichts mehr da ist
    if (eos_) { int p = 0, n = eos::receive(buf, cap, p); from = {EPIC, (uint16_t)p}; return n; } if (s_ == ~0ull) return -1;
    for (;;) { sockaddr_in q; int ql = sizeof q, n = recvfrom((SOCKET)s_, (char*)buf, (int)cap, 0, (sockaddr*)&q, &ql); if (n < 0) { if (WSAGetLastError() == WSAEWOULDBLOCK) return -1; continue; } from = {ntohl(q.sin_addr.s_addr), ntohs(q.sin_port)}; return n; }
}
void Net::poll(double now, const std::function<void(int, NetReader&)>& msg, const std::function<void(int)>& left) {
    if (role == Off) return; if (role == Host && map_ && map_->state == 1 && code.size()) { static std::wstring old; old = code; makeCode(); } uint8_t buf[2048];
    if (eos_ && role == Guest && status == Searching && cand_.empty()) { auto s = eos::state(); if (s == eos::NotFound) status = NoGame; else if (s == eos::Failed) status = NoEpic; else if (s == eos::Ready) cand_.push_back({EPIC, (uint16_t)eos::peer()}); if (cand_.empty()) return; }
    if (role == Guest && status == Searching) { if (!start_) start_ = now; if (now - start_ > (eos_ ? 25 : 12)) { status = Lost; return; } if (now - helloT_ > .3) { helloT_ = now; for (auto& a : cand_) raw(a, head(K_HELLO, token_, 0, 0)); } }
    for (int cnt = 0; cnt < 4000; cnt++) {
        NetAddr from; int n = receive(buf, sizeof buf, from); if (n < 0) break; NetReader r(buf, n); if (r.get<uint32_t>() != MAGIC) continue; uint16_t proto = r.get<uint16_t>(), key = r.get<uint16_t>(); uint32_t tok = r.get<uint32_t>(); uint8_t kind = r.get<uint8_t>(), extra = r.get<uint8_t>(); uint16_t ack = r.get<uint16_t>(); if (r.bad || key != key_) continue;
        if (proto != PROTO) { if (role == Host && kind == K_HELLO) raw(from, head(K_WRONG, tok, 0, 0)); else if (role == Guest && status == Searching && kind == K_WRONG && tok == token_) status = Wrong; continue; }
        if (role == Host && kind == K_HELLO) { int f = -1; for (int i = 1; i < MAXP; i++) if (peer_[i].on && peer_[i].token == tok && peer_[i].a == from) f = i; if (f < 0) for (int i = 1; i < MAXP; i++) if (!peer_[i].on) { peer_[i] = Peer(); peer_[i].on = true; peer_[i].a = from; peer_[i].token = tok; peer_[i].last = now; f = i; break; } raw(from, head(f < 0 ? K_FULL : K_WELCOME, tok, 0, (uint8_t)std::max(0, f))); continue; }
        if (role == Guest && status == Searching && tok == token_) { if (kind == K_WRONG) { status = Wrong; return; } if (kind == K_FULL) { status = Full; return; } if (kind == K_WELCOME && extra > 0 && extra < MAXP) { peer_[0] = Peer(); peer_[0].on = true; peer_[0].a = from; peer_[0].token = tok; peer_[0].last = now; me = extra; status = Connected; } continue; }
        int i = -1; for (int k = 0; k < MAXP; k++) if (peer_[k].on && peer_[k].token == tok && peer_[k].a == from) i = k; if (i < 0) continue; auto& p = peer_[i]; if (kind == K_BYE) { peer_[i] = Peer(); if (role == Guest) status = Lost; left(i); if (role == Off || status == Lost) return; continue; } if (kind != K_DATA) continue; p.last = now;
        while (!p.q.empty() && (int16_t)(p.q.front().seq - ack) <= 0) p.q.pop_front();
        for (int k = 0; k < extra && !r.bad; k++) { uint16_t seq = r.get<uint16_t>(), len = r.get<uint16_t>(); if (r.bad || r.left() < len) { r.bad = true; break; } NetReader m(r.p, len); r.p += len; p.ackDue = true; if (seq == uint16_t(p.in + 1)) { p.in = seq; msg(i, m); if (role == Off || !p.on) return; } }
        if (r.bad) continue; uint16_t len = r.get<uint16_t>(); if (!r.bad && len && r.left() >= len) { NetReader m(r.p, len); msg(i, m); if (role == Off) return; }
    }
    for (int i = 0; i < MAXP; i++) if (peer_[i].on && now - peer_[i].last > TIMEOUT) { drop(i); if (role == Guest) status = Lost; left(i); if (role == Off || status == Lost) return; }
}
void Net::flush(double now) {
    if (role == Off) return; for (auto& p : peer_) { if (!p.on) continue; for (int burst = 0; burst < 8; burst++) { auto d = head(K_DATA, p.token, p.in, 0); int n = 0; for (auto& o : p.q) { if (o.t > 0 && now - o.t < .12) continue; if (d.size() + o.d.size() + 6 > MTU || n >= 200) break; uint16_t l = (uint16_t)o.d.size(); for (uint16_t v : {o.seq, l}) { d.push_back((uint8_t)v); d.push_back(uint8_t(v >> 8)); } d.insert(d.end(), o.d.begin(), o.d.end()); o.t = now; n++; }
        if (!n && !p.ackDue && now - p.sent < .1) break; d[13] = (uint8_t)n; d.push_back(0); d.push_back(0); raw(p.a, d); p.sent = now; p.ackDue = false; if (!n) break; } }
}
