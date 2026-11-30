// Offscreen-Renderer.
//   SgRender <ausgabe.png> [skalierung] [preset-index]   -> Panel als PNG
//   SgRender --demo <ausgabe.flac> [bpm] [sekunden/preset] -> alle Factory-Presets als Hoerprobe
#include "PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>

namespace
{
struct DemoTransport final : juce::AudioPlayHead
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

int renderDemo (const juce::File& out, double bpm, double secondsPerPreset)
{
    constexpr double sr = 48000.0;
    constexpr int block = 256;
    const int numPresets = (int) sgpresets::factoryPresets().size();
    const int blocksPerPreset = int (secondsPerPreset * sr / block);
    const int eighth = int (0.5 * 60.0 / bpm * sr);
    // Hypnotische Bassfigur (Grundton C1/C2), bei Sequencer-Presets nur gehaltener Grundton
    const int figure[] { 36, 36, 36, 39, 36, 36, 43, 36 };

    juce::AudioBuffer<float> all (2, numPresets * blocksPerPreset * block);
    all.clear();
    for (int pr = 1; pr < numPresets; ++pr)
    {
        SiggisGrandfatherProcessor proc;
        DemoTransport transport;
        transport.bpm = bpm;
        proc.setCurrentProgram (pr);
        proc.setPlayHead (&transport);
        proc.setPlayConfigDetails (0, 2, sr, block);
        proc.prepareToPlay (sr, block);
        const bool sequenced = proc.apvts.getRawParameterValue (pid::arp_mode)->load() > 0.5f;

        juce::AudioBuffer<float> buf (2, block);
        int lastNote = -1;
        for (int b = 0; b < blocksPerPreset; ++b)
        {
            juce::MidiBuffer midi;
            for (int s = 0; s < block; ++s)
            {
                const long long t = (long long) b * block + s;
                const bool releaseAtEnd = b == blocksPerPreset - 40 && s == 0;
                if (sequenced)
                {
                    if (t == 0) { midi.addEvent (juce::MidiMessage::noteOn (1, 36, 0.9f), s); lastNote = 36; }
                }
                else if (t % eighth == 0 && b < blocksPerPreset - 40)
                {
                    if (lastNote >= 0) midi.addEvent (juce::MidiMessage::noteOff (1, lastNote), s);
                    lastNote = figure[(t / eighth) % 8];
                    midi.addEvent (juce::MidiMessage::noteOn (1, lastNote, 0.9f), s);
                }
                else if (t % eighth == eighth / 2 && lastNote >= 0 && ! sequenced)
                {
                    midi.addEvent (juce::MidiMessage::noteOff (1, lastNote), s);
                    lastNote = -1;
                }
                if (releaseAtEnd && lastNote >= 0)
                {
                    midi.addEvent (juce::MidiMessage::noteOff (1, lastNote), s);
                    lastNote = -1;
                }
            }
            proc.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch)
                all.copyFrom (ch, ((pr - 1) * blocksPerPreset + b) * block, buf, ch, 0, block);
            transport.ppq += block * bpm / 60.0 / sr;
        }
        std::printf ("  %2d %s\n", pr, proc.getProgramName (pr).toRawUTF8());
        proc.setPlayHead (nullptr);
    }

    // Auf -1 dBFS normalisieren (Presets sind unterschiedlich laut eingepegelt)
    const float peak = all.getMagnitude (0, all.getNumSamples());
    if (peak > 0.0f) all.applyGain (0.89f / peak);

    out.deleteFile();
    juce::FlacAudioFormat flac;
    std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (out);
    auto options = juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2).withBitsPerSample (24);
    auto writer = flac.createWriterFor (stream, options);
    if (writer == nullptr) return 1;
    writer->writeFromAudioSampleBuffer (all, 0, all.getNumSamples() - (int) (blocksPerPreset * block));
    writer.reset();
    std::printf ("OK: %s\n", out.getFullPathName().toRawUTF8());
    return 0;
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const auto cwd = juce::File::getCurrentWorkingDirectory();

    if (argc > 1 && juce::String (argv[1]) == "--demo")
        return renderDemo (cwd.getChildFile (argc > 2 ? argv[2] : "demo.flac"),
                           argc > 3 ? std::atof (argv[3]) : 140.0,
                           argc > 4 ? std::atof (argv[4]) : 4.0);

    const juce::File out (cwd.getChildFile (argc > 1 ? argv[1] : "panel.png"));
    const float scale = argc > 2 ? (float) std::atof (argv[2]) : 1.0f;
    const int preset = argc > 3 ? std::atoi (argv[3]) : 0;

    SiggisGrandfatherProcessor proc;
    proc.setCurrentProgram (preset);
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    auto* editor = dynamic_cast<SiggisGrandfatherEditor*> (ed.get());
    const auto img = editor->renderSnapshot (scale);

    out.deleteFile();
    juce::FileOutputStream stream (out);
    juce::PNGImageFormat png;
    const bool ok = stream.openedOk() && png.writeImageToStream (img, stream);
    std::printf ("%s: %dx%d -> %s\n", ok ? "OK" : "FEHLER", img.getWidth(), img.getHeight(), out.getFullPathName().toRawUTF8());
    return ok ? 0 : 1;
}
