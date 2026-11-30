#include "PluginEditor.h"
#include <cmath>

namespace
{
    const juce::Colour textLight   (0xffe8eaed);
    const juce::Colour textDim     (0xffc3c7cc);
    const juce::Colour accentGreen (0xff2f855a);

    juce::Font makeFont (float size, int style = juce::Font::plain)
    {
        return juce::Font (juce::FontOptions (size, style));
    }
}

//==============================================================================
RetroLookAndFeel::RetroLookAndFeel()
{
    setColour (juce::ComboBox::textColourId, textLight);
    setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1b1d20));
    setColour (juce::PopupMenu::textColourId, textLight);
    setColour (juce::PopupMenu::headerTextColourId, textDim);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accentGreen);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);

    setColour (juce::TextButton::textColourOffId, textLight);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);

    setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff25272b));
    setColour (juce::AlertWindow::textColourId, textLight);
    setColour (juce::AlertWindow::outlineColourId, juce::Colour (0xff4a4e54));
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff131417));
    setColour (juce::TextEditor::textColourId, textLight);
    setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff4a4e54));
    setColour (juce::TextEditor::focusedOutlineColourId, accentGreen);
    setColour (juce::TextEditor::highlightColourId, accentGreen);
}

void RetroLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                         float pos, float startAngle, float endAngle,
                                         juce::Slider&)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float size  = juce::jmin (bounds.getWidth(), bounds.getHeight());
    const auto c      = bounds.getCentre();
    const float R     = size * 0.5f;
    const float body  = R * 0.68f;
    const float angle = startAngle + pos * (endAngle - startAngle);

    // Anillo de lucecitas: se encienden en verde hasta el valor actual
    for (int i = 0; i <= 10; ++i)
    {
        const float frac = (float) i / 10.0f;
        const float a    = startAngle + (endAngle - startAngle) * frac;
        const float tr   = R * 0.93f;
        const float px   = c.x + std::sin (a) * tr;
        const float py   = c.y - std::cos (a) * tr;

        if (frac <= pos + 0.001f)
        {
            g.setColour (accentGreen.withAlpha (0.35f));
            g.fillEllipse (px - 4.2f, py - 4.2f, 8.4f, 8.4f);
            g.setColour (accentGreen.brighter (0.3f));
            g.fillEllipse (px - 2.2f, py - 2.2f, 4.4f, 4.4f);
        }
        else
        {
            g.setColour (juce::Colour (0xff3a3d42));
            g.fillEllipse (px - 1.5f, py - 1.5f, 3.0f, 3.0f);
        }
    }

    // Arco activo
    juce::Path arc;
    arc.addCentredArc (c.x, c.y, R * 0.80f, R * 0.80f, 0.0f, startAngle, angle, true);
    g.setColour (accentGreen);
    g.strokePath (arc, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));

    // Sombra y cuerpo metálico oscuro
    g.setColour (juce::Colour (0x99000000));
    g.fillEllipse (c.x - body + 1.0f, c.y - body + 3.0f, body * 2.0f, body * 2.0f);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5d6066), c.x, c.y - body,
                                             juce::Colour (0xff1b1d20), c.x, c.y + body, false));
    g.fillEllipse (c.x - body, c.y - body, body * 2.0f, body * 2.0f);
    g.setColour (juce::Colour (0xff090a0b));
    g.drawEllipse (c.x - body, c.y - body, body * 2.0f, body * 2.0f, 1.4f);

    // Tapa interior
    const float cap = body * 0.70f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2c30), c.x, c.y - cap,
                                             juce::Colour (0xff44474c), c.x, c.y + cap, false));
    g.fillEllipse (c.x - cap, c.y - cap, cap * 2.0f, cap * 2.0f);
    g.setColour (juce::Colour (0xff6f737a));
    g.drawEllipse (c.x - cap, c.y - cap, cap * 2.0f, cap * 2.0f, 1.0f);

    // Indicador
    const float sa = std::sin (angle), ca = -std::cos (angle);
    g.setColour (juce::Colour (0xfff0f2f4));
    g.drawLine (c.x + sa * body * 0.30f, c.y + ca * body * 0.30f,
                c.x + sa * body * 0.92f, c.y + ca * body * 0.92f, 3.2f);
}

void RetroLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                     int, int, int, int, juce::ComboBox&)
{
    const auto b = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height);
    g.setColour (juce::Colour (0xff1b1d20));
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (juce::Colour (0xff50555c));
    g.drawRoundedRectangle (b.reduced (0.5f), 4.0f, 1.0f);

    juce::Path p;
    const float cx = (float) width - 12.0f, cy = (float) height * 0.5f;
    p.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour (textLight);
    g.fillPath (p);
}

void RetroLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                             const juce::Colour&, bool highlighted, bool down)
{
    const auto b = button.getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (down ? accentGreen : (highlighted ? juce::Colour (0xff2c2f33) : juce::Colour (0xff1b1d20)));
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (juce::Colour (0xff50555c));
    g.drawRoundedRectangle (b, 4.0f, 1.0f);
}

//==============================================================================
void LcdComponent::paint (juce::Graphics& g)
{
    const auto b  = getLocalBounds().toFloat();
    const auto in = b.reduced (7.0f);

    g.setColour (juce::Colour (0xff050606));
    g.fillRoundedRectangle (b, 9.0f);
    g.setColour (juce::Colour (0xff3b3e44));
    g.drawRoundedRectangle (b.reduced (1.0f), 9.0f, 1.5f);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0f1d17), in.getX(), in.getY(),
                                             juce::Colour (0xff07100c), in.getX(), in.getBottom(), false));
    g.fillRoundedRectangle (in, 4.0f);

    // Cuadrícula
    g.setColour (accentGreen.withAlpha (0.10f));
    for (int i = 1; i < 8; ++i)
        g.drawVerticalLine ((int) (in.getX() + in.getWidth() * (float) i / 8.0f), in.getY(), in.getBottom());
    for (int i = 1; i < 4; ++i)
        g.drawHorizontalLine ((int) (in.getY() + in.getHeight() * (float) i / 4.0f), in.getX(), in.getRight());
    g.setColour (accentGreen.withAlpha (0.25f));
    g.drawHorizontalLine ((int) in.getCentreY(), in.getX(), in.getRight());

    // Forma de onda del sonido de salida
    const auto area = in.reduced (2.0f, 8.0f);
    const int n = (int) scope.size();
    if (n > 1)
    {
        juce::Path p;
        const int pts = juce::jmax (2, (int) area.getWidth());
        const float cy  = area.getCentreY();
        const float amp = area.getHeight() * 0.5f;

        for (int i = 0; i < pts; ++i)
        {
            const int idx = (int) ((double) i / (double) (pts - 1) * (double) (n - 1));
            const float s = juce::jlimit (-1.0f, 1.0f, scope[(size_t) idx] * 1.8f);
            const float px = area.getX() + area.getWidth() * (float) i / (float) (pts - 1);
            const float py = cy - s * amp;
            if (i == 0) p.startNewSubPath (px, py);
            else        p.lineTo (px, py);
        }

        g.setColour (accentGreen.withAlpha (0.30f));
        g.strokePath (p, juce::PathStrokeType (5.0f));
        g.setColour (accentGreen.brighter (0.7f));
        g.strokePath (p, juce::PathStrokeType (1.6f));
    }

    const auto mono = juce::Font::getDefaultMonospacedFontName();

    // Nombre del preset
    g.setColour (accentGreen.brighter (0.5f).withAlpha (0.9f));
    g.setFont (juce::Font (juce::FontOptions (mono, 11.0f, juce::Font::bold)));
    g.drawText (presetName.toUpperCase(), in.reduced (8.0f, 5.0f).removeFromTop (14.0f),
                juce::Justification::centredLeft);

    // Lectura de la perilla que se está moviendo
    const double remaining = flashUntil - juce::Time::getMillisecondCounterHiRes();
    if (remaining > 0.0)
    {
        const float alpha = juce::jlimit (0.0f, 1.0f, (float) (remaining / 400.0));
        g.setColour (juce::Colour (0xff050606).withAlpha (0.65f * alpha));
        g.fillRoundedRectangle (in.reduced (22.0f, 0.0f).removeFromBottom (28.0f).translated (0.0f, -4.0f), 4.0f);

        g.setColour (juce::Colours::white.withAlpha (alpha));
        g.setFont (juce::Font (juce::FontOptions (mono, 15.0f, juce::Font::bold)));
        g.drawText (flashName + "  " + flashValue,
                    in.reduced (22.0f, 0.0f).removeFromBottom (28.0f).translated (0.0f, -4.0f),
                    juce::Justification::centred);
    }
}

//==============================================================================
Acid303Editor::Acid303Editor (Acid303Processor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);

    auto pct  = [] (double v) { return juce::String ((int) std::round (v * 100.0)) + "%"; };
    auto hz   = [] (double v) { return juce::String ((int) std::round (v)) + " Hz"; };
    auto secs = [] (double v) { return juce::String (v, 2) + " s"; };
    auto ms   = [] (double v) { return juce::String ((int) std::round (v)) + " ms"; };
    auto cts  = [] (double v) { return juce::String (v, 1) + " ct"; };

    cutoff = addKnob ("cutoff", "cutoff", "CUTOFF",  hz);
    reso   = addKnob ("reso",   "res",    "RESO",    pct);
    envmod = addKnob ("envmod", "env",    "ENV MOD", pct);
    decay  = addKnob ("decay",  "dec",    "DECAY",   secs);

    accent = addKnob ("accent", "accent", "ACCENT",  pct);
    slide  = addKnob ("slide",  "slide",  "SLIDE",   ms);
    dist   = addKnob ("dist",   "drive",  "DRIVE",   pct);
    volume = addKnob ("volume", "vol",    "VOLUME",  pct);

    tune   = addKnob ("tune",   "tune",   "TUNE",    cts);
    sub    = addKnob ("sub",    "sub",    "SUB",     pct);
    thick  = addKnob ("thick",  "thick",  "THICK",   pct);
    drift  = addKnob ("drift",  "drift",  "DRIFT",   pct);

    dmix   = addKnob ("dmix",   "mix",    "DLY MIX", pct);
    dfb    = addKnob ("dfb",    "f-back", "DLY FB",  pct);

    rsize  = addKnob ("rsize",  "size",   "REV SIZE", pct);
    rmix   = addKnob ("rmix",   "mix",    "REV MIX",  pct);

    waveBox.addItemList (juce::StringArray { "Saw", "Square" }, 1);
    delayTimeBox.addItemList (juce::StringArray { "Time 1/16", "Time 1/8", "Time 3/16", "Time 1/4" }, 1);
    addAndMakeVisible (waveBox);
    addAndMakeVisible (delayTimeBox);
    waveAtt      = std::make_unique<ComboBoxAttachment> (proc.apvts, "wave", waveBox);
    delayTimeAtt = std::make_unique<ComboBoxAttachment> (proc.apvts, "dtime", delayTimeBox);

    // Presets
    addAndMakeVisible (presetBox);
    addAndMakeVisible (prevBtn);
    addAndMakeVisible (nextBtn);
    addAndMakeVisible (saveBtn);

    rebuildPresetList();

    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id >= 1000)
        {
            const int idx = id - 1000;
            if (idx < userFiles.size())
                proc.loadUserPreset (userFiles[idx]);
        }
        else if (id >= 1)
        {
            proc.loadFactoryPreset (id - 1);
        }

        lcd.setPresetName (proc.getCurrentPresetName());
        lcd.flash ("PRESET", proc.getCurrentPresetName().toUpperCase());
    };

    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (1); };
    saveBtn.onClick = [this] { askPresetNameAndSave(); };

    lcd.setPresetName (proc.getCurrentPresetName());
    addAndMakeVisible (lcd);

    setSize (880, 540);
    startTimerHz (30);
}

Acid303Editor::~Acid303Editor()
{
    stopTimer();

    if (saveWindow != nullptr)
    {
        saveWindow->setLookAndFeel (nullptr);
        saveWindow->exitModalState (0);
    }

    setLookAndFeel (nullptr);
}

void Acid303Editor::timerCallback()
{
    constexpr int total = 3072, window = 1024, searchRange = 2048;

    scopeSnap.resize ((size_t) total);
    proc.copyScope (scopeSnap.data(), total);

    // Disparo: primer cruce por cero ascendente para que la onda se vea estable
    int start = 0;
    for (int i = 1; i < searchRange; ++i)
    {
        if (scopeSnap[(size_t) (i - 1)] < 0.0f && scopeSnap[(size_t) i] >= 0.0f)
        {
            start = i;
            break;
        }
    }

    scopeWindow.assign (scopeSnap.begin() + start, scopeSnap.begin() + start + window);
    lcd.setScope (scopeWindow);
}

void Acid303Editor::rebuildPresetList()
{
    presetBox.clear (juce::dontSendNotification);

    const auto factory = Acid303Processor::getFactoryPresetNames();
    presetBox.addSectionHeading ("Factory");
    for (int i = 0; i < factory.size(); ++i)
        presetBox.addItem (factory[i], 1 + i);

    userFiles = proc.getUserPresetFiles();
    if (userFiles.size() > 0)
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("User");
        for (int j = 0; j < userFiles.size(); ++j)
            presetBox.addItem (userFiles[j].getFileNameWithoutExtension(), 1000 + j);
    }

    const auto current = proc.getCurrentPresetName();
    presetBox.setTextWhenNothingSelected (current);

    int idToSelect = 0;
    for (int i = 0; i < factory.size(); ++i)
        if (factory[i] == current) idToSelect = 1 + i;
    for (int j = 0; j < userFiles.size(); ++j)
        if (userFiles[j].getFileNameWithoutExtension() == current) idToSelect = 1000 + j;

    if (idToSelect > 0)
        presetBox.setSelectedId (idToSelect, juce::dontSendNotification);
}

void Acid303Editor::stepPreset (int direction)
{
    const int n = presetBox.getNumItems();
    if (n == 0)
        return;

    int idx = presetBox.getSelectedItemIndex();
    idx = (idx + direction + n) % n;
    presetBox.setSelectedItemIndex (idx, juce::sendNotification);
}

void Acid303Editor::askPresetNameAndSave()
{
    if (saveWindow != nullptr)
        return;

    auto* w = new juce::AlertWindow ("Guardar preset", "Nombre del preset:",
                                     juce::MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel (&laf);
    w->addTextEditor ("name", "", "");
    w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    saveWindow = w;

    juce::Component::SafePointer<Acid303Editor> safeThis (this);

    w->enterModalState (true,
                        juce::ModalCallbackFunction::create ([safeThis, w] (int result)
                        {
                            if (result != 1 || safeThis.getComponent() == nullptr)
                                return;

                            safeThis->saveCurrentPreset (w->getTextEditorContents ("name"));
                        }),
                        true);
}

void Acid303Editor::saveCurrentPreset (juce::String name)
{
    name = name.trim();
    if (name.isEmpty())
        name = "User " + juce::String (userFiles.size() + 1);

    if (proc.saveUserPreset (name))
    {
        rebuildPresetList();
        lcd.setPresetName (proc.getCurrentPresetName());
        lcd.flash ("SAVED", proc.getCurrentPresetName().toUpperCase());
    }
    else
    {
        lcd.flash ("ERROR", "NO SE GUARDO");
    }
}

Acid303Editor::Knob* Acid303Editor::addKnob (const juce::String& paramId, const juce::String& labelText,
                                             const juce::String& lcdName,
                                             std::function<juce::String (double)> fmt)
{
    auto k = std::make_unique<Knob>();

    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    k->slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                   juce::MathConstants<float>::pi * 2.8f, true);
    k->slider.setMouseDragSensitivity (180);

    k->attachment = std::make_unique<SliderAttachment> (proc.apvts, paramId, k->slider);

    if (auto* prm = proc.apvts.getParameter (paramId))
        k->slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));

    k->slider.textFromValueFunction = fmt;

    auto* s = &k->slider;
    k->slider.onValueChange = [this, lcdName, s]
    {
        // Solo mostrar la lectura cuando el usuario toca la perilla
        if (s->isMouseOverOrDragging())
            lcd.flash (lcdName, s->getTextFromValue (s->getValue()));
    };

    k->label.setText (labelText, juce::dontSendNotification);
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setFont (makeFont (14.0f));
    k->label.setColour (juce::Label::textColourId, textDim);
    k->label.setInterceptsMouseClicks (false, false);

    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);

    knobs.push_back (std::move (k));
    return knobs.back().get();
}

void Acid303Editor::layoutKnobs (juce::Rectangle<int> area, std::initializer_list<Knob*> items, int cols)
{
    const int n    = (int) items.size();
    const int rows = (n + cols - 1) / cols;
    const int rowH = juce::jmin (area.getHeight() / rows, 124);
    const int cellW = area.getWidth() / cols;

    auto grid = area.withSizeKeepingCentre (cellW * cols, rowH * rows);

    int i = 0;
    for (auto* k : items)
    {
        const int r = i / cols, c = i % cols;
        auto cell = juce::Rectangle<int> (grid.getX() + c * cellW, grid.getY() + r * rowH, cellW, rowH);
        k->label.setBounds (cell.removeFromBottom (20));
        k->slider.setBounds (cell.reduced (4));
        ++i;
    }
}

void Acid303Editor::resized()
{
    const int m = 12;
    auto area = getLocalBounds().reduced (m);

    auto topRow = area.removeFromTop (270);
    area.removeFromTop (m);
    auto botRow = area;

    auto filterB = topRow.removeFromLeft (290);
    topRow.removeFromLeft (m);
    auto ampB = topRow.removeFromRight (290);
    topRow.removeFromRight (m);
    auto center = topRow;

    auto oscB = botRow.removeFromLeft (340);
    botRow.removeFromLeft (m);
    auto dlyB = botRow.removeFromLeft (280);
    botRow.removeFromLeft (m);
    auto revB = botRow;

    panels[0] = { "Filter Modifier", filterB, 0 };
    panels[1] = { "Amp Modifier",    ampB,    0 };
    panels[2] = { "Oscillator",      oscB,    120 };
    panels[3] = { "Delay",           dlyB,    120 };
    panels[4] = { "Reverb",          revB,    0 };

    auto content = [] (juce::Rectangle<int> b) { return b.reduced (8).withTrimmedTop (30); };

    layoutKnobs (content (filterB), { cutoff, reso, envmod, decay }, 2);
    layoutKnobs (content (ampB),    { accent, slide, dist, volume },  2);
    layoutKnobs (content (oscB),    { tune, sub, thick, drift },      4);
    layoutKnobs (content (dlyB),    { dmix, dfb },                    2);
    layoutKnobs (content (revB),    { rsize, rmix },                  2);

    waveBox.setBounds (oscB.getRight() - 12 - 104, oscB.getY() + 9, 104, 22);
    delayTimeBox.setBounds (dlyB.getRight() - 12 - 104, dlyB.getY() + 9, 104, 22);

    // Columna central: logo, barra de presets, pantalla
    logoRect = { center.getX(), center.getY() + 2, center.getWidth(), 52 };

    auto bar = juce::Rectangle<int> (center.getX() + 4, center.getY() + 58, center.getWidth() - 8, 26);
    prevBtn.setBounds (bar.removeFromLeft (28));
    bar.removeFromLeft (4);
    saveBtn.setBounds (bar.removeFromRight (54));
    bar.removeFromRight (4);
    nextBtn.setBounds (bar.removeFromRight (28));
    bar.removeFromRight (4);
    presetBox.setBounds (bar);

    lcd.setBounds (center.getX() + 4, center.getY() + 92, center.getWidth() - 8, 146);
    captionRect = { center.getX(), lcd.getBottom() + 6, center.getWidth(), 20 };

    // Fondo negro con degradado y textura sutil
    background = juce::Image (juce::Image::ARGB, juce::jmax (1, getWidth()), juce::jmax (1, getHeight()), true);
    juce::Graphics ig (background);
    ig.setGradientFill (juce::ColourGradient (juce::Colour (0xff16171a), 0.0f, 0.0f,
                                              juce::Colour (0xff070708), 0.0f, (float) getHeight(), false));
    ig.fillAll();

    juce::Random r (42);
    for (int i = 0; i < 7000; ++i)
    {
        ig.setColour (juce::Colour::fromFloatRGBA (1.0f, 1.0f, 1.0f, r.nextFloat() * 0.035f));
        ig.fillRect (r.nextInt (getWidth()), r.nextInt (getHeight()), 1, 1);
    }
}

void Acid303Editor::drawPanel (juce::Graphics& g, const Panel& p)
{
    const auto b = p.bounds.toFloat();

    // Sombra
    g.setColour (juce::Colour (0x99000000));
    g.fillRoundedRectangle (b.translated (0.0f, 3.0f), 7.0f);

    // Panel gris (se separa del fondo negro)
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff35383d), b.getX(), b.getY(),
                                             juce::Colour (0xff26282c), b.getX(), b.getBottom(), false));
    g.fillRoundedRectangle (b, 7.0f);
    g.setColour (juce::Colour (0xff4b4f55));
    g.drawRoundedRectangle (b.reduced (0.5f), 7.0f, 1.0f);

    // Línea superior del encabezado
    g.setColour (juce::Colour (0xff8b9097));
    g.fillRect (b.getX() + 10.0f, b.getY() + 8.0f, b.getWidth() - 20.0f, 2.0f);

    // Título
    g.setColour (textLight);
    g.setFont (makeFont (16.0f, juce::Font::bold));
    g.drawText (p.title, p.bounds.getX() + 12, p.bounds.getY() + 12, 180, 20,
                juce::Justification::centredLeft);

    // Rayas diagonales
    const float textW = (float) p.title.length() * 9.2f;
    const float sx    = (float) p.bounds.getX() + 12.0f + textW + 8.0f;
    const float ex    = (float) p.bounds.getRight() - 12.0f - (float) p.reserveRight;
    const float sy    = (float) p.bounds.getY() + 14.0f;

    g.setColour (juce::Colour (0xff5a5f66));
    for (float xx = sx; xx < ex - 8.0f; xx += 6.0f)
        g.drawLine (xx, sy + 16.0f, xx + 8.0f, sy, 1.6f);
}

void Acid303Editor::paint (juce::Graphics& g)
{
    g.drawImageAt (background, 0, 0);

    for (const auto& p : panels)
        drawPanel (g, p);

    // Logo estilo placa: recuadro oscuro con borde, letras gruesas separadas y subrayado
    {
        const auto badge = juce::Rectangle<float> (0.0f, 0.0f, 190.0f, 42.0f)
                               .withCentre (logoRect.toFloat().getCentre());

        g.setColour (juce::Colour (0x99000000));
        g.fillRoundedRectangle (badge.translated (0.0f, 2.0f), 4.0f);

        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff17181b), badge.getX(), badge.getY(),
                                                 juce::Colour (0xff09090a), badge.getX(), badge.getBottom(), false));
        g.fillRoundedRectangle (badge, 4.0f);
        g.setColour (juce::Colour (0xff8b9097));
        g.drawRoundedRectangle (badge.reduced (0.5f), 4.0f, 1.5f);

        const auto logoFont = makeFont (25.0f, juce::Font::bold).withExtraKerningFactor (0.22f);
        const juce::String logoText ("MAZVA");

        juce::GlyphArrangement ga;
        ga.addLineOfText (logoFont, logoText, 0.0f, 0.0f);
        const float textW = ga.getBoundingBox (0, -1, true).getWidth();

        g.setColour (textLight);
        g.setFont (logoFont);
        g.drawText (logoText, badge.withTrimmedBottom (4.0f), juce::Justification::centred);

        // Subrayado
        const float ux = badge.getCentreX() - textW * 0.5f;
        g.fillRect (ux, badge.getBottom() - 11.0f, textW, 2.0f);
    }

    g.setColour (juce::Colour (0xff8a8f96));
    g.setFont (makeFont (12.0f));
    g.drawText ("monophonic bass synthesizer", captionRect, juce::Justification::centred);
}
