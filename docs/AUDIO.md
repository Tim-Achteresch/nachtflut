# 3D-Audio in NACHTFLUT

Code: `src/engine/spatial_audio.h` und `.cpp`, Bibliothek: OpenAL Soft.

## Vom Weltpunkt zum Ohr

Gegeben: Hörerposition **L**, Blickrichtung **f**, Oben-Vektor **u₀**, Quelle **S**.

1. **Verschieben:** `d = S - L`. Der Hörer liegt damit im Ursprung.
2. **Drehen:** Achsen des Kopfes bilden, `r = normalize(f × u₀)` und `u = r × f`. Dann `lokal = (d·r, d·u, d·f)`, also rechts, oben, vorne.
3. **Winkel:** `Azimut = atan2(rechts, vorne)`, `Elevation = asin(oben / |d|)`.

Beispiel: Hörer in (0,0,0), Blick nach -Z, Quelle in (5,0,0). `lokal = (5,0,0)`, Azimut = +90°, also genau rechts.

## HRTF

Kopf und Ohrmuscheln verändern Schall je nach Richtung. Eine HRTF enthält dafür pro Richtung ein Filterpaar für linkes und rechtes Ohr. Die Winkel wählen das Filter, OpenAL Soft faltet damit das Monosignal. So entstehen Laufzeitunterschied (bis etwa 0,7 ms), Pegelunterschied und die Klangfärbung für vorne, hinten, oben und unten. Quellen müssen dafür mono sein. HRTF wirkt nur über Kopfhörer richtig.

## Entfernung

`Gain = ref / (ref + rolloff * (|d| - ref))`, begrenzt auf den Bereich ref bis max. Dazu kommt Luftdämpfung der Höhen.

## Occlusion

Fünf Strahlen laufen vom Hörer zur Quelle: direkt, dreimal seitlich versetzt und einmal über die Kante. `World::soundLoss` summiert je Strahl die Dämpfung aller durchquerten Wände in dB, abhängig von Material und Weg im Material. Die gewichtete Energie ergibt einen Wert von 0 bis 40 dB. Er steuert ein Tiefpassfilter: Höhen fallen stärker als Tiefen, der Hall am wenigsten. Jede Stimme wird alle vier Bilder neu geprüft und weich nachgeführt.

## Doppler

`f' = f * (c - v_L·u) / (c - v_S·u)`, mit `u = normalize(L - S)` und `c = 343,3 m/s`. Bewegt sich die Quelle auf den Hörer zu, ist `v_S·u` positiv und der Ton steigt. Bei 40 m/s werden aus 1000 Hz rund 1132 Hz, beim Entfernen rund 896 Hz. Im Spiel am besten bei der Versorgungsdrohne zu hören.

## Verwendung

```cpp
SpatialAudio audio;
audio.init();
Sound s = audio.createSound(samples, 1);          // 1 = mono
PlayParams p; p.refDist = 3; p.loop = true;
VoiceId v = audio.play(s, position, velocity, p);

// jedes Bild
audio.move(v, position, velocity);
audio.update(listener, dt, [&](vec3 a, vec3 b) { return world.soundLoss(a, b); });
```

F3 zeigt im Spiel Azimut, Entfernung, Wanddämpfung und Doppler aller Stimmen an.
