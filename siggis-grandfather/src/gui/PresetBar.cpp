#include "PresetBar.h"
#include "Lettering.h"
#include "../PluginProcessor.h"

PresetBar::PresetBar (SiggisGrandfatherProcessor& p) : processor (p)
{
    startTimerHz (8);
}

PresetBar::~PresetBar() = default;

juce::String PresetBar::currentName() const
{
    return processor.getPresetName();
}

void PresetBar::resized()
{
    auto r = getLocalBounds();
    scaleBox = r.removeFromRight (54);
    r.removeFromRight (8);
    saveBox = r.removeFromRight (58);
    r.removeFromRight (8);
    prevBox = r.removeFromLeft (26);
    nextBox = r.removeFromRight (26);
    nameBox = r.reduced (4, 0);
}

void PresetBar::paint (juce::Graphics& g)
{
    using namespace theme;
    shownName = currentName();

    auto button = [&g] (juce::Rectangle<int> b, const juce::String& text, bool accent)
    {
        const auto f = b.toFloat().reduced (0.5f);
        g.setColour (juce::Colour (0xff1c1d1f));
        g.fillRoundedRectangle (f, 3.0f);
        g.setColour (accent ? copper : boneFaint);
        g.drawRoundedRectangle (f, 3.0f, 1.0f);
        lettering::draw (g, text, f, 6.5f, juce::Justification::centred, accent ? copperHot : bone, 1.0f, 0.2f);
    };

    // Display mit Preset-Name
    const auto nb = nameBox.toFloat();
    g.setColour (juce::Colour (0xff141416));
    g.fillRoundedRectangle (nb, 3.0f);
    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (nb, 3.0f, 1.2f);
    g.setColour (copperHot);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText (shownName, nameBox.reduced (10, 0), juce::Justification::centred, true);
    g.setColour (boneDim);
    g.setFont (juce::FontOptions (9.0f));
    g.drawText ("v", nameBox.reduced (8, 0), juce::Justification::centredRight, false);

    auto arrow = [&g] (juce::Rectangle<int> b, bool left)
    {
        const auto c = b.toFloat().getCentre();
        g.setColour (juce::Colour (0xff1c1d1f));
        g.fillRoundedRectangle (b.toFloat().reduced (0.5f), 3.0f);
        g.setColour (boneFaint);
        g.drawRoundedRectangle (b.toFloat().reduced (0.5f), 3.0f, 1.0f);
        juce::Path t;
        if (left) t.addTriangle (c.x + 3.0f, c.y - 5.0f, c.x + 3.0f, c.y + 5.0f, c.x - 4.0f, c.y);
        else      t.addTriangle (c.x - 3.0f, c.y - 5.0f, c.x - 3.0f, c.y + 5.0f, c.x + 4.0f, c.y);
        g.setColour (bone);
        g.fillPath (t);
    };
    arrow (prevBox, true);
    arrow (nextBox, false);
    button (saveBox, "SAVE", false);
    button (scaleBox, "SIZE", false);
}

void PresetBar::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    if (prevBox.contains (p))      step (-1);
    else if (nextBox.contains (p)) step (1);
    else if (nameBox.contains (p)) showPresetMenu();
    else if (saveBox.contains (p)) saveAs();
    else if (scaleBox.contains (p)) showScaleMenu();
}

void PresetBar::step (int delta)
{
    const int n = processor.getNumPrograms();
    processor.requestFactoryPreset ((processor.getCurrentProgram() + delta + n) % n);
    repaint();
}

juce::Array<juce::File> PresetBar::userPresets() const
{
    auto files = SiggisGrandfatherProcessor::getUserPresetFolder().findChildFiles (juce::File::findFiles, false, "*.sgpreset");
    files.sort();
    return files;
}

void PresetBar::showPresetMenu()
{
    juce::PopupMenu menu;
    const auto& factory = sgpresets::factoryPresets();

    juce::StringArray categories;
    for (const auto& p : factory)
        categories.addIfNotAlreadyThere (p.category);

    for (const auto& cat : categories)
    {
        juce::PopupMenu sub;
        for (int i = 0; i < (int) factory.size(); ++i)
            if (factory[(size_t) i].category == cat)
                sub.addItem (1 + i, factory[(size_t) i].name, true, processor.getPresetName() == factory[(size_t) i].name);
        if (cat == "Init") menu.addItem (1, "Init", true, processor.getPresetName() == "Init");
        else               menu.addSubMenu (cat, sub);
    }

    const auto files = userPresets();
    juce::PopupMenu user;
    for (int i = 0; i < files.size(); ++i)
        user.addItem (1000 + i, files[i].getFileNameWithoutExtension());
    menu.addSeparator();
    menu.addSubMenu ("User", user, files.size() > 0);
    menu.addSeparator();
    menu.addItem (2000, "Speichern unter ...");
    menu.addItem (2001, "Preset-Ordner oeffnen");

    juce::Component::SafePointer<PresetBar> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe, files] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& self = *safe;
        if (r >= 1 && r < 1000)          self.processor.requestFactoryPreset (r - 1);
        else if (r >= 1000 && r < 2000)  self.processor.requestUserPreset (files[r - 1000]);
        else if (r == 2000)              self.saveAs();
        else if (r == 2001)              SiggisGrandfatherProcessor::getUserPresetFolder().startAsProcess();
        self.repaint();
    });
}

void PresetBar::saveAs()
{
    chooser = std::make_unique<juce::FileChooser> ("Preset speichern",
        SiggisGrandfatherProcessor::getUserPresetFolder().getChildFile (processor.getPresetName() + ".sgpreset"),
        "*.sgpreset");
    juce::Component::SafePointer<PresetBar> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        const auto f = fc.getResult();
        if (f != juce::File())
            safe->processor.saveUserPreset (f.withFileExtension (".sgpreset"));
        safe->repaint();
    });
}

void PresetBar::showScaleMenu()
{
    juce::PopupMenu m;
    const float scales[] { 1.0f, 1.25f, 1.5f, 1.75f, 2.0f };
    for (int i = 0; i < 5; ++i)
        m.addItem (i + 1, juce::String (juce::roundToInt (scales[i] * 100.0f)) + " %");
    juce::Component::SafePointer<PresetBar> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe, scales] (int r)
    {
        if (safe != nullptr && r > 0 && safe->onScaleChosen)
            safe->onScaleChosen (scales[r - 1]);
    });
}
