# NACHTFLUT

Ein Ego-Survival-Shooter für Windows mit eigener C++-Engine. Im Sturm schwemmt die Flut leuchtende „Ertrunkene“ in den abgeriegelten Hafen „Pier 9“. Ziel: zehn Wellen bis zum Morgengrauen überstehen.

Welt, Figuren, Texturen, Klänge und Musik erzeugt das Programm beim Start selbst. Es gibt keine fremden Spieldaten.

## Starten

`dist\Nachtflut.exe`. Die Datei `OpenAL32.dll` muss daneben liegen. Benötigt Windows 10/11 und eine Grafikkarte mit OpenGL 4.5. Kopfhörer empfohlen.

## Bauen

Visual Studio Build Tools 2022 mit C++ installieren, dann:

    powershell -ExecutionPolicy Bypass -File build.ps1

## Steuerung

| Taste | Aktion |
|---|---|
| WASD, Umschalt, Leertaste, Strg/C | Laufen, Sprinten, Springen, Ducken |
| Maus links / rechts | Schießen / Zielen |
| R, G, F | Nachladen, Granate, Taschenlampe |
| 1 2 3, Mausrad | Waffe wechseln |
| E | Versorgungskiste öffnen (zwischen den Wellen) |
| Enter | Nächste Welle sofort starten |
| F3, F11, Esc | Audio-Anzeige, Vollbild, Pause |

## Aufbau

| Pfad | Inhalt |
|---|---|
| `src/engine/spatial_audio.*` | 3D-Audio: HRTF, Occlusion, Doppler, Hall, siehe [docs/AUDIO.md](docs/AUDIO.md) |
| `src/engine/synth.*` | Klangsynthese |
| `src/engine/renderer.*`, `shaders.h` | Deferred PBR, Schatten, Volumennebel, Spiegelungen, SSAO, Bloom |
| `src/engine/mesh.*` | Geometrie aus Bauteilen und Distanzfeldern |
| `src/game/world.*` | Hafen, Kollision, Schallwege, Flussfeld |
| `src/game/zombies.*` | Gegner: Körperbau, Animation, Hordenverhalten |
| `src/game/game.*` | Spielablauf, Waffen, Wellen, Oberfläche |

## Tests

    dist\Nachtflut.exe --test-audio
    dist\Nachtflut.exe --capture <ordner> menue     (auch: horde, nah, balance1 bis balance9)

`--test-audio` misst am berechneten Kopfhörersignal, ob Ortung, Wanddämpfung und Doppler stimmen. `--capture` spielt unsichtbar und schreibt Bilder und Messwerte.

## Fremdbestandteile

OpenAL Soft 1.25.2 (LGPL, als DLL eingebunden, Lizenz in `third_party/openal`), OpenGL-Header der Khronos Group.
