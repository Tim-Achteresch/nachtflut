// Einstieg. Ohne Parameter startet das Spiel.
//   --test-audio        prueft HRTF, Occlusion und Doppler messbar ueber ein Loopback-Geraet
//   --capture <ordner> <menue|horde|nah|balance1..9>  spielt unsichtbar automatisch und schreibt Bilder und Messwerte
#include "game/game.h"
#include "engine/synth.h"
#include <memory>
#include <cstdio>

extern "C" { __declspec(dllexport) DWORD NvOptimusEnablement = 1; __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1; }

static int testAudio() {
    gQuiet = true; SpatialAudio a; if (!a.init(true)) { logLine("Loopback nicht verfuegbar"); return 1; }
    int bad = 0; auto check = [&](const char* n, bool ok, float v) { char b[200]; snprintf(b, sizeof b, "%s  %-52s %.4f", ok ? "OK    " : "FEHLER", n, v); logLine(b); bad += !ok; };
    Listener l; auto pr = spatial::toPolar(l, {5, 0, 0}); check("Azimut rechts = +90 Grad", fabsf(pr.azimuth - PI / 2) < 1e-3f, pr.azimuth * 180 / PI); pr = spatial::toPolar(l, {0, 3, -3}); check("Elevation vorne oben = 45 Grad", fabsf(pr.elevation - PI / 4) < 1e-3f, pr.elevation * 180 / PI);
    check("Doppler Annaeherung 30 m/s", fabsf(spatial::dopplerRatio(l, {0, 0, -50}, {0, 0, 30}) - 343.3f / 313.3f) < 1e-3f, spatial::dopplerRatio(l, {0, 0, -50}, {0, 0, 30})); check("HRTF aktiv", a.hrtfActive(), a.hrtfActive());
    Rng r(3); std::vector<float> noise(44100), tone(88200); for (auto& v : noise) v = r.range(-.5f, .5f); for (size_t i = 0; i < tone.size(); i++) tone[i] = .5f * sinf(2 * PI * 1000 * i / 44100.f); Sound sn = a.createSound(noise, 1), st = a.createSound(tone, 1);
    struct M { float L, R, hf, freq; int itd; };
    auto measure = [&](const Sound& s, vec3 p, vec3 v, float db) { PlayParams q; q.loop = true; VoiceId id = a.play(s, p, v, q); std::vector<float> o(44100 * 2), chunk(1024 * 2); size_t w = 0; for (int i = 0; i < 60; i++) { a.update(l, 1024 / 44100.f, [=](vec3, vec3) { return db; }); a.renderLoopback(chunk.data(), 1024); if (i >= 16) for (float c : chunk) if (w < o.size()) o[w++] = c; } a.stop(id); a.update(l, .1f, nullptr); for (int i = 0; i < 200; i++) a.renderLoopback(chunk.data(), 1024);
        M m{}; int n = (int)w / 2, z = 0; float pl = 0; for (int i = 1; i < n; i++) { float L = o[i * 2], R = o[i * 2 + 1], d = L - o[i * 2 - 2]; m.L += L * L; m.R += R * R; m.hf += d * d; if (pl <= 0 && L > 0) z++; pl = L; } m.hf /= m.L + 1e-12f; m.freq = z * 44100.f / n; float bc = -1; for (int k = -45; k <= 45; k++) { float c = 0; for (int i = 100; i < n - 100; i++) c += o[i * 2] * o[(i + k) * 2 + 1]; if (c > bc) { bc = c; m.itd = k; } } m.L = sqrtf(m.L / n); m.R = sqrtf(m.R / n); return m; };
    M R = measure(sn, {3, 0, 0}, {}, 0), L = measure(sn, {-3, 0, 0}, {}, 0), F = measure(sn, {0, 0, -3}, {}, 0), B = measure(sn, {0, 0, 3}, {}, 0), O = measure(sn, {0, 0, -3}, {}, 26);
    check("Quelle rechts: rechtes Ohr lauter (R/L)", R.R > R.L * 1.4f, R.R / R.L); check("Quelle links: linkes Ohr lauter (L/R)", L.L > L.R * 1.4f, L.L / L.R); check("Laufzeitunterschied rechts (Samples, R zuerst)", R.itd < -8, (float)R.itd); check("Laufzeitunterschied links (Samples, L zuerst)", L.itd > 8, (float)L.itd); check("Vorne: beide Ohren gleich (R/L)", fabsf(F.R / F.L - 1) < .15f, F.R / F.L); check("Vorne/hinten klingen verschieden (Hoehenanteil)", fabsf(F.hf / B.hf - 1) > .05f, F.hf / B.hf); check("Wand 26 dB: leiser (Pegel zu frei)", O.L < F.L * .5f, O.L / F.L); check("Wand 26 dB: dumpfer (Hoehenanteil zu frei)", O.hf < F.hf * .6f, O.hf / F.hf);
    M T0 = measure(st, {0, 0, -4}, {}, 0), T1 = measure(st, {0, 0, -4}, {0, 0, 40}, 0), T2 = measure(st, {0, 0, -4}, {0, 0, -40}, 0); check("Ton ruhend 1000 Hz", fabsf(T0.freq - 1000) < 5, T0.freq); check("Ton naehert sich 40 m/s: 1132 Hz", fabsf(T1.freq - 1131.9f) < 12, T1.freq); check("Ton entfernt sich 40 m/s: 896 Hz", fabsf(T2.freq - 895.6f) < 12, T2.freq);
    a.shutdown(); logLine(bad ? "AUDIO-TEST FEHLGESCHLAGEN" : "AUDIO-TEST BESTANDEN"); return bad;
}
static int run(int argc, wchar_t** argv) {
    std::wstring cap, part; for (int i = 1; i < argc; i++) { std::wstring a = argv[i]; if (a == L"--test-audio") return testAudio(); if (a == L"--capture" && i + 1 < argc) { cap = argv[++i]; if (i + 1 < argc) part = argv[++i]; } }
    bool test = !cap.empty(); gQuiet = test; auto pf = std::make_unique<Platform>(); auto rd = std::make_unique<Renderer>(); auto au = std::make_unique<SpatialAudio>(); auto ui = std::make_unique<Ui>(); auto g = std::make_unique<Game>(); if (!pf->create(L"Nachtflut", test ? 1920 : 1600, test ? 1080 : 900, test)) fatal("OpenGL 4.5 wird benoetigt. Bitte den Grafiktreiber aktualisieren.");
    if (!test) g->set.load(); pf->setVsync(!test); rd->init(); ui->init(); au->init(test); if (!test && g->set.fullscreen) pf->setFullscreen(true); if (test) { pf->width = 1920; pf->height = 1080; } rd->resize(pf->width, pf->height, g->set.scale); double t0 = pf->time(); g->init(*pf, *rd, *au, *ui); { char b[80]; snprintf(b, sizeof b, "Welt, Koerper und Klaenge erzeugt in %.2f s", pf->time() - t0); logLine(b); }
    if (test) { // Teile laufen unabhaengig und koennen parallel gestartet werden: menue, horde, nah, balance1..9
        CreateDirectoryW(cap.c_str(), nullptr); std::vector<unsigned char> px; std::vector<float> snd(2048); double sum = 0; int n = 0;
        auto step = [&](int frames) { for (int i = 0; i < frames; i++) { pf->pump(); double a = pf->time(); g->frame(1 / 60.f); if (!g->headless) { rd->present(*ui, false); glFinish(); } sum += pf->time() - a; n++; if (au->ok()) au->renderLoopback(snd.data(), 735); } };
        auto shot = [&](const wchar_t* name) { if (!g->headless) { rd->readPixels(px); writePng(cap + L"\\" + name + L".png", rd->width(), rd->height(), px.data()); } char b[80]; snprintf(b, sizeof b, "%.2f ms/Bild  ", n ? sum / n * 1000 : 0); logLine(b + g->stats()); sum = 0; n = 0; };
        // Ohne Bild vorspulen, dann ein paar Bilder zeichnen
        auto skip = [&](int frames) { g->headless = true; step(frames); g->headless = false; sum = 0; n = 0; step(20); };
        using S = Game::State;
        if (part == L"menue") { skip(300); shot(L"01_menu"); g->setState(S::Options); step(2); shot(L"02_optionen"); g->bot = true; g->botGod = 1; g->startRun(1); step(100); shot(L"03_start"); g->debugView({-9, 0, 30}, PI + .55f, .02f); step(1); shot(L"04_kai"); g->debugView({20, 0, -14}, .9f, .05f); step(1); shot(L"05_container"); g->setState(S::Shop); step(2); shot(L"06_shop"); g->setState(S::Pause); step(2); shot(L"07_pause"); g->zombies.list.clear(); g->setState(S::Win); skip(600); shot(L"08_sieg"); }
        if (part == L"horde") { g->bot = true; g->botGod = 1; g->startRun(8); skip(760); shot(L"10_horde_a"); skip(140); shot(L"11_horde_b"); g->debugWeapon(2); skip(160); shot(L"12_schrot"); g->debugWeapon(0); skip(160); shot(L"13_pistole"); step(120); shot(L"14_messung"); }
        if (part == L"nah") { Rng r(5); g->bot = false; g->botGod = 1; g->startRun(1); step(2); int k = 0; for (float x : {-1.5f, -.5f, .5f, 1.5f}) { g->zombies.spawn({x, 0, -4.5f}, k == 3 ? Kind::Howler : Kind::Runner, 1, r); auto& z = g->zombies.list.back(); z.pos = {x, 0, k == 1 ? 1.2f : .2f}; z.seed = .12f + k * .24f; k++; } g->zombies.spawn({0, 0, 0}, Kind::Brute, 1, r); g->zombies.list.back().pos = {-3, 0, -1.4f}; g->debugView({0, 0, 4.5f}, 0, -.05f); step(12); shot(L"20_nah"); step(60); shot(L"21_angriff"); }
        if (part.rfind(L"balance", 0) == 0) { g->debugSeed(part.back());  g->headless = g->bot = true; g->botGod = 0; g->startRun(1); for (int i = 0; i < 26 && g->state() == S::Play; i++) { step(600); shot(L""); } }
        int e = 0; for (GLenum x; (x = glGetError()) && e < 10; e++) logLine("GL-Fehler " + std::to_string(x)); au->shutdown(); return e;
    }
    double last = pf->time(); while (pf->pump() && !g->quit) { double now = pf->time(); float dt = clampf(float(now - last), 1e-4f, 1 / 20.f); last = now; if (!pf->focused && IsIconic(GetForegroundWindow())) Sleep(10); rd->resize(pf->width, pf->height, g->set.scale); g->frame(dt); rd->present(*ui, true); pf->swap(); }
    pf->captureMouse(false); g->set.save(); au->shutdown(); return 0;
}
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    if (AttachConsole(ATTACH_PARENT_PROCESS) && !GetFileType(GetStdHandle(STD_OUTPUT_HANDLE))) { FILE* f; freopen_s(&f, "CONOUT$", "w", stdout); } CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); int n; wchar_t** v = CommandLineToArgvW(GetCommandLineW(), &n); return run(n, v);
}
