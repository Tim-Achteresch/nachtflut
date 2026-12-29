// Klangsynthese: jedes Geraeusch des Spiels wird beim Start berechnet, es gibt keine Audiodateien.
#pragma once
#include <vector>
namespace synth {
using Buf = std::vector<float>;
constexpr int RATE = 44100;
enum class Gun { Pistol, Rifle, Shotgun, Turret };
Buf gunshot(Gun g, int seed);
Buf explosion();
Buf growl(int seed);
Buf attack(int seed);
Buf death(int seed);
Buf scream();
Buf footstep(int seed, bool wet);
Buf click(float freq, float len, float noise);
Buf reload();
Buf fleshHit(int seed);
Buf hurt();
Buf pickup();
Buf swish();
Buf radioBurst();
Buf foghorn();
Buf thunder(int seed);
Buf heartbeat();
Buf hum();          // Schleife: Generator
Buf engine();       // Schleife: Automotor
Buf drone();        // Schleife: Versorgungsdrohne
Buf rainStereo();   // Schleife, stereo
Buf wavesLoop();    // Schleife
Buf padStereo();    // Schleife, stereo: Grundstimmung
Buf pulseStereo();  // Schleife, stereo: Kampfpuls
}
