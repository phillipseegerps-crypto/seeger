// Rendert das Panel offscreen als PNG (Entwurfsfreigabe, Doku).
// Aufruf: SgRender <ausgabe.png> [skalierung] [preset-index]
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "panel.png"));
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
