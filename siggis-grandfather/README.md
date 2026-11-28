# Siggis Grandfather

Monophoner, semi-modularer Analog-Synth als VST3 (Windows) – Eigengebrauch.
Status: **Phase 1 – Gerüst** (Plugin lädt, gibt Stille aus).

## Build (Windows, MSVC)

Voraussetzungen: Visual Studio 2022 oder neuer (Workload „Desktopentwicklung mit C++“), CMake ≥ 3.25, Git.

```powershell
cd siggis-grandfather
cmake -B build -A x64   # nimmt die neueste installierte VS-Version
cmake --build build --config Release --parallel
```

Ergebnis: `build/SiggisGrandfather_artefacts/Release/VST3/Siggis Grandfather.vst3`
→ nach `C:\Program Files\Common Files\VST3\` kopieren, in Ableton unter Plug-ins neu scannen.

Alternativ: fertiger Build als Artefakt aus GitHub Actions (Workflow „Siggis Grandfather“).

JUCE wird per FetchContent geladen (Tag 9.0.6). Lokaler Checkout: `-DSG_JUCE_PATH=C:/pfad/zu/JUCE`.

## Lizenz-Hinweis
JUCE 8+ steht unter AGPLv3 oder kommerzieller Lizenz. Für reinen Eigengebrauch ohne Weitergabe unkritisch;
bei Weitergabe/Verkauf muss das neu bewertet werden.
