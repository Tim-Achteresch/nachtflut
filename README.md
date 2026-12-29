# NACHTFLUT

Ein Ego-Survival-Shooter für Windows mit eigener C++-Engine. Pier 9 ist abgeriegelt, du bist noch drin. Repariere das Funkgerät, bring den Strom zurück und halte durch, bis das Boot kommt. Welt, Name, Figuren und Waffen sind eigene Entwürfe.

![Horde am Kai](docs/bilder/kai.jpg)

## Starten

`dist\Nachtflut.exe`. `OpenAL32.dll` und der Ordner `assets` müssen daneben liegen. Benötigt Windows 10/11 und eine Grafikkarte mit OpenGL 4.5. Kopfhörer empfohlen.

## Inhalt

- **Kampagne mit sechs Aufträgen:** Ankunft, Funkstille, Vorräte, Strom, Sprengung, Abholung. Der Stand wird gespeichert.
- **Endlosmodus** mit Wellen und Bestwert.
- **Fünf Waffen:** FALKE 9 (Pistole), WESPE MP, MARDER 556 (Gewehr), BRANDUNG 12 (Schrotflinte), RAMMBOCK (Raketenwerfer). Dazu Machete und Granaten.
- **Werkstatt:** Waffen, Munition, Verbesserungen, Schutzweste und Geschützturm gegen Schrott.
- **Sieben begehbare Häuser** und ein Hafen.
- **Gegner:** Läufer, Heuler (treibt andere an) und Koloss.

## Bauen

Visual Studio Build Tools 2022 mit C++ installieren, dann:

    powershell -ExecutionPolicy Bypass -File build.ps1

## Steuerung

| Taste | Aktion |
|---|---|
| WASD, Umschalt, Leertaste, Strg/C | Laufen, Sprinten, Springen, Ducken |
| Maus links / rechts | Schießen / Zielen |
| 1 bis 5, Mausrad | Waffe wechseln |
| R, V, G, F | Nachladen, Machete, Granate, Taschenlampe |
| E | Benutzen, bei Arbeiten halten |
| Enter | Nächsten Auftrag oder nächste Welle sofort starten |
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
| `src/game/game.*` | Spielablauf, Waffen, Wellen |
| `src/game/missions.cpp` | Aufträge, Werkstatt, Funksprüche |
| `src/game/viewmodel.*` | Waffenmodelle, Hände, Animationen |
| `src/game/ui_game.cpp` | Anzeige und Menüs |
| `tools/` | Umwandlung der Fremddaten (Node.js) |

## Tests

    dist\Nachtflut.exe --test-audio
    dist\Nachtflut.exe --capture <ordner> menue     (auch: horde, waffen, figuren, welt, aktion, tod, format, wege, spiel1 bis spiel6, balance1 bis balance9)

`--test-audio` misst am berechneten Kopfhörersignal, ob Ortung, Wanddämpfung und Doppler stimmen. `--capture` spielt unsichtbar und schreibt Bilder und Messwerte.

## Fremdbestandteile

- Texturen und Einrichtungsgegenstände: Poly Haven (CC0)
- Grundkörper, Kleidung und Haare: MakeHuman (CC0), für das Spiel umgeformt und neu eingefärbt
- OpenAL Soft 1.25.2 (LGPL, als DLL eingebunden, Lizenz in `third_party/openal`)
- OpenGL-Header der Khronos Group

Waffen, Welt, Klänge und Musik erzeugt das Programm selbst.
