#include "spatial_audio.h"
#include "platform.h"
#define AL_ALEXT_PROTOTYPES
#include <AL/alext.h>
#include <AL/efx.h>

namespace spatial {
vec3 toListenerSpace(const Listener& l, vec3 p) {
    vec3 f = normalize(l.forward), r = normalize(cross(f, l.up)), u = cross(r, f), d = p - l.pos;
    return {dot(d, r), dot(d, u), dot(d, f)};
}
Polar toPolar(const Listener& l, vec3 p) {
    vec3 v = toListenerSpace(l, p); float d = length(v);
    return {atan2f(v.x, v.z), d > 1e-5f ? asinf(clampf(v.y / d, -1, 1)) : 0, d};
}
float distanceGain(float d, float ref, float maxD, float roll) {
    d = clampf(d, ref, maxD);
    return ref / (ref + roll * (d - ref));
}
float dopplerRatio(const Listener& l, vec3 sp, vec3 sv) {
    vec3 u = normalize(l.pos - sp); // Quelle -> Hoerer
    float vl = std::min(dot(l.vel, u), SPEED_OF_SOUND * .9f), vs = std::min(dot(sv, u), SPEED_OF_SOUND * .9f);
    return (SPEED_OF_SOUND - vl) / (SPEED_OF_SOUND - vs);
}
}

static float dbToGain(float db) { return powf(10.f, -db / 20.f); }
// Diese Erweiterungen fehlen in der Importbibliothek und werden zur Laufzeit geholt
static ALCboolean reopenDevice(ALCdevice* d, const ALCint* a) {
    auto f = (LPALCREOPENDEVICESOFT)alcGetProcAddress(d, "alcReopenDeviceSOFT"); return f ? f(d, nullptr, a) : ALC_FALSE;
}
static ALCboolean resetDevice(ALCdevice* d, const ALCint* a) {
    auto f = (LPALCRESETDEVICESOFT)alcGetProcAddress(d, "alcResetDeviceSOFT"); return f ? f(d, a) : ALC_FALSE;
}

bool SpatialAudio::init(bool loopback) {
    loopback_ = loopback;
    std::vector<ALCint> attr = {ALC_HRTF_SOFT, ALC_TRUE, ALC_MONO_SOURCES, MAX_VOICES, ALC_STEREO_SOURCES, 8, ALC_MAX_AUXILIARY_SENDS, 1};
    if (loopback) {
        dev_ = alcLoopbackOpenDeviceSOFT(nullptr);
        attr.insert(attr.end(), {ALC_FORMAT_CHANNELS_SOFT, ALC_STEREO_SOFT, ALC_FORMAT_TYPE_SOFT, ALC_FLOAT_SOFT, ALC_FREQUENCY, 44100});
    } else dev_ = alcOpenDevice(nullptr);
    if (!dev_) { logLine("Audio: kein Ausgabegeraet, Spiel laeuft stumm"); return false; }
    attr.push_back(0);
    ctx_ = alcCreateContext(dev_, attr.data());
    if (!ctx_ || !alcMakeContextCurrent(ctx_)) { shutdown(); return false; }

    alDistanceModel(AL_INVERSE_DISTANCE_CLAMPED);
    alSpeedOfSound(spatial::SPEED_OF_SOUND);
    alDopplerFactor(1.f);
    alListenerf(AL_METERS_PER_UNIT, 1.f);

    efx_ = alcIsExtensionPresent(dev_, "ALC_EXT_EFX");
    if (efx_) { // Nachhall eines offenen, nassen Hafengelaendes zwischen Blechwaenden
        alGenEffects(1, &reverb_); alEffecti(reverb_, AL_EFFECT_TYPE, AL_EFFECT_EAXREVERB);
        alEffectf(reverb_, AL_EAXREVERB_DENSITY, 1.f); alEffectf(reverb_, AL_EAXREVERB_DIFFUSION, .55f);
        alEffectf(reverb_, AL_EAXREVERB_GAIN, .32f); alEffectf(reverb_, AL_EAXREVERB_GAINHF, .45f);
        alEffectf(reverb_, AL_EAXREVERB_DECAY_TIME, 1.9f); alEffectf(reverb_, AL_EAXREVERB_DECAY_HFRATIO, .5f);
        alEffectf(reverb_, AL_EAXREVERB_REFLECTIONS_GAIN, .4f); alEffectf(reverb_, AL_EAXREVERB_REFLECTIONS_DELAY, .045f);
        alEffectf(reverb_, AL_EAXREVERB_LATE_REVERB_GAIN, .7f); alEffectf(reverb_, AL_EAXREVERB_LATE_REVERB_DELAY, .06f);
        alEffectf(reverb_, AL_EAXREVERB_ECHO_TIME, .19f); alEffectf(reverb_, AL_EAXREVERB_ECHO_DEPTH, .25f);
        alGenAuxiliaryEffectSlots(1, &slot_); alAuxiliaryEffectSloti(slot_, AL_EFFECTSLOT_EFFECT, reverb_);
    }
    for (int i = 0; i < MAX_VOICES; i++) {
        Voice v; alGenSources(1, &v.src);
        if (alGetError() != AL_NO_ERROR) break;
        if (efx_) {
            alGenFilters(1, &v.filter); alFilteri(v.filter, AL_FILTER_TYPE, AL_FILTER_LOWPASS);
            alGenFilters(1, &v.sendFilter); alFilteri(v.sendFilter, AL_FILTER_TYPE, AL_FILTER_LOWPASS);
        }
        voices_.push_back(v);
    }
    logLine("Audio: " + deviceName() + ", HRTF " + (hrtfActive() ? "an" : "aus") + ", " + std::to_string(voices_.size()) + " Stimmen");
    return true;
}
void SpatialAudio::shutdown() {
    for (auto& v : voices_) { alDeleteSources(1, &v.src); if (efx_) { alDeleteFilters(1, &v.filter); alDeleteFilters(1, &v.sendFilter); } }
    voices_.clear();
    if (slot_) alDeleteAuxiliaryEffectSlots(1, &slot_);
    if (reverb_) alDeleteEffects(1, &reverb_);
    slot_ = reverb_ = 0;
    alcMakeContextCurrent(nullptr);
    if (ctx_) alcDestroyContext(ctx_);
    if (dev_) alcCloseDevice(dev_);
    ctx_ = nullptr; dev_ = nullptr;
}
Sound SpatialAudio::createSound(const std::vector<float>& s, int ch, int rate) {
    Sound r; r.seconds = float(s.size() / ch) / rate;
    if (!ctx_) return r;
    std::vector<int16_t> d(s.size());
    for (size_t i = 0; i < s.size(); i++) d[i] = (int16_t)(clampf(s[i], -1, 1) * 32767);
    alGenBuffers(1, &r.buffer);
    alBufferData(r.buffer, ch == 2 ? AL_FORMAT_STEREO16 : AL_FORMAT_MONO16, d.data(), (ALsizei)(d.size() * 2), rate);
    return r;
}
SpatialAudio::Voice* SpatialAudio::find(VoiceId id) {
    size_t i = (id & 255); if (!id || i == 0 || i > voices_.size()) return nullptr;
    Voice& v = voices_[i - 1]; return v.used && (v.gen & 0xFFFFFF) == (id >> 8) ? &v : nullptr;
}
const SpatialAudio::Voice* SpatialAudio::find(VoiceId id) const { return const_cast<SpatialAudio*>(this)->find(id); }
float SpatialAudio::estimate(const PlayParams& p, vec3 pos) const {
    return p.relative ? p.gain : p.gain * spatial::distanceGain(length(pos - lis_.pos), p.refDist, p.maxDist, p.rolloff);
}
// Freie Stimme suchen, sonst die unwichtigste (Prioritaet, dann Hoerbarkeit) verdraengen
int SpatialAudio::allocate(int prio, float aud) {
    int worst = -1; float ws = 1e9f;
    for (int i = 0; i < (int)voices_.size(); i++) {
        Voice& v = voices_[i];
        if (!v.used) return i;
        if (v.p.loop) continue;
        float s = v.p.priority * 10.f + estimate(v.p, v.pos);
        if (s < ws) { ws = s; worst = i; }
    }
    return ws < prio * 10.f + aud ? worst : -1;
}
VoiceId SpatialAudio::play(const Sound& s, vec3 pos, vec3 vel, const PlayParams& p) {
    if (!ctx_ || !s.buffer) return 0;
    float aud = estimate(p, pos);
    if (!p.loop && aud < .004f) return 0;
    int i = allocate(p.priority, aud); if (i < 0) return 0;
    Voice& v = voices_[i];
    alSourceStop(v.src); alSourcei(v.src, AL_BUFFER, 0);
    v.used = v.fresh = true; v.gen++; v.pos = pos; v.vel = vel; v.p = p; v.relative = p.relative; v.occDb = v.occTarget = 0;
    if (!(v.gen & 0xFFFFFF)) v.gen++;
    alSourcei(v.src, AL_BUFFER, s.buffer);
    alSourcei(v.src, AL_LOOPING, p.loop);
    alSourcei(v.src, AL_SOURCE_RELATIVE, p.relative);
    alSourcef(v.src, AL_PITCH, p.pitch); alSourcef(v.src, AL_GAIN, p.gain); alSourcef(v.src, AL_MAX_GAIN, 4.f);
    alSourcef(v.src, AL_REFERENCE_DISTANCE, p.refDist); alSourcef(v.src, AL_MAX_DISTANCE, p.maxDist);
    alSourcef(v.src, AL_ROLLOFF_FACTOR, p.relative ? 0.f : p.rolloff);
    vec3 rel = p.relative ? pos : vec3(pos), rv = p.relative ? vec3() : vel;
    alSource3f(v.src, AL_POSITION, rel.x, rel.y, rel.z); alSource3f(v.src, AL_VELOCITY, rv.x, rv.y, rv.z);
    if (efx_) alSourcef(v.src, AL_AIR_ABSORPTION_FACTOR, p.relative ? 0.f : 1.5f);
    return ((v.gen & 0xFFFFFF) << 8) | uint32_t(i + 1); // gestartet wird in update(), dann stimmt die Occlusion ab dem ersten Sample
}
VoiceId SpatialAudio::play2D(const Sound& s, float gain, float pitch, bool loop) {
    PlayParams p; p.gain = gain; p.pitch = pitch; p.loop = loop; p.relative = true; p.priority = 5;
    return play(s, {}, {}, p);
}
void SpatialAudio::move(VoiceId id, vec3 pos, vec3 vel) {
    if (Voice* v = find(id)) {
        v->pos = pos; v->vel = vel;
        alSource3f(v->src, AL_POSITION, pos.x, pos.y, pos.z); alSource3f(v->src, AL_VELOCITY, vel.x, vel.y, vel.z);
    }
}
void SpatialAudio::setGain(VoiceId id, float g) { if (Voice* v = find(id)) { v->p.gain = g; alSourcef(v->src, AL_GAIN, g); } }
void SpatialAudio::setPitch(VoiceId id, float g) { if (Voice* v = find(id)) alSourcef(v->src, AL_PITCH, g); }
void SpatialAudio::stop(VoiceId id) { if (Voice* v = find(id)) { alSourceStop(v->src); v->used = false; } }
bool SpatialAudio::playing(VoiceId id) const { return find(id) != nullptr; }

// Fuenf Strahlen: direkt, seitlich versetzt und ueber die Kante. Ist nur ein Teil verdeckt, kommt
// entsprechend mehr Energie durch - so blendet der Klang weich, wenn etwas hinter einer Kante hervortritt.
float SpatialAudio::probe(vec3 src, const OcclusionQuery& occ) const {
    vec3 d = src - lis_.pos; float dist = length(d);
    if (dist < .3f) return 0;
    vec3 side = normalize(cross(d, vec3(0, 1, 0)));
    const vec3 off[5] = {{0, 0, 0}, side * .9f, side * -.9f, side * .45f, {0, 1.3f, 0}};
    const float w[5] = {.4f, .13f, .13f, .14f, .2f};
    float energy = 0;
    for (int i = 0; i < 5; i++) energy += w[i] * powf(10.f, -std::min(occ(lis_.pos, src + off[i]), 60.f) / 10.f);
    return -10.f * log10f(std::max(energy, 1e-4f)); // 0..40 dB
}
void SpatialAudio::applyFilters(Voice& v) {
    if (!efx_) { alSourcef(v.src, AL_GAIN, v.p.gain * dbToGain(v.occDb * .6f)); return; }
    // Waende schlucken Hoehen staerker als Tiefen: GAIN faellt mit 0.4x, GAINHF zusaetzlich mit 0.9x der dB
    float g = dbToGain(v.occDb * .4f), hf = dbToGain(v.occDb * .9f) * mix(1.f, .06f, muffle_);
    alFilterf(v.filter, AL_LOWPASS_GAIN, g * mix(1.f, .55f, muffle_)); alFilterf(v.filter, AL_LOWPASS_GAINHF, std::max(hf, .003f));
    alSourcei(v.src, AL_DIRECT_FILTER, v.filter);
    // Der Hall gelangt um Hindernisse herum und wird deshalb schwaecher gedaempft
    bool send = !v.p.relative || v.p.priority >= 8;
    alFilterf(v.sendFilter, AL_LOWPASS_GAIN, dbToGain(v.occDb * .15f)); alFilterf(v.sendFilter, AL_LOWPASS_GAINHF, dbToGain(v.occDb * .3f));
    alSource3i(v.src, AL_AUXILIARY_SEND_FILTER, send ? (ALint)slot_ : AL_EFFECTSLOT_NULL, 0, v.sendFilter);
}
void SpatialAudio::update(const Listener& l, float dt, const OcclusionQuery& occ) {
    lis_ = l;
    if (!ctx_) return;
    if (!loopback_ && (reconnect_ += dt) > 2.f) { // Kopfhoerer abgezogen? Neues Standardgeraet uebernehmen
        reconnect_ = 0; ALCint c = 1; alcGetIntegerv(dev_, ALC_CONNECTED, 1, &c);
        if (!c) { ALCint a[] = {ALC_HRTF_SOFT, hrtf_ ? ALC_TRUE : ALC_FALSE, 0}; reopenDevice(dev_, a); }
    }
    alcSuspendContext(ctx_);
    float ori[6] = {l.forward.x, l.forward.y, l.forward.z, l.up.x, l.up.y, l.up.z};
    alListener3f(AL_POSITION, l.pos.x, l.pos.y, l.pos.z); alListener3f(AL_VELOCITY, l.vel.x, l.vel.y, l.vel.z); alListenerfv(AL_ORIENTATION, ori);
    int n = (int)voices_.size();
    for (int i = 0; i < n; i++) {
        Voice& v = voices_[i]; if (!v.used) continue;
        if (!v.fresh) {
            ALint st; alGetSourcei(v.src, AL_SOURCE_STATE, &st);
            if (st == AL_STOPPED) { v.used = false; continue; }
        }
        if (!v.relative && occ && (v.fresh || (i + rr_) % 4 == 0)) v.occTarget = probe(v.pos, occ); // reihum: jede Stimme alle 4 Bilder
        v.occDb = v.fresh ? v.occTarget : damp(v.occDb, v.occTarget, 9.f, dt);
        applyFilters(v);
        if (v.fresh) { alSourcePlay(v.src); v.fresh = false; }
    }
    rr_++;
    alcProcessContext(ctx_);
}
void SpatialAudio::setMaster(float g) { if (ctx_) alListenerf(AL_GAIN, g); }
void SpatialAudio::setPaused(bool p) {
    if (!ctx_ || p == paused_) return;
    paused_ = p;
    for (auto& v : voices_) if (v.used && !v.fresh) {
        ALint st; alGetSourcei(v.src, AL_SOURCE_STATE, &st);
        if (p && st == AL_PLAYING) alSourcePause(v.src);
        if (!p && st == AL_PAUSED) alSourcePlay(v.src);
    }
}
bool SpatialAudio::setHrtf(bool on) {
    hrtf_ = on; if (!ctx_ || loopback_) return false;
    ALCint a[] = {ALC_HRTF_SOFT, on ? ALC_TRUE : ALC_FALSE, 0};
    return resetDevice(dev_, a);
}
bool SpatialAudio::hrtfActive() const { ALCint h = 0; if (dev_) alcGetIntegerv(dev_, ALC_HRTF_SOFT, 1, &h); return h != 0; }
std::string SpatialAudio::deviceName() const {
    if (!dev_) return "kein Geraet";
    const char* s = alcGetString(dev_, loopback_ ? ALC_DEVICE_SPECIFIER : ALC_ALL_DEVICES_SPECIFIER); return s ? s : "?";
}
std::vector<SpatialAudio::DebugVoice> SpatialAudio::debugVoices() const {
    std::vector<DebugVoice> r;
    for (auto& v : voices_) if (v.used && !v.relative) {
        auto p = spatial::toPolar(lis_, v.pos);
        r.push_back({v.pos, estimate(v.p, v.pos), v.occDb, p.azimuth, p.distance, spatial::dopplerRatio(lis_, v.pos, v.vel)});
    }
    return r;
}
void SpatialAudio::renderLoopback(float* o, int f) { alcRenderSamplesSOFT(dev_, o, f); }
