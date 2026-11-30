// Lasttest: laedt die gebaute VST3 N-mal ueber JUCEs Plugin-Hosting (wie eine DAW),
// spielt pro Instanz ein anderes Factory-Preset mit Notenmuster und misst die CPU-Last.
// Aufruf: SgLoadTest <pfad/zur/Siggis Grandfather.vst3> [instanzen=16] [sekunden=10] [blockgroesse=128]
#include <juce_audio_processors/juce_audio_processors.h>
#include <chrono>

/** Simulierter DAW-Transport (laeuft, 140 BPM). */
struct HostTransport final : juce::AudioPlayHead
{
    double bpm = 140.0, ppq = 0.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setBpm (bpm);
        info.setPpqPosition (ppq);
        info.setIsPlaying (true);
        return info;
    }
};

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 2)
    {
        std::printf ("Aufruf: SgLoadTest <plugin.vst3> [instanzen] [sekunden] [block]\n");
        return 2;
    }
    const juce::String path = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]).getFullPathName();
    const int instances = argc > 2 ? std::atoi (argv[2]) : 16;
    const double seconds = argc > 3 ? std::atof (argv[3]) : 10.0;
    const int block = argc > 4 ? std::atoi (argv[4]) : 128;
    constexpr double sr = 48000.0;

    juce::AudioPluginFormatManager fm;
    juce::addDefaultFormatsToManager (fm);
    juce::OwnedArray<juce::PluginDescription> types;
    for (auto* f : fm.getFormats())
        if (f->getName() == "VST3")
            f->findAllTypesForFile (types, path);
    if (types.isEmpty())
    {
        std::printf ("FEHLER: keine VST3 in %s gefunden\n", path.toRawUTF8());
        return 1;
    }
    std::printf ("Plugin: %s (%s), %d Instanzen, %.0f s, %d Samples @ %.0f Hz\n",
                 types[0]->name.toRawUTF8(), types[0]->pluginFormatName.toRawUTF8(), instances, seconds, block, sr);

    HostTransport transport;
    std::vector<std::unique_ptr<juce::AudioPluginInstance>> plugins;
    for (int i = 0; i < instances; ++i)
    {
        juce::String error;
        auto p = fm.createPluginInstance (*types[0], sr, block, error);
        if (p == nullptr)
        {
            std::printf ("FEHLER beim Laden von Instanz %d: %s\n", i, error.toRawUTF8());
            return 1;
        }
        p->setPlayConfigDetails (0, 2, sr, block);
        p->setPlayHead (&transport);
        if (p->getNumPrograms() > 1)
            p->setCurrentProgram (1 + i % (p->getNumPrograms() - 1)); // jede Instanz ein anderes Preset
        p->prepareToPlay (sr, block);
        plugins.push_back (std::move (p));
    }

    juce::AudioBuffer<float> buffer (2, block);
    juce::MidiBuffer midi;
    std::vector<double> peak ((size_t) instances, 0.0);
    bool finite = true;
    const int numBlocks = int (seconds * sr / block);
    const int notes[] { 36, 36, 43, 36, 39, 36, 46, 41 };
    const int stepBlocks = int (0.5 * 60.0 / transport.bpm * sr / block); // Achtel bei 140 BPM

    double busiest = 0.0;
    std::vector<double> blockTimes;
    blockTimes.reserve ((size_t) numBlocks);
    const auto start = std::chrono::steady_clock::now();
    for (int b = 0; b < numBlocks; ++b)
    {
        const auto blockStart = std::chrono::steady_clock::now();
        for (size_t i = 0; i < plugins.size(); ++i)
        {
            midi.clear();
            if (b % stepBlocks == 0)
            {
                const int step = b / stepBlocks;
                const int prev = notes[(step + 7) % 8] + int (i % 3) * 12;
                midi.addEvent (juce::MidiMessage::noteOff (1, prev), 0);
                midi.addEvent (juce::MidiMessage::noteOn (1, notes[step % 8] + int (i % 3) * 12, 0.9f), 1);
            }
            buffer.clear();
            plugins[i]->processBlock (buffer, midi);
            for (int ch = 0; ch < 2; ++ch)
                for (int s = 0; s < block; ++s)
                {
                    const float v = buffer.getSample (ch, s);
                    finite = finite && std::isfinite (v);
                    peak[i] = std::max (peak[i], (double) std::abs (v));
                }
        }
        const double bt = std::chrono::duration<double> (std::chrono::steady_clock::now() - blockStart).count();
        blockTimes.push_back (bt);
        busiest = std::max (busiest, bt);
        transport.ppq += block * transport.bpm / 60.0 / sr;
    }
    const double elapsed = std::chrono::duration<double> (std::chrono::steady_clock::now() - start).count();

    int silent = 0;
    for (size_t i = 0; i < peak.size(); ++i)
    {
        std::printf ("  Instanz %2d  %-16s Spitze %.3f\n", (int) i,
                     plugins[i]->getProgramName (plugins[i]->getCurrentProgram()).toRawUTF8(), peak[i]);
        if (peak[i] < 1.0e-4) ++silent;
    }
    std::sort (blockTimes.begin(), blockTimes.end());
    const double p999 = blockTimes[(size_t) (0.999 * double (blockTimes.size() - 1))];
    const double total = 100.0 * elapsed / seconds;
    const double deadlineMs = 1000.0 * block / sr;
    std::printf ("Gesamt-CPU (ein Kern): %.2f %%  |  pro Instanz: %.2f %%\n", total, total / instances);
    std::printf ("Blockzeit alle Instanzen: 99.9 %%-Perzentil %.3f ms, Maximum %.3f ms, Budget %.3f ms\n",
                 p999 * 1000.0, busiest * 1000.0, deadlineMs);
    std::printf ("Ausgaenge endlich: %s  |  stumme Instanzen: %d\n", finite ? "ja" : "NEIN", silent);

    for (auto& p : plugins) p->releaseResources();
    plugins.clear();

    const bool ok = finite && silent == 0 && total / instances < 3.0 && p999 * 1000.0 < deadlineMs;
    std::printf ("%s\n", ok ? "LASTTEST OK" : "LASTTEST FEHLGESCHLAGEN");
    return ok ? 0 : 1;
}
