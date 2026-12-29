// Verbindung zwischen bis zu vier Spielern. Ueber Epic: kurzer Code, Pakete ueber Epics Server. Direkt: UDP ohne Server, der Code enthaelt Adresse, Port und Schluessel.
#pragma once
#include "math.h"
#include <atomic>
#include <cstring>
#include <deque>
#include <functional>
#include <memory>
#include <string>
#include <vector>

struct NetWriter {
    std::vector<uint8_t> d;
    template <class T> NetWriter& put(T v) { size_t n = d.size(); d.resize(n + sizeof(T)); memcpy(&d[n], &v, sizeof(T)); return *this; }
    NetWriter& vec(vec3 v) { return put(v.x).put(v.y).put(v.z); }
    NetWriter& str(const std::wstring& s, size_t max = 40) { size_t n = std::min(s.size(), max); put((uint8_t)n); for (size_t i = 0; i < n; i++) put((uint16_t)s[i]); return *this; }
};
// Liest fremde Daten: nie ueber das Ende hinaus, keine unendlichen Zahlen
struct NetReader {
    const uint8_t *p, *e; bool bad = false; NetReader(const uint8_t* a, size_t n) : p(a), e(a + n) {}
    size_t left() const { return size_t(e - p); }
    template <class T> T get() { T v{}; if (left() < sizeof(T)) { bad = true; p = e; return v; } memcpy(&v, p, sizeof(T)); p += sizeof(T); return v; }
    float num(float lim = 5000) { uint32_t u = get<uint32_t>(); if ((u >> 23 & 255) == 255) { bad = true; return 0; } float f; memcpy(&f, &u, 4); return clampf(f, -lim, lim); }
    vec3 vec(float lim = 5000) { float x = num(lim), y = num(lim), z = num(lim); return {x, y, z}; }
    std::wstring str(size_t max = 40) { size_t n = get<uint8_t>(); std::wstring s; for (size_t i = 0; i < n && !bad; i++) { wchar_t c = (wchar_t)get<uint16_t>(); if (s.size() < max && c >= 32 && c < 256 && c != 127) s += c; } return s; }
};
struct NetAddr { uint32_t ip = 0; uint16_t port = 0; bool operator==(const NetAddr& o) const { return ip == o.ip && port == o.port; } };

class Net {
public:
    enum Role { Off, Host, Guest }; enum Status { Idle, Searching, Connected, Lost, Full, Wrong, NoGame, NoEpic };
    static constexpr int MAXP = 4; static constexpr uint16_t PROTO = 1;
    ~Net() { stop(); }
    bool host(bool local, bool epic);                       // local: nur dieser Rechner (Test); antwortet Epic nicht, geht es direkt weiter
    bool join(const std::wstring& code, bool local);        // false: Code ungueltig
    static bool epicCode(const std::wstring& code);         // kurzer Code, braucht Epic
    void tick(double now);                                  // jeden Frame, auch ohne Verbindung
    void stop();
    void send(int peer, const NetWriter& m);                // kommt sicher und in Reihenfolge an
    void fast(int peer, const NetWriter& m);                // sofort, darf verloren gehen
    void all(const NetWriter& m, int except = -1) { for (int i = 0; i < MAXP; i++) if (peer_[i].on && i != except) send(i, m); }
    void poll(double now, const std::function<void(int, NetReader&)>& msg, const std::function<void(int)>& left);
    void flush(double now);
    void drop(int peer);
    Role role = Off; Status status = Idle; int me = 0; std::wstring code; float testLoss = 0; bool testNoLan = false;
    bool on(int i) const { return peer_[i].on; } int peers() const { int n = 0; for (auto& p : peer_) n += p.on; return n; }
    std::wstring routerText() const;                        // Stand der Portfreigabe fuer die Anzeige
private:
    struct Out { uint16_t seq; double t; std::vector<uint8_t> d; };
    struct Peer { bool on = false; NetAddr a; uint32_t token = 0; uint16_t next = 1, in = 0; std::deque<Out> q; double last = 0, sent = 0; bool ackDue = false; } peer_[MAXP]; // beim Gast ist 0 der Gastgeber
    struct Mapping { std::atomic<int> state{0}; std::atomic<uint32_t> ip{0}; std::atomic<bool> quit{false}; }; std::shared_ptr<Mapping> map_; // 0 laeuft, 1 frei, 2 kein Router, 3 Anschluss ohne eigene Adresse
    uint64_t s_ = ~0ull; NetAddr lan_; uint16_t port_ = 0, key_ = 0; uint32_t token_ = 0; std::vector<NetAddr> cand_; double helloT_ = 0, start_ = 0; bool local_ = false, wsa_ = false, eos_ = false, epicFailed_ = false;
    bool open(uint16_t port, bool local); bool hostDirect(bool local); int receive(uint8_t* buf, size_t cap, NetAddr& from); void raw(const NetAddr& a, const std::vector<uint8_t>& d); std::vector<uint8_t> head(uint8_t kind, uint32_t token, uint16_t ack, uint8_t extra) const; void makeCode();
};
std::wstring clipboardText(); void setClipboard(const std::wstring& s);
