# Plugin-Playbook (seeger)

So bauen wir Audio-Plugins in diesem Repo. Vorlage ist `siggis-grandfather/`. Für ein neues Plugin
das Gerüst übernehmen, nicht neu erfinden.

## Ziel und Rahmen
- **Format:** VST3-Instrument oder -Effekt für **Ableton Live unter Windows**, dazu Standalone zum Testen.
- **Eigengebrauch.** Eigenes Design und eigener Name, keine optischen oder namentlichen Nachbauten
  realer Geräte. Funktionsprinzipien (Ladder-Filter, Vocoder, Federhall …) sind frei nutzbar.
- **Lizenz:** JUCE steht unter AGPLv3 oder kommerzieller Lizenz. Für Eigengebrauch ohne Weitergabe ist
  das unkritisch. Vor Weitergabe oder Verkauf muss das neu bewertet werden.

## Technik-Stack
| Teil | Wahl |
|---|---|
| Framework | JUCE (aktuell 9.0.6) per CMake `FetchContent`, Tag vor jedem neuen Projekt per `git ls-remote` prüfen |
| Sprache/Build | C++20, CMake ≥ 3.25, MSVC x64, **statische MSVC-Runtime** (kein VC++-Redist nötig) |
| Tests | Catch2 3 (FetchContent), Ziel `…Tests` |
| Validierung | pluginval (Strictness 10, inkl. GUI), eigener Lasttest (16 Instanzen) |
| CI | GitHub Actions `windows-latest`: Build → Artefakt → Unit-Tests → Lasttest → pluginval |
| Lokal (Cloud-Container) | Linux, Ninja, GCC; Tests auch unter AddressSanitizer (`build-asan`) |

## Projektstruktur (pro Plugin ein Ordner im Repo)
```
<plugin>/
  CMakeLists.txt        Plugin + Tests + Tools, JUCE-Tag fest
  src/dsp/              Engine, JUCE-frei (bis auf Oversampling): Oszillatoren, Filter, FX …
  src/                  Processor (APVTS, State, MIDI, Presets), Editor
  src/gui/              eigenes Panel, eigene Schrift, Bedienelemente
  tests/                Catch2: DSP-Messungen, Processor/State, CPU
  tools/                Panel-Renderer (PNG), Demo-Renderer, Lasttest-Host
  docs/panel.png        gerendertes Panel fürs README
  README.md             Build, Funktionen, Validierung, Ableton-Checkliste, Grenzen
.github/workflows/<plugin>.yml
```

## Ablauf (Phasen, je ein Commit)
1. Gerüst: CMake, leerer Processor/Editor, CI grün
2. DSP-Kern mit Messtests (Frequenz, Aliasing, Filterkurven, Hüllkurven)
3. Parameter (APVTS), State-Save/Load, MIDI
4. Modulation / Routing / Sonderfunktionen
5. Effekte, Oversampling, CPU-Budget
6. GUI (eigenes Design), Panel-PNG rendern und ansehen
7. Presets (mit Pegelmessung `[.loudness]`, alle hörbar, keine NaN)
8. Härtung: pluginval 10, Lasttest, ASan, README

**Regel:** Nichts gilt als fertig, bevor Build und Tests gelaufen sind und die Ausgabe gezeigt wurde.
Ableton-Praxistest macht Phillip. Danach Checkliste im README abhaken.

## Wie Phillip ein Build bekommt
1. Jeder Push baut in GitHub Actions. Unter *Actions → letzter Lauf → Artifacts* das ZIP laden.
2. Den `.vst3`-Ordner nach `C:\Program Files\Common Files\VST3\` kopieren.
3. In Ableton unter *Einstellungen → Plug-ins* neu scannen.

## Bekannte Fallen (haben schon Zeit gekostet)
- **pluginval unter Windows** ist eine GUI-App: PowerShell wartet nicht. Mit `Start-Process -Wait -PassThru` starten und den Exit-Code prüfen.
- **windows-latest** hat kein VS2022. Kein `-G "Visual Studio 17 2022"`, sondern `cmake -B build -A x64`.
- **APVTS `replaceState`** übernimmt Bool/Choice nicht, wenn der normalisierte Wert krumm ist. Danach jeden Parameter explizit setzen (`forceParametersFromState`).
- **Kein `juce::Timer` im Processor.** Er führte unter Windows zu Exit-Code 1 beim Entladen. Latenz-Sync läuft über den Editor-Timer und `prepareToPlay`.
- **CPU-Tests nicht absolut** gegen ein festes %-Limit prüfen, weil CI-Runner bis ~1,7× langsamer sind. Faktor gegen eine Basis prüfen, absolut nur grob.
- **Presetwechsel klickfrei:** ausblenden (Audio-Thread), anwenden (Message-Thread per `AsyncUpdater`), einblenden. Filterzustände dabei **nicht** löschen, sonst entsteht ein HF-Einschwinger.
- **Testpuffer** müssen ein Vielfaches der Blockgröße sein, sonst meldet ASan einen Überlauf im Test selbst.
- **Vocoder-/Filterbank-Bänder:** Benachbarte 4-Pol-Bandpässe liegen am Übergang ~180° auseinander. Ohne abwechselnde Polarität fehlen bis zu 20 dB zwischen den Bändern.
- **Sidechain in Ableton:** Ein Plugin bekommt genau einen Sidechain. Braucht man zwei externe Signale (Vocoder: Modulator + Träger), eine zweite Variante als Effekt bauen (Haupteingang + Sidechain), aus demselben Code per Compile-Flag.
- **Pegel jedes Presets messen** (versteckter Test `[.loudness]`), bevor man es ausliefert. Gepatchte Modulationsquellen können sonst um 20 dB danebenliegen.
- **Parameterbereiche** in Presets per Test gegen die Range prüfen, sonst fällt ein Wert wie HPF 3500 Hz bei Max 2000 Hz still auf.
