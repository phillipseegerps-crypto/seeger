# Vougeoder

Semi-modularer Kanal-Vocoder und Spektralprozessor als VST3 für Ableton Live unter Windows. Eigengebrauch.
Eigenes Design im Stil der Familie (wie Siggis Grandfather). Kein Nachbau eines bestimmten Geräts.

![Panel](docs/panel.png)

## Zwei Plugins aus einem Code

| Plugin | Sitzt auf | Träger | Modulator |
|---|---|---|---|
| **Vougeoder** (Instrument) | MIDI-Spur | interner Synth, per MIDI gespielt (8 Stimmen paraphon), oder Drone ohne MIDI | Sidechain (z. B. Gesangsspur) |
| **Vougeoder FX** (Effekt) | Spur mit dem Träger-Sound (Pad, Synth, Drums …) | die eigene Spur (SOURCE = EXT), alternativ interner Drone | Sidechain |

**Sofort hörbar (SOURCE = AUTO, Standard):** Ins Set ziehen und durchklicken reicht. Solange nichts angeschlossen ist, spricht eine **interne Stimme** (Vokale im Song-Tempo, LED „VOICE“), und der Träger läuft als **Drone**. Kommt echtes Signal an, tritt die Vorschau für diese Instanz dauerhaft zur Seite und das Preset arbeitet wie gedacht: Gesang am Sidechain ersetzt die interne Stimme, die erste MIDI-Note ersetzt den Drone, beim FX ersetzt Ton auf der Spur den internen Träger. SIDECHAIN = nur echter Sidechain (keine Vorschau), INTERNAL = immer die interne Stimme. Im Vorschau-Pfad gleicht eine Pegelautomatik die Presets aneinander an. Ein weicher Begrenzer ab −1 dBFS schützt immer vor Spitzen.

**In Ableton einrichten (Instrument):** Plugin auf eine MIDI-Spur legen. Im Geräte-Titel das Sidechain-Feld aufklappen und unter *Audio From* die Gesangsspur wählen. Dann Noten spielen und dazu singen bzw. den Gesang abspielen.

## Funktionsumfang

| Bereich | Inhalt |
|---|---|
| Spektrum | 10/16/20 Bänder (100 Hz–8 kHz, logarithmisch), 4-Pol-Bandpässe für Analyse und Synthese, Resonanz (Bandbreite), Spectral Shift ±2 Oktaven, Hüllkurvenfolger (Attack/Release), Hold (Spektrum einfrieren), Stereo-Spreizung (Bänder abwechselnd L/R) |
| Bandregler | 10 Fader mit 8-Segment-LED-Kette pro Band. Bei 16/20 Bändern werden sie interpoliert |
| Modi | **Vocoder:** Modulator formt den Träger. **Filterbank:** Bänder direkt über Fader, LFO-Sweep und CV, ganz ohne Modulator |
| Modulator | Eingangsverstärkung, Rauschsperre (Gate), Zischlaut-Durchreichung (S/T/F, Hochpass 5 kHz), Direktanteil, Quelle AUTO/SIDECHAIN/INTERNAL mit interner Sprechstimme |
| Träger | Saw / Pulse / Saw+Pulse mit zweitem, verstimmtem Oszillator, PW, Oktave, Rauschanteil, Mono mit Glide, ADSR, Drone mit fester Note |
| Modulation | LFO (Dreieck, Square, Saw, Ramp, S&H), frei oder Host-Sync, LFO → Shift, Filterbank-Sweep mit Breite |
| Ausgang | Träger direkt, Drive, Volume |
| Presets | Init + 63 in 6 Kategorien (Robot, Choir, Drums, Filterbank, FX, Techno). Pegel aufeinander abgestimmt. Wechsel im Plugin klickfrei. Eigene Presets als Datei (`.vgpreset`) |
| Bedienung | Shift-Drag = Feinjustage, Doppelklick = Default, Mausrad, Rechtsklick = MIDI-Learn (Instrument). Skalierung 100–200 % |

### Patchbay

Unter den Fadern liegen zwei Buchsenreihen wie bei einem Kanal-Vocoder:
- **ENV 1–10:** Ausgänge, die Hüllkurve jedes Bandes
- **VCA 1–10:** Eingänge, die Lautstärke jedes Synthese-Bandes

Jeder VCA ist **normal mit der eigenen Hüllkurve verbunden**. Ein Kabel ersetzt diese Verbindung, Herausziehen stellt sie wieder her. Dazu kommen **LEVEL** (Gesamtpegel des Modulators), **LFO** und der Eingang **SHIFT** (1 Oktave pro Einheit).

Beispiele (alle als Preset vorhanden):
- **Band Swap:** ENV 1 → VCA 10 … ENV 10 → VCA 1. Tiefe Stimmanteile öffnen hohe Bänder und umgekehrt.
- **Stutter Voice / Sixteenth Gate:** LFO (Square, Host-Sync 1/16) auf mehrere VCAs. Rhythmisch zerhackte Stimme.
- **Level Shift:** LEVEL → SHIFT. Lautere Stellen verschieben die Formanten nach oben.

Der Kabelzustand wird im Preset und in der Ableton-Session gespeichert.

## Build (Windows, MSVC)

Voraussetzungen: Visual Studio 2022 oder neuer (Desktopentwicklung mit C++), CMake ≥ 3.25, Git.

```powershell
cd seeger/vougeoder
cmake -B build -A x64
cmake --build build --config Release --parallel
```

Ergebnis:
- `build/Vougeoder_artefacts/Release/VST3/Vougeoder.vst3`
- `build/VougeoderFX_artefacts/Release/VST3/Vougeoder FX.vst3`

Beide Ordner nach `C:\Program Files\Common Files\VST3\` kopieren und in Ableton neu scannen.

**Ohne eigenen Build:** Jeder Push baut in GitHub Actions. Das Artefakt **Vougeoder-Windows-x64** enthält beide VST3 und das Standalone.

Abhängigkeiten per CMake FetchContent: JUCE 9.0.6, Catch2 3.16.1. MSVC-Runtime statisch gelinkt.

## Tests und Werkzeuge

| Ziel | Zweck |
|---|---|
| `SwTests` | 28 Catch2-Tests: Bandpass-Kurven, lückenlose Bandabdeckung, Selektivität, Pegelkalibrierung (10/16/20 Bänder, Resonanz), Shift, Hold, Rauschsperre, Zischlaute, Träger (Tonhöhe, Paraphonie, Glide), Filterbank-Sweep, Patchbay (Normalverbindung, Kreuz-Patch, LFO-Gating, Shift-CV), State/Kabel/MIDI-Learn, alle Presets ohne jeden Eingang sofort hörbar (beide Varianten), Vorschau-Pfad tritt bei echtem Signal zur Seite, interne Sprechstimme, klickfreier Presetwechsel, CPU |
| `SwLoadTest <plugin.vst3> 16 10 128` | lädt die VST3 16× wie eine DAW mit Sidechain-Signal und misst die Last |
| `SwRender panel.png [skalierung] [preset]` | rendert das Panel offscreen als PNG |

## Validierung (Stand dieses Builds)

| Prüfung | Ergebnis |
|---|---|
| Unit-Tests Linux (GCC 13) | 28/28 grün, zusätzlich unter AddressSanitizer + UBSan grün |
| pluginval 1.0.4, Strictness 10 inkl. GUI, Linux | SUCCESS für beide Varianten |
| Lasttest 16 Instanzen (Linux) | Instrument 1,6–1,8 % / FX 1,5 % pro Instanz, 99,9-%-Blockzeit 1,1–1,9 ms von 2,67 ms |
| CPU pro Instanz (Engine, ein Kern) | 10 Bänder/1 Stimme 0,8 % · 20 Bänder/8 Stimmen 1,8 % |
| Windows-CI (MSVC) | Build, Unit-Tests, Lasttest, pluginval bei jedem Push |
| Ableton Live | vom Nutzer getestet: läuft (30.11.2026). Rückmeldung „Presets ohne Signal stumm“ mit dem Vorschau-Pfad behoben |

### Ableton-Checkliste (manuell)

1. Beide Plugins erscheinen nach dem Scan (Instrument und Audio-Effekt).
2. Instrument auf eine MIDI-Spur legen, Sidechain auf eine Gesangsspur setzen, Preset „Classic Robot“, Akkord spielen. Die Stimme ist verständlich, und die LED-Ketten folgen dem Gesang.
3. Ohne gehaltene Taste ist nichts zu hören, auch keine S-Laute.
4. FX-Version auf eine Pad-Spur legen, Sidechain = Gesang. Das Pad „spricht“.
5. Kabel stecken (z. B. ENV 1 → VCA 10), Set speichern, Ableton neu starten. Das Kabel ist wieder da.
6. Presets durchklicken, während Ton läuft. Es knackt nicht.

## Bekannte Einschränkungen

- **Vorschau-Latch:** Hat eine Instanz einmal echtes Signal gesehen, bleibt sie dabei (bis zum Neuladen). Wer die interne Stimme später wieder will: SOURCE = INTERNAL.
- **Sidechain-Anzeige** für VST3-Instrumente hängt von der Live-Version ab. Falls Ableton beim Instrument keinen Sidechain anbietet, die FX-Version verwenden.
- **Ein Sidechain pro Plugin:** Beim Instrument ist er der Modulator. Ein externer Träger geht deshalb nur mit der FX-Version.
- **Presetwechsel über den Host** (Programmwechsel aus der DAW) schaltet sofort um, ohne Blende. Klickfrei ist der Wechsel im Plugin-Browser.
- **MIDI-Learn** nur in der Instrument-Version (Ableton leitet keine MIDI-Daten an Audio-Effekte).
- **Lizenz:** JUCE steht unter AGPLv3 oder kommerzieller Lizenz. Für Eigengebrauch ohne Weitergabe ist das unkritisch, vor Weitergabe oder Verkauf neu bewerten.

## Struktur

```
src/dsp/   FilterBank (Bänder, Hüllkurvenfolger), Carrier (paraphone Stimmen), VocoderEngine, Patch, LFO
src/gui/   Panel, Fader mit LED-Kette, Patchbay, Preset-Browser, eigene Schrift (aus Siggis Grandfather)
src/       Processor (Busse, Sidechain, State, MIDI, Presets), Editor
tests/     Catch2-Tests
tools/     Panel-Renderer, Lasttest
```
