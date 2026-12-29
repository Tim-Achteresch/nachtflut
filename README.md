# NACHTFLUT

Ein Ego-Survival-Shooter für Windows mit eigener C++-Engine. Die Stadt Brackhaven ist gefallen. Du schlägst dich zum Hafen durch, erreichst ein Schiff vor der Küste und suchst mit der Forscherin Mara Lindqvist nach einem Heilmittel. Welt, Namen, Figuren, Waffen und Fahrzeuge sind eigene Entwürfe.

![Horde in der Festung](docs/bilder/horde.jpg)

## Herunterladen und starten

1. Unter [Releases](https://github.com/Tim-Achteresch/nachtflut/releases/latest) die Datei `Nachtflut-Setup-….exe` laden.
2. Doppelklick, dem Installationsmenü folgen, fertig. Administratorrechte sind nicht nötig, ein vorhandener Spielstand bleibt erhalten.

Entfernen lässt sich das Spiel wie jedes Programm in den Windows-Einstellungen unter „Apps".

Benötigt Windows 10/11 und eine Grafikkarte mit OpenGL 4.5. Kopfhörer empfohlen. Die Dateien sind von Tim Achteresch signiert, aber mit einem selbst erstellten Zertifikat. Windows kennt es nicht und kann deshalb vor dem ersten Start warnen.

Beim ersten Start packt das Spiel seine Texturen (etwa 700 MB in `%LOCALAPPDATA%\Nachtflut\texturen`). Das dauert einmalig länger, danach geht es in wenigen Sekunden.

## Inhalt

- **Kampagne:** 7 Kapitel mit 18 Aufträgen, vier Schwierigkeitsgrade.
- **Fünf Karten:** Brackhaven (Stadt, Hafen, Schiff, Insel), Tempelberg Akari, Festung Qarn, Winterhafen Norrsund und Sperrzone Vier. Über 180 begehbare Innenräume.
- **Endlosmodus** mit Wellen und Bestwert.
- **Online zu viert** mit Code, eigener Figur und gegenseitigem Aufhelfen.
- **Elf Waffen**, dazu Machete, Granaten, Schutzweste und Geschützturm aus der Werkstatt.
- **Fahrzeuge:** aufbrechen, durchsuchen, fahren. Auf jeder Karte steht ein roter Sportwagen mit Carbonteilen, auf der Karte rot markiert.
- **Infizierte:** Läufer, Heuler und Koloss. Sie jagen auch Zivilisten, und wer gebissen wird, steht wieder auf.
- **Freies Spiel mit Admin-Menü (F10):** Nach deiner Zustimmung enden die Aufträge. Danach stehen Unverwundbarkeit, Fliegen, alle Waffen, Fahrzeuge, Reisen und mehr offen. Online ist es gesperrt.
- **Anzeige:** Minimap, Karte, Kompass, Tacho. Tasten, Grafik und Ton sind einstellbar.

| | |
|---|---|
| ![Sperrzone Vier](docs/bilder/sperrzone.jpg) | ![Tempelberg Akari](docs/bilder/tempel.jpg) |
| ![Winterhafen Norrsund](docs/bilder/winter.jpg) | ![Sportwagen](docs/bilder/sportwagen.jpg) |

## Steuerung

Alle Tasten in der Tabelle bis „Karte" lassen sich in den Einstellungen umlegen.

| Taste | Aktion |
|---|---|
| WASD, Umschalt, Leertaste, Strg | Laufen, Sprinten, Springen (im Auto Handbremse), Ducken |
| R, V, G, F | Nachladen, Nahkampf, Granate, Taschenlampe |
| E | Benutzen, aufbrechen, einsteigen, aufhelfen; bei Arbeiten halten |
| M | Karte |
| Maus links / rechts | Schießen / Zielen |
| 1 bis 0, Mausrad | Waffe wechseln |
| Enter | Nächsten Auftrag oder nächste Welle sofort starten |
| F10 | Freies Spiel und Admin |
| F11, Esc | Vollbild, Pause |

## Online spielen

Einer eröffnet das Spiel und gibt den kurzen Code weiter, bis zu drei andere treten damit bei. Die Verbindung läuft über die Epic Online Services: kein Konto, keine Router-Einstellung. Vor der ersten Verbindung fragt das Spiel nach deiner Zustimmung. Was dabei übertragen wird, steht in [NUTZUNG.txt](NUTZUNG.txt).

Mitspieler sehen deine Internetadresse nicht. Alle brauchen dieselbe Version des Spiels.

**Ohne Epic:** Mit „Verbindung: direkt" verbinden sich die Rechner ohne Server. Ist Epic beim Eröffnen nicht erreichbar, wechselt das Spiel von selbst dorthin. Dann gilt:

- **Der Code enthält die Internetadresse des Gastgebers.** Gib ihn nur an Leute weiter, denen du vertraust.
- Das Spiel versucht, den Anschluss am Router selbst freizugeben (UPnP). Erlaubt der Router das nicht, muss der angezeigte UDP-Port von Hand freigegeben werden. An manchen Anschlüssen ohne eigene IPv4-Adresse klappt es nur im selben Netz oder über ein VPN.
- Windows fragt beim ersten Mal nach einer Freigabe in der Firewall.

Der Spielstand der Kampagne wird beim Gastgeber gespeichert.

## Bauen

Visual Studio Build Tools 2022 mit C++ installieren, dann:

    powershell -ExecutionPolicy Bypass -File build.ps1

Das SDK der Epic Online Services gehört nicht zum Projekt. Ohne es entsteht eine Fassung nur mit direkter Verbindung. Mit eigenem Epic-Entwicklerkonto: `SDK` und `ThirdPartyNotices` aus dem C SDK nach `third_party/eos` legen und dort `keys.h` mit `EOS_PRODUCT`, `EOS_SANDBOX`, `EOS_DEPLOY`, `EOS_CLIENT` und `EOS_SECRET` anlegen.

Installationsdatei bauen (mit [Inno Setup 6.7](https://jrsoftware.org/isinfo.php)):

    powershell -ExecutionPolicy Bypass -File tools\setup\setup.ps1 -Inno <Ordner von Inno Setup>

## Aufbau

| Pfad | Inhalt |
|---|---|
| `src/engine/spatial_audio.*` | 3D-Audio: HRTF, Occlusion, Doppler, Hall, siehe [docs/AUDIO.md](docs/AUDIO.md) |
| `src/engine/renderer.*`, `shaders.h` | Deferred PBR, Schatten, Volumennebel, Spiegelungen, SSAO, Bloom |
| `src/engine/net.*` | Direkte Verbindung über UDP |
| `src/engine/assets.*`, `blockpack.h` | Modelle, Texturen und deren Kompression |
| `src/game/world.*`, `city.cpp`, `maps.cpp`, `bastion.cpp` | Karten, Kollision, Wegfindung |
| `src/game/zombies.*`, `ragdoll.*` | Infizierte, Zivilisten, Fallphysik |
| `src/game/missions.cpp` | Kampagne, Werkstatt, Fahren |
| `src/game/coop.cpp` | Online-Spiel |
| `src/game/hud.cpp`, `ui_game.cpp`, `screens.cpp`, `admin.cpp` | Anzeige und Menüs |
| `tools/` | Umwandlung der Fremddaten (Node.js) |

## Tests

    dist\Nachtflut.exe --test-audio
    dist\Nachtflut.exe --capture <ordner> <teil>

`--test-audio` misst am berechneten Kopfhörersignal, ob Ortung, Wanddämpfung und Doppler stimmen. `--capture` spielt unsichtbar und schreibt Bilder und Messwerte, zum Beispiel `lauf1` bis `lauf18` (ganze Aufträge), `pfade0` bis `pfade4` (Wege), `raeume`, `netz`, `gross`.

## Fremdbestandteile

- Texturen, Einrichtung und Modelle: Poly Haven (CC0)
- Grundkörper, Kleidung und Haare: MakeHuman (CC0), für das Spiel umgeformt und neu eingefärbt
- Schussgeräusche: Free Firearm Sound Library (CC0), bearbeitet
- OpenAL Soft 1.25.2 (LGPL, als DLL eingebunden, Lizenz in `third_party/openal`)
- OpenGL-Header der Khronos Group
- Epic Online Services SDK 1.20.1.3 (Epic Games, nur in der fertigen ZIP; Hinweise in `Epic-Hinweise.txt`)

Übrige Klänge und Musik erzeugt das Programm selbst.
