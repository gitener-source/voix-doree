#include "PluginEditor.h"
#include "Presets.h"

namespace
{
using APVTS = juce::AudioProcessorValueTreeState;

// ------------------------------------------------------------ look & feel
struct VdLook : juce::LookAndFeel_V4
{
    float scale = 1.f;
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
        const float rad = d * 0.5f - 4.f * scale;

        g.setColour (juce::Colour (0xff1d1d36)); g.fillEllipse (r.reduced (8.f * scale));

        juce::Path trk; trk.addCentredArc (c.x, c.y, rad, rad, 0.f, a0, a1, true);
        g.setColour (ui::track); g.strokePath (trk, juce::PathStrokeType (5.f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;
        const float zeroPos = bipolar ? (float) s.valueToProportionOfLength (0.0) : 0.f;
        const float angA = a0 + zeroPos * (a1 - a0), angB = a0 + pos * (a1 - a0);
        juce::Path val; val.addCentredArc (c.x, c.y, rad, rad, 0.f, std::min (angA, angB), std::max (angA, angB), true);
        g.setColour (ui::gold); g.strokePath (val, juce::PathStrokeType (5.f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const auto thumb = c.getPointOnCircumference (rad, angB);
        g.setColour (ui::cream); g.fillEllipse (juce::Rectangle<float> (13.f * scale, 13.f * scale).withCentre (thumb));

        // legende au centre : lignes coupees a la main, police a taille entiere, aucun etirement => texte net
        const auto inner = r.reduced (d * 0.12f);
        g.setColour (s.isMouseOverOrDragging() ? juce::Colours::white : ui::cream);
        float fs = 16.f * scale;
        auto makeFont = [] (float h) { return juce::Font (juce::FontOptions ("Segoe UI", h, juce::Font::bold)); };

        juce::StringArray words; words.addTokens (s.getName(), " ", "");
        float maxWord = 1.f;
        for (auto& w : words) maxWord = std::max (maxWord, juce::GlyphArrangement::getStringWidth (makeFont (fs), w));
        if (maxWord > inner.getWidth()) fs = std::floor (fs * inner.getWidth() / maxWord);
        const auto font = makeFont (fs);
        g.setFont (font);

        juce::StringArray lines; juce::String cur;
        for (auto& w : words)
        {
            const auto t = cur.isEmpty() ? w : cur + " " + w;
            if (cur.isNotEmpty() && juce::GlyphArrangement::getStringWidth (font, t) > inner.getWidth()) { lines.add (cur); cur = w; }
            else cur = t;
        }
        if (cur.isNotEmpty()) lines.add (cur);

        const int lh = (int) std::ceil (fs * 1.2f);
        int ty = juce::roundToInt (c.y - (float) (lh * lines.size()) * 0.5f);
        const int tx = juce::roundToInt (inner.getX()), wdt = juce::roundToInt (inner.getWidth());
        for (auto& ln : lines) { g.drawText (ln, tx, ty, wdt, lh, juce::Justification::centred, false); ty += lh; }
    }

    void drawLabel (juce::Graphics& g, juce::Label& l) override
    {
        auto b = l.getLocalBounds().toFloat();
        g.setColour (ui::field); g.fillRoundedRectangle (b, 4.f * scale);
        if (l.getCurrentTextEditor() == nullptr)
        {
            g.setColour (juce::Colours::white); g.setFont (juce::Font (juce::FontOptions (15.f * scale)));
            g.drawText (l.getText(), l.getLocalBounds(), l.getJustificationType(), true);
        }
        g.setColour (ui::panelLine); g.drawRoundedRectangle (b.reduced (0.5f), 4.f * scale, 1.f);
    }
};

// ------------------------------------------------------------ widgets
struct Knob
{
    juce::Slider slider { juce::Slider::RotaryVerticalDrag, juce::Slider::TextBoxBelow };
    std::unique_ptr<APVTS::SliderAttachment> att;

    Knob (juce::Component& parent, APVTS& apvts, const juce::String& id, const juce::String& name)
    {
        parent.addAndMakeVisible (slider);
        slider.setName (name);
        slider.setRotaryParameters (1.25f * juce::MathConstants<float>::pi, 2.75f * juce::MathConstants<float>::pi, true);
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
    float sc = 1.f;
    std::vector<std::pair<juce::Component*, juce::Rectangle<int>>> items;   // composant + position "design" (1104 x 840)

    void place (juce::Component& c, juce::Rectangle<int> r) { items.push_back ({ &c, r }); }
    void resized() override
    {
        sc = (float) getWidth() / (float) ui::W;
        look.scale = sc;
        for (auto& it : items)
        {
            auto& r = it.second;
            it.first->setBounds (juce::roundToInt (r.getX() * sc), juce::roundToInt (r.getY() * sc),
                                 juce::roundToInt (r.getWidth() * sc), juce::roundToInt (r.getHeight() * sc));
        }
        for (auto& k : knobs) k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::roundToInt (88 * sc), juce::roundToInt (22 * sc));
        repaint();
    }

    void addCell (const Cell& c, int col, int row)
    {
        const int cx = ui::Margin + col * ui::ColW + ui::ColW / 2;
        const int top = ui::Top + row * ui::RowH;
        switch (c.kind)
        {
            case Kind::Knob:
                knobs.push_back (std::make_unique<Knob> (*this, proc.apvts, c.id, c.name));
                place (knobs.back()->slider, { cx - 62, top, 124, 140 });
                break;
            case Kind::Toggle:
            {
                auto b = std::make_unique<juce::TextButton> (c.name);
                b->setClickingTogglesState (true);
                addAndMakeVisible (*b);
                place (*b, { cx - 52, top + 44, 104, 44 });
                bAtts.push_back (std::make_unique<APVTS::ButtonAttachment> (proc.apvts, c.id, *b));
                buttons.push_back (std::move (b));
                break;
            }
            case Kind::Combo:
            {
                auto l = std::make_unique<juce::Label>();
                l->setText (c.name, juce::dontSendNotification);
                l->setJustificationType (juce::Justification::centred);
                l->setFont (juce::Font (juce::FontOptions (14.f, juce::Font::bold)));
                l->setColour (juce::Label::textColourId, ui::cream);
                addAndMakeVisible (*l); place (*l, { cx - 56, top + 36, 112, 20 }); labels.push_back (std::move (l));
                auto cb = std::make_unique<juce::ComboBox>();
                if (auto* pc = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (c.id))) cb->addItemList (pc->choices, 1);
                addAndMakeVisible (*cb); place (*cb, { cx - 56, top + 60, 112, 30 });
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
        place (presetBox, { ui::W - 24 - 90 - 90 - 10 - 380, 22, 380, 36 });
        place (saveBtn, { ui::W - 24 - 90 - 90 - 5, 22, 90, 36 });
        place (delBtn, { ui::W - 24 - 90, 22, 90, 36 });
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
        g.setFont (juce::Font (juce::FontOptions (34.f * sc, juce::Font::bold)));
        g.drawText ("VOIX DOREE", juce::roundToInt (26 * sc), juce::roundToInt (14 * sc), juce::roundToInt (420 * sc), juce::roundToInt (52 * sc), juce::Justification::centredLeft);
    }
};

// ------------------------------------------------------------ editeur
VocalChainEditor::VocalChainEditor (VocalChainProcessor& p) : AudioProcessorEditor (p)
{
    content = std::make_unique<Content> (p);
    addAndMakeVisible (*content);
    setResizable (true, true);
    setResizeLimits (552, 420, 1656, 1260);
    getConstrainer()->setFixedAspectRatio ((double) ui::W / (double) ui::H);
    setSize (ui::W, ui::H);
}
VocalChainEditor::~VocalChainEditor() = default;

// Texte net sous Windows : on demande a JUCE de dessiner avec Direct2D / DirectWrite (rendu de texte natif)
// au lieu du moteur logiciel, qui adoucit les lettres.
void VocalChainEditor::parentHierarchyChanged()
{
    juce::AudioProcessorEditor::parentHierarchyChanged();
   #if JUCE_WINDOWS
    if (! d2dTried)
        if (auto* peer = getPeer())
        {
            d2dTried = true;
            const auto engines = peer->getAvailableRenderingEngines();
            for (int i = 0; i < engines.size(); ++i)
                if (engines[i].containsIgnoreCase ("direct2d")) { peer->setCurrentRenderingEngine (i); break; }
        }
   #endif
}

void VocalChainEditor::resized()
{
    content->setBounds (getLocalBounds());
}
