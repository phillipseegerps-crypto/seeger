# Siggis Grandfather

Monophoner, semi-modularer Analog-Synth als VST3-Instrument für Ableton Live unter Windows.
Eigengebrauch. Klangfokus: hypnotischer Low-End-Techno bei 137–144 BPM, also stabiler Sub, druckvoller Bass und Drive.

![Panel](docs/panel.png)

## Funktionsumfang

| Bereich | Inhalt |
|---|---|
| VCO 1/2 | Dreieck, Saw, Ramp, Pulse mit PW. Oktave 32'–2', Fine, OSC2 zusätzlich Semi. Hard Sync (OSC2 setzt OSC1 zurück), Glide |
| Mixer | OSC 1, OSC 2, Noise. Heiß gefahren übersteuert das den Filtereingang |
| Filter | 4-Pol-Ladder (24 dB/Okt.) als ZDF/TPT-Modell mit tanh-Sättigung, Resonanz bis zur Selbstoszillation, Keytracking, 1-Pol-Hochpass |
| ADSR / VCA | Analog wirkende exponentielle Hüllkurve, Env-Betrag auf Filter (bipolar) und VCA, Retrigger umschaltbar |
| LFO | Dreieck, Square, Saw, Ramp, Sample & Hold. Frei laufend oder Host-Sync (4/1 bis 1/32, triolisch, punktiert), phasenstarr zur Songposition |
| Output | Drive (asymmetrisch, im Oversampling), Federhall (algorithmisch, Stereo, Sub bleibt trocken), Volume, DC-Blocker |
| Arp/Seq | Up, Down, Up/Down, Random über 1–3 Oktaven. 16-Step-Sequencer (Pitch ±24, Gate, Länge, Swing, Gate-Länge, Legato), synchron zum Host |
| Utilities | Attenuator (bipolar, invertiert auch), Mult (1 → 2) |
| Oversampling | 1×/2×/4× umschaltbar. VCOs, Filter, VCA und Drive laufen im Oversampling |
| Presets | Init + 159 Presets in 10 Kategorien (Sub-Bass 20, Rumble 15, Sequenz 25, Perkussion 15, Drone 12, FX 12, Lead 15, Atmo 15, Pluck 15, Stab 15), User-Presets als Datei. Presetwechsel im Plugin klickfrei (5 ms Aus-/Einblende), eine gehaltene Taste klingt weiter |
| Bedienung | Shift-Drag = Feinjustage, Doppelklick = Default, Mausrad, Rechtsklick = MIDI-Learn. Skalierung 100–200 % |

### Patchbay

Die Patchbay hat 12 Ausgänge und 12 Eingänge. Die Buchsen sitzen in der Buchsenleiste der Sektion, zu der sie gehören (Ausgänge mit hellem Label). Jede Funktionsgruppe hat eine eigene Feldfarbe: Oxidgrün (VCOs), Rauchblau (Mixer), Terrakotta (Filter), Ocker (Hüllkurve/VCA/Output), Pflaume (Modulation). Ein gestecktes Kabel unterbricht die Normalverbindung des Eingangs, wie bei Semi-Modular-Hardware. Ziehst du das Kabel heraus, gilt wieder die Normalverbindung. Der Kabelzustand wird im Preset und in der Ableton-Session gespeichert.

| Eingang | Normalverbindung | Betrag/Skalierung |
|---|---|---|
| OSC1 PITCH, OSC2 PITCH | LFO | Regler PITCH MOD (bis 4 Oktaven, quadratisch) |
| OSC1 PW, OSC2 PW | – | ±45 % Pulsbreite |
| VCF IN | MIX | Audio-Eingang des Filters (z. B. nur OSC 2 oder Noise) |
| VCF MOD 1 | ENV | Regler ENV AMT (±7 Oktaven) |
| VCF MOD 2 | LFO | Regler LFO AMT (±4 Oktaven) |
| VCF RES | – | ±0,5 Resonanz |
| VCA CV | ENV | Regler ENV > VCA (0 = Drone) |
| LFO RATE | – | ±4 Oktaven |
| ATT IN, MULT IN | – | Utilities |

Ausgänge: OSC 1, OSC 2, NOISE, LFO, ENV, KB, VEL, GATE, MIX, ATT, MULT A, MULT B.
Audioquellen an Steuereingängen, etwa OSC 2 → VCF MOD für Filter-FM, werden pro Oversampling-Sample berechnet, also echte Audio-Rate-Modulation.

Kabel bedienen:
- **Stecken:** vom Ausgang zum Eingang ziehen oder umgekehrt.
- **Umstecken:** ein Kabel am Eingang greifen und an einen anderen Eingang ziehen.
- **Entfernen:** Doppelklick auf den Eingang, oder Rechtsklick für Farbe/Entfernen.

### Sequencer-Verhalten

Arp und Sequencer laufen, solange eine Taste gehalten wird. Im Sequencer-Modus transponiert die zuletzt gedrückte Taste das Pattern.
- **Transport in Ableton läuft:** Das Raster rastet an der Songposition ein, Loops und Locator-Sprünge werden nachgeführt.
- **Transport steht:** Ein interner Takt im Host-Tempo startet mit dem Tastendruck.

## Build (Windows, MSVC)

**Voraussetzungen**
- Visual Studio 2022 oder neuer mit dem Workload „Desktopentwicklung mit C++“
- CMake ≥ 3.25
- Git

```powershell
git clone <repo-url>
cd seeger/siggis-grandfather
cmake -B build -A x64            # nimmt die neueste installierte VS-Version
cmake --build build --config Release --parallel
```

**Ergebnis**
- `build/SiggisGrandfather_artefacts/Release/VST3/Siggis Grandfather.vst3`: den kompletten Ordner nach `C:\Program Files\Common Files\VST3\` kopieren. In Ableton unter *Einstellungen → Plug-ins* neu scannen. Das Plugin erscheint als Instrument „Siggis Grandfather“ von „seeger“.
- `build/SiggisGrandfather_artefacts/Release/Standalone/Siggis Grandfather.exe`: Standalone zum Testen ohne DAW.

**Ohne eigenen Build:** Jeder Push baut in GitHub Actions. Das Artefakt **SiggisGrandfather-Windows-x64** enthält VST3 und Standalone.

**Abhängigkeiten** werden per CMake FetchContent geladen:
- JUCE 9.0.6, neuester stabiler Tag (geprüft am 28.11.2026)
- Catch2 3.16.1 für die Tests

Mit lokalem JUCE-Checkout: `-DSG_JUCE_PATH=C:/pfad/zu/JUCE`.

Die MSVC-Runtime ist statisch gelinkt. Auf dem Zielrechner wird kein VC++-Redistributable benötigt.

## Tests und Werkzeuge

| Ziel | Zweck |
|---|---|
| `SgTests` | 53 Catch2-Tests: Frequenzgenauigkeit, Aliasing, Ladder-Cutoff/Selbstoszillation, ADSR, Glide/Legato, Patchbay/Matrix, Sequencer/Arp/Host-Sync, Drive, Federhall, State/Presets/MIDI-Learn, klickfreier Presetwechsel, NaN/Denormal-Fuzzing, CPU-Benchmark (prüft Kosten relativ zu 1×, da CI-Runner unterschiedlich schnell sind; Absolutwerte werden ausgegeben) |
| `SgLoadTest <plugin.vst3> 16 10 128` | lädt die gebaute VST3 16× wie eine DAW, mit simuliertem Transport und je einem anderen Preset, misst die Last |
| `SgRender panel.png [skalierung] [preset]` | rendert das Panel offscreen als PNG |
| `SgRender --demo out.flac [bpm] [s]` | rendert alle Presets als Hörprobe |

Unter Linux lassen sich alle Tests auch headless bauen (`cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release`). Dafür werden die JUCE-Linux-Abhängigkeiten benötigt.

## Validierung (Stand dieses Builds)

| Prüfung | Ergebnis |
|---|---|
| Unit-Tests Linux (GCC 13) | 52/52 grün (AddressSanitizer-Lauf auf früherem Stand mit 50 Tests grün) |
| Unit-Tests Windows (MSVC, CI) | 52/52 grün; CPU Worst-Case pro Instanz: 2× 1,1 %, 4× 1,6 %, 4× + Audio-Rate-FM 2,1 % (auf einem langsameren Runner einmal 3,7 %, Faktor zu 1× unverändert ~2,3) |
| pluginval 1.0.4, Strictness 10, Linux | SUCCESS, inkl. GUI-Tests, in- und out-of-process |
| pluginval 1.0.4, Strictness 10, Windows-CI (MSVC) | SUCCESS inkl. GUI-Tests, Exit-Code 0 |
| Lasttest 16 Instanzen, Windows-CI (MSVC) | bestanden |
| CPU pro Instanz, 48 kHz / 128 Samples, ein Kern (Linux-Container) | 1× 0,9 % · 2× 1,1 % · 4× 1,6 % · 4× + Audio-Rate-FM 2,0 % |
| Lasttest 16 Instanzen (Linux) | 1,5 % pro Instanz, 99,9-%-Blockzeit 1,6 ms von 2,67 ms Budget, alle Instanzen klingen |
| Ableton Live | vom Nutzer im Studio getestet (29.11.2026), keine Probleme gemeldet. Checkliste unten für künftige Builds |

### Ableton-Checkliste (manuell)

1. Plugin wird beim Scan gefunden und lässt sich laden. Das Panel erscheint, die Größe lässt sich 100–200 % ändern.
2. Preset „Hypno 140“, Transport bei 140 BPM starten, einen Clip mit langer Note C1 spielen: Das Pattern läuft synchron, die Step-LED wandert.
3. Cutoff automatisieren. Die Automation wird geschrieben und wieder abgespielt, ohne Zipper-Geräusche.
4. Kabel stecken (ENV → OSC1 PITCH), Set speichern, Ableton neu starten: Das Kabel ist wieder da.
5. Rechtsklick auf Cutoff → MIDI-Learn → Controller bewegen: Die Zuordnung funktioniert und bleibt nach dem Speichern erhalten.
6. Oversampling 1×/2×/4× umschalten. Ableton gleicht die gemeldete Latenz aus.

## Bekannte Einschränkungen

- **Ableton:** Praxistest durch den Nutzer im Studio (29.11.2026). Kein automatisierter Ableton-Test in der CI; bei neuen Builds die Checkliste erneut durchgehen.
- **Monophon** by design. Kein MPE, kein Poly-Modus.
- **MIDI-Learn** gibt es für alle Regler, nicht für Kabel. Ein CC steuert genau einen Parameter.
- **Presetwechsel über den Host** (Programmwechsel aus der DAW) schaltet sofort um, ohne Blende. Klickfrei ist der Wechsel über den Preset-Browser im Plugin.
- Der **Sequencer** spielt nur bei gehaltener Taste, bewusst so: Das Pattern wird von der Taste transponiert.
- Die **Kabelfarbe** ist pro Eingang gespeichert. Ausgänge können beliebig viele Kabel treiben, Eingänge nehmen genau eines.
- **Plattform:** Nur Windows/VST3 ist das Ziel. Linux baut mit (Tests), macOS/AU ist ungetestet.
- **Lizenz:** JUCE 8+ steht unter AGPLv3 oder kommerzieller Lizenz. Für reinen Eigengebrauch ohne Weitergabe ist das unkritisch. Vor Weitergabe oder Verkauf muss das neu bewertet werden, ggf. mit einer kommerziellen JUCE-Lizenz.

## Struktur

```
src/dsp/        Engine (VCOs, Ladder, ADSR, LFO, Matrix, Sequencer, Drive, Federhall), JUCE-frei bis auf Oversampling
src/gui/        Panel, eigene Monoline-Schrift, Bedienelemente, Patchbay, Preset-Browser
src/            Processor (APVTS, State, MIDI, Presets), Editor
tests/          Catch2-Tests
tools/          Panel-/Demo-Renderer, Lasttest, Kontroll-Plugin (CI)
```
