// Raeumliches Audio auf Basis von OpenAL Soft: HRTF, Occlusion, Doppler, Luftdaempfung, Hall.
//
// So werden Quelle und Hoerer verrechnet (Details: docs/AUDIO.md):
//   d      = P_quelle - P_hoerer                     Vektor in Weltkoordinaten
//   lokal  = ( d·rechts, d·oben, d·vorne )           Drehung ins Kopfsystem des Hoerers
//   Azimut = atan2(lokal.x, lokal.z)   Elevation = asin(lokal.y / |d|)   -> waehlt das HRTF-Filterpaar
//   Gain   = ref / (ref + rolloff * (|d| - ref))     Entfernung
//   f'     = f * (c - v_hoerer·u) / (c - v_quelle·u) Doppler, u = Richtung Quelle -> Hoerer
#pragma once
#include "math.h"
#include <AL/al.h>
#include <AL/alc.h>
#include <functional>
#include <string>
#include <vector>

struct Listener {
    vec3 pos, vel, forward{0, 0, -1}, up{0, 1, 0};
};

namespace spatial {
constexpr float SPEED_OF_SOUND = 343.3f;
struct Polar { float azimuth, elevation, distance; }; // Radiant; Azimut > 0 = rechts
vec3 toListenerSpace(const Listener& l, vec3 worldPos); // x rechts, y oben, z vorne
Polar toPolar(const Listener& l, vec3 worldPos);
float distanceGain(float dist, float ref, float maxDist, float rolloff);
float dopplerRatio(const Listener& l, vec3 srcPos, vec3 srcVel);
}

// Antwort der Spielwelt: wie viel Material (Daempfung in dB) liegt zwischen zwei Punkten?
using OcclusionQuery = std::function<float(vec3 from, vec3 to)>;

struct Sound { // Mono = raeumlich, Stereo = Umgebung/Musik
    ALuint buffer = 0;
    float seconds = 0;
};

struct PlayParams {
    float gain = 1, pitch = 1;
    float refDist = 2, maxDist = 90, rolloff = 1;
    bool loop = false;
    bool relative = false;  // am Kopf des Hoerers (eigene Waffe, UI)
    int priority = 1;       // hoehere Prioritaet verdraengt niedrigere
};
using VoiceId = uint32_t; // 0 = ungueltig

class SpatialAudio {
public:
    struct DebugVoice { vec3 pos; float gain, occlusionDb, azimuth, distance, doppler; };

    bool init(bool loopback = false);
    void shutdown();
    Sound createSound(const std::vector<float>& samples, int channels, int rate = 44100);

    VoiceId play(const Sound& s, vec3 pos, vec3 vel, const PlayParams& p);
    VoiceId play2D(const Sound& s, float gain = 1, float pitch = 1, bool loop = false);
    void move(VoiceId v, vec3 pos, vec3 vel);
    void setGain(VoiceId v, float gain);
    void setPitch(VoiceId v, float pitch);
    void stop(VoiceId v);
    bool playing(VoiceId v) const;

    // Einmal pro Bild: Hoerer setzen, Occlusion nachfuehren, freie Stimmen einsammeln
    void update(const Listener& l, float dt, const OcclusionQuery& occ);
    void setMaster(float g);
    void setPaused(bool p);
    void setMuffle(float m) { muffle_ = m; } // 0..1: Hoersturz nach Explosion / fast tot
    bool setHrtf(bool on);
    bool hrtfActive() const;
    bool ok() const { return ctx_ != nullptr; }
    std::string deviceName() const;
    std::vector<DebugVoice> debugVoices() const;
    void renderLoopback(float* interleavedStereo, int frames); // nur im Testmodus

private:
    struct Voice {
        ALuint src = 0, filter = 0, sendFilter = 0;
        uint32_t gen = 0; bool used = false, relative = false, fresh = false;
        vec3 pos, vel; PlayParams p;
        float occDb = 0, occTarget = 0;
    };
    Voice* find(VoiceId v); const Voice* find(VoiceId v) const;
    int allocate(int priority, float audibility);
    float probe(vec3 src, const OcclusionQuery& occ) const;
    void applyFilters(Voice& v);
    float estimate(const PlayParams& p, vec3 pos) const;

    static constexpr int MAX_VOICES = 64;
    ALCdevice* dev_ = nullptr; ALCcontext* ctx_ = nullptr;
    std::vector<Voice> voices_; int rr_ = 0;
    ALuint slot_ = 0, reverb_ = 0;
    bool efx_ = false, hrtf_ = true, loopback_ = false, paused_ = false;
    float muffle_ = 0, reconnect_ = 0;
    Listener lis_;
};
