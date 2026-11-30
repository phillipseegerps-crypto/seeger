// Lasttest: laedt die gebaute VST3 N-mal ueber JUCEs Plugin-Hosting (wie eine DAW),
// jede Instanz mit eigenem Factory-Preset, Notenmuster und einer synthetischen "Stimme" auf
// allen Eingaengen (Sidechain/Traeger), und misst die CPU-Last.
// Aufruf: SwLoadTest <pfad/zur/Vougeoder.vst3> [instanzen=16] [sekunden=10] [blockgroesse=128]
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
        std::printf ("Aufruf: SwLoadTest <plugin.vst3> [instanzen] [sekunden] [block]\n");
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

    // Buslayout so ausgeben, wie ein Host es sieht (Sidechain muss als eigener Eingang erscheinen)
    {
        juce::String error;
        if (auto probe = fm.createPluginInstance (*types[0], sr, block, error))
        {
            for (bool in : { true, false })
                for (int b = 0; b < probe->getBusCount (in); ++b)
                    if (auto* bus = probe->getBus (in, b))
                        std::printf ("  Bus %s %d: %-10s %d Kanaele, %s\n", in ? "IN " : "OUT", b, bus->getName().toRawUTF8(),
                                     bus->getNumberOfChannels(), bus->isEnabled() ? "aktiv" : "aus");
        }
    }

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
        p->setRateAndBufferSizeDetails (sr, block); // Buslayout des Plugins (inkl. Sidechain) beibehalten
        p->setPlayHead (&transport);
        if (p->getNumPrograms() > 1)
            p->setCurrentProgram (1 + i % (p->getNumPrograms() - 1)); // jede Instanz ein anderes Preset
        p->prepareToPlay (sr, block);
        plugins.push_back (std::move (p));
    }

    int channels = 2;
    for (auto& p : plugins)
        channels = std::max ({ channels, p->getTotalNumInputChannels(), p->getTotalNumOutputChannels() });
    juce::AudioBuffer<float> buffer (channels, block);
    // Synthetische Stimme: Saegezahn mit wanderndem Formant (Silbenrhythmus) + etwas Rauschen
    std::vector<float> voice ((size_t) (sr * 2.0));
    {
        juce::Random rng (7);
        float ph = 0.0f;
        for (size_t s = 0; s < voice.size(); ++s)
        {
            ph += 140.0f / (float) sr;
            ph -= std::floor (ph);
            const float syllable = 0.5f + 0.5f * std::sin (6.2831853f * 4.0f * float (s) / (float) sr);
            voice[s] = 0.3f * syllable * (2.0f * ph - 1.0f) + 0.03f * (rng.nextFloat() * 2.0f - 1.0f);
        }
    }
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
            const int ins = plugins[i]->getTotalNumInputChannels();
            for (int ch = 0; ch < ins; ++ch)
                for (int s = 0; s < block; ++s)
                    buffer.setSample (ch, s, voice[((size_t) b * (size_t) block + (size_t) s) % voice.size()]);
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

    // Hauptkriterium ist die Echtzeitgrenze; die %-Grenze ist grob, weil CI-Runner unterschiedlich schnell sind
    const bool ok = finite && silent == 0 && total / instances < 6.0 && p999 * 1000.0 < deadlineMs;
    std::printf ("%s\n", ok ? "LASTTEST OK" : "LASTTEST FEHLGESCHLAGEN");
    return ok ? 0 : 1;
}
