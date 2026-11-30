// Offscreen-Renderer:  SwRender <ausgabe.png> [skalierung] [preset-index] [fx]
// Zeichnet das Panel mit einem kurzen Vocoder-Lauf (LED-Ketten zeigen echte Bandpegel).
#include "PluginEditor.h"

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 2)
    {
        std::printf ("Aufruf: SwRender <ausgabe.png> [skalierung] [preset-index] [fx]\n");
        return 1;
    }
    const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]);
    const float scale = argc > 2 ? (float) std::atof (argv[2]) : 1.0f;
    const int preset = argc > 3 ? std::atoi (argv[3]) : 0;
    const bool fx = argc > 4 && juce::String (argv[4]) == "fx";

    VougeoderProcessor proc (fx);
    if (preset > 0 && preset < proc.getNumPrograms()) proc.setCurrentProgram (preset);

    // Kurzer Lauf mit synthetischer "Stimme" (Saegezahn mit wanderndem Formant) und gehaltener Note,
    // damit die Band-LEDs etwas anzeigen
    constexpr double sr = 48000.0;
    constexpr int block = 256;
    proc.setRateAndBufferSizeDetails (sr, block);
    proc.prepareToPlay (sr, block);
    juce::AudioBuffer<float> buf (juce::jmax (2, proc.getTotalNumInputChannels()), block);
    float phase = 0.0f;
    for (int b = 0; b < 60; ++b)
    {
        buf.clear();
        for (int i = 0; i < block; ++i)
        {
            phase += 130.0f / (float) sr;
            phase -= std::floor (phase);
            const float v = 0.4f * (2.0f * phase - 1.0f);
            for (int ch = 0; ch < buf.getNumChannels(); ++ch) buf.setSample (ch, i, v);
        }
        juce::MidiBuffer midi;
        if (b == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 48, 1.0f), 0);
        proc.processBlock (buf, midi);
    }

    std::unique_ptr<VougeoderEditor> editor (dynamic_cast<VougeoderEditor*> (proc.createEditor()));
    const auto img = editor->renderSnapshot (scale);
    out.deleteFile();
    juce::FileOutputStream stream (out);
    juce::PNGImageFormat png;
    if (! stream.openedOk() || ! png.writeImageToStream (img, stream))
    {
        std::printf ("Konnte %s nicht schreiben\n", out.getFullPathName().toRawUTF8());
        return 1;
    }
    std::printf ("Panel gerendert: %s (%dx%d)\n", out.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
    return 0;
}
