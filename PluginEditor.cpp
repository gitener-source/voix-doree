#include "PluginEditor.h"
#include "Presets.h"

namespace
{
using APVTS = juce::AudioProcessorValueTreeState;

// ------------------------------------------------------------ look & feel
struct VdLook : juce::LookAndFeel_V4
{
    VdLook()
    {
        using namespace juce;
        setColour (TextButton::buttonColourId, ui::field);
        setColour (TextButton::buttonOnColourId, ui::gold);
        setColour (TextButton::textColourOffId, ui::lilac);
        setColour (TextButton::textColourOnId, ui::ink);
        setColour (ComboBox::backgroundColourId, ui::field);
        setColour (ComboBox::textColourId, Colours::white);
        setColour (ComboBox::outlineColourId, ui::panelLine);
        setColour (ComboBox::arrowColourId, ui::gold);
        setColour (PopupMenu::backgroundColourId, ui::field);
        setColour (PopupMenu::textColourId, Colours::white);
        setColour (PopupMenu::headerTextColourId, ui::gold);
        setColour (PopupMenu::highlightedBackgroundColourId, ui::gold);
        setColour (PopupMenu::highlightedTextColourId, ui::ink);
        setColour (AlertWindow::backgroundColourId, ui::bg);
        setColour (AlertWindow::textColourId, Colours::white);
        setColour (AlertWindow::outlineColourId, ui::panelLine);
        setColour (TextEditor::backgroundColourId, ui::field);
        setColour (TextEditor::textColourId, Colours::white);
        setColour (TextEditor::outlineColourId, ui::panelLine);
    }

    // Le nom du reglage est ecrit a l'interieur du cercle (slider.getName()).
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.f);
        const float d = std::min (b.getWidth(), b.getHeight());
        juce::Rectangle<float> r (d, d); r.setCentre (b.getCentre());
        const auto c = r.getCentre();
        const float rad = d * 0.5f - 4.f;

        g.setColour (juce::Colour (0xff1d1d36)); g.fillEllipse (r.reduced (8.f));

        juce::Path trk; trk.addCentredArc (c.x, c.y, rad, rad, 0.f, a0, a1, true);
        g.setColour (ui::track); g.strokePath (trk, juce::PathStrokeType (5.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;
        const float zeroPos = bipolar ? (float) s.valueToProportionOfLength (0.0) : 0.f;
        const float angA = a0 + zeroPos * (a1 - a0), angB = a0 + pos * (a1 - a0);
        juce::Path val; val.addCentredArc (c.x, c.y, rad, rad, 0.f, std::min (angA, angB), std::max (angA, angB), true);
        g.setColour (ui::gold); g.strokePath (val, juce::PathStrokeType (5.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const auto thumb = c.getPointOnCircumference (rad, angB);
        g.setColour (ui::cream); g.fillEllipse (juce::Rectangle<float> (13.f, 13.f).withCentre (thumb));

        // legende au centre
        // Leave enough room for multi-word names so the renderer does not shrink
        // the font to fit. The editor now paints at its native 1:1 size.
        auto inner = r.reduced (d * 0.13f).withTrimmedBottom (d * 0.03f);
        g.setColour (s.isMouseOverOrDragging() ? juce::Colours::white : ui::cream);
        g.setFont (juce::Font (juce::FontOptions (16.f, juce::Font::bold)));
        g.drawFittedText (s.getName(), inner.toNearestInt(), juce::Justification::centred, 3, 1.0f);
    }

    void drawLabel (juce::Graphics& g, juce::Label& l) override
    {
        auto b = l.getLocalBounds().toFloat();
        g.setColour (ui::field); g.fillRoundedRectangle (b, 4.f);
        if (l.getCurrentTextEditor() == nullptr)
        {
            g.setColour (juce::Colours::white); g.setFont (l.getFont());
            g.drawText (l.getText(), l.getLocalBounds(), l.getJustificationType(), true);
        }
        g.setColour (ui::panelLine); g.drawRoundedRectangle (b.reduced (0.5f), 4.f, 1.f);
    }
};

// ------------------------------------------------------------ widgets
struct Knob
{
    juce::Slider slider { juce::Slider::RotaryVerticalDrag, juce::Slider::TextBoxBelow };
    std::unique_ptr<APVTS::SliderAttachment> att;

    Knob (juce::Component& parent, APVTS& apvts, const juce::String& id, const juce::String& name, int cx, int top)
    {
        parent.addAndMakeVisible (slider);
        slider.setName (name);
        slider.setBounds (cx - 62, top, 124, 140);
        slider.setRotaryParameters (1.25f * juce::MathConstants<float>::pi, 2.75f * juce::MathConstants<float>::pi, true);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 88, 22);
        slider.setDoubleClickReturnValue (true, apvts.getParameter (id)->convertFrom0to1 (apvts.getParameter (id)->getDefaultValue()));
        att = std::make_unique<APVTS::SliderAttachment> (apvts, id, slider);
    }
};

enum class Kind { Knob, Toggle, Combo };
struct Cell { Kind kind; const char* id; const char* name; };
} // namespace

// ------------------------------------------------------------ contenu (espace fixe 1104 x 840)
struct VocalChainEditor::Content : public juce::Component
{
    VocalChainProcessor& proc;
    VdLook look;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<juce::TextButton>> buttons;
    std::vector<std::unique_ptr<APVTS::ButtonAttachment>> bAtts;
    std::vector<std::unique_ptr<juce::ComboBox>> combos;
    std::vector<std::unique_ptr<APVTS::ComboBoxAttachment>> cAtts;
    std::vector<std::unique_ptr<juce::Label>> labels;
    juce::ComboBox presetBox;
    juce::TextButton saveBtn { "Sauver" }, delBtn { "Suppr." };

    void addCell (const Cell& c, int col, int row)
    {
        const int cx = ui::Margin + col * ui::ColW + ui::ColW / 2;
        const int top = ui::Top + row * ui::RowH;
        switch (c.kind)
        {
            case Kind::Knob:
                knobs.push_back (std::make_unique<Knob> (*this, proc.apvts, c.id, c.name, cx, top));
                break;
            case Kind::Toggle:
            {
                auto b = std::make_unique<juce::TextButton> (c.name);
                b->setClickingTogglesState (true);
                b->setBounds (cx - 52, top + 44, 104, 44);
                addAndMakeVisible (*b);
                bAtts.push_back (std::make_unique<APVTS::ButtonAttachment> (proc.apvts, c.id, *b));
                buttons.push_back (std::move (b));
                break;
            }
            case Kind::Combo:
            {
                auto l = std::make_unique<juce::Label>();
                l->setText (c.name, juce::dontSendNotification);
                l->setJustificationType (juce::Justification::centred);
                l->setFont (juce::Font (juce::FontOptions (13.f, juce::Font::bold)));
                l->setColour (juce::Label::textColourId, ui::cream);
                l->setBounds (cx - 56, top + 36, 112, 20); addAndMakeVisible (*l); labels.push_back (std::move (l));
                auto cb = std::make_unique<juce::ComboBox>();
                if (auto* pc = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (c.id))) cb->addItemList (pc->choices, 1);
                cb->setBounds (cx - 56, top + 60, 112, 30); addAndMakeVisible (*cb);
                cAtts.push_back (std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, c.id, *cb));
                combos.push_back (std::move (cb));
                break;
            }
        }
    }

    void refreshPresets (const juce::String& select)
    {
        presetBox.clear (juce::dontSendNotification);
        int id = 1;
        for (auto& fp : voixdoree::factoryPresets()) presetBox.addItem (fp.name, id++);
        auto users = proc.userPresetNames();
        if (users.size() > 0)
        {
            presetBox.addSeparator();
            presetBox.addSectionHeading ("Mes presets");
            for (int i = 0; i < users.size(); ++i) presetBox.addItem (users[i], 1000 + i);
        }
        for (int i = 0; i < presetBox.getNumItems(); ++i)
            if (presetBox.getItemText (i) == select) { presetBox.setSelectedItemIndex (i, juce::dontSendNotification); break; }
        if (select.isEmpty()) presetBox.setText ("Presets", juce::dontSendNotification);
        delBtn.setEnabled (proc.isUserPreset (select));
    }

    void askSave()
    {
        auto* w = new juce::AlertWindow ("Sauvegarder mon preset", "Nom du preset :", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", proc.currentPreset(), "");
        w->addButton ("Sauvegarder", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<Content> sp (this);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([sp, w] (int r)
        {
            if (r != 1 || sp == nullptr) return;
            auto n = w->getTextEditorContents ("name").trim();
            if (n.isNotEmpty() && sp->proc.saveUserPreset (n)) sp->refreshPresets (n);
        }), true);
    }

    void askDelete()
    {
        const auto name = proc.currentPreset();
        if (! proc.isUserPreset (name)) return;
        auto* w = new juce::AlertWindow ("Supprimer le preset", "Supprimer \"" + name + "\" ?", juce::MessageBoxIconType::QuestionIcon);
        w->addButton ("Supprimer", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<Content> sp (this);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([sp, name] (int r)
        {
            if (r != 1 || sp == nullptr) return;
            sp->proc.deleteUserPreset (name);
            sp->refreshPresets ({});
        }), true);
    }

    explicit Content (VocalChainProcessor& p) : proc (p)
    {
        setLookAndFeel (&look);
        using K = Kind;
        const Cell grid[5][8] = {
          { {K::Knob,"inGain","Entree"}, {K::Knob,"outGain","Sortie"}, {K::Toggle,"bypass","Bypass"}, {K::Toggle,"lowCutOn","Low Cut"},
            {K::Knob,"lowCutFreq","Low Cut Freq"}, {K::Knob,"gate","Gate"}, {K::Combo,"compMode","Comp Mode"}, {K::Knob,"compAmt","Comp"} },
          { {K::Knob,"parallel","Parallel Comp"}, {K::Knob,"dsThresh","De-Ess Thresh"}, {K::Knob,"dsFreq","De-Ess Freq"}, {K::Knob,"eqLow","EQ Low"},
            {K::Knob,"eqMid","EQ Mid"}, {K::Knob,"eqAir","EQ Air"}, {K::Knob,"warmth","Warmth"}, {K::Knob,"darkVoice","Dark Voice"} },
          { {K::Knob,"fxDrive","Drive"}, {K::Knob,"fxPhone","Phone"}, {K::Knob,"fxChorus","Chorus"}, {K::Knob,"fxFlanger","Flanger"},
            {K::Knob,"fxDoubler","Doubler"}, {K::Toggle,"tuneOn","Tune"}, {K::Combo,"key","Key"}, {K::Combo,"scale","Scale"} },
          { {K::Knob,"tuneSpeed","Tune Speed"}, {K::Knob,"shift","Pitch Shift"}, {K::Knob,"pitchMix","Pitch Mix"}, {K::Combo,"revType","Reverb Type"},
            {K::Knob,"revAmt","Reverb Amount"}, {K::Knob,"revLow","Reverb Low Cut"}, {K::Knob,"revHigh","Reverb High Cut"}, {K::Combo,"dlyTime","Delay Time"} },
          { {K::Knob,"dlyAmt","Delay Amount"}, {K::Knob,"dlyFb","Delay Feedback"}, {K::Toggle,"dlyPing","Ping-Pong"}, {K::Toggle,"dlySlap","Slap"},
            {K::Knob,"dlyLow","Delay Low Cut"}, {K::Knob,"dlyHigh","Delay High Cut"}, {K::Knob,nullptr,nullptr}, {K::Knob,nullptr,nullptr} } };
        for (int r = 0; r < 5; ++r)
            for (int c = 0; c < 8; ++c)
                if (grid[r][c].id != nullptr) addCell (grid[r][c], c, r);

        // presets
        presetBox.setBounds (ui::W - 24 - 90 - 90 - 10 - 380, 22, 380, 36);
        saveBtn.setBounds (ui::W - 24 - 90 - 90 - 5, 22, 90, 36);
        delBtn.setBounds (ui::W - 24 - 90, 22, 90, 36);
        addAndMakeVisible (presetBox); addAndMakeVisible (saveBtn); addAndMakeVisible (delBtn);
        presetBox.onChange = [this]
        {
            const auto n = presetBox.getText();
            if (proc.applyPreset (n)) delBtn.setEnabled (proc.isUserPreset (n));
        };
        saveBtn.onClick = [this] { askSave(); };
        delBtn.onClick = [this] { askDelete(); };
        refreshPresets (proc.currentPreset());
    }
    ~Content() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (ui::bg);
        g.setColour (ui::gold);
        g.setFont (juce::Font (juce::FontOptions (34.f, juce::Font::bold)));
        g.drawText ("VOIX DOREE", 26, 14, 420, 52, juce::Justification::centredLeft);
    }
};

// ------------------------------------------------------------ editeur
VocalChainEditor::VocalChainEditor (VocalChainProcessor& p) : AudioProcessorEditor (p)
{
    content = std::make_unique<Content> (p);
    addAndMakeVisible (*content);
    // Keep the editor at its native design resolution: scaling the entire
    // component makes knob legends and value text look soft in the host.
    setResizable (false, false);
    setSize (ui::W, ui::H);
}
VocalChainEditor::~VocalChainEditor() = default;

void VocalChainEditor::resized()
{
    content->setBounds (0, 0, ui::W, ui::H);
}
