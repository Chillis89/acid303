#include "PluginEditor.h"
#include <cmath>

namespace
{
    const juce::Colour inkColour    (0xff1f2226);
    const juce::Colour panelColour  (0xffdfe2e5);
    const juce::Colour accentBlue   (0xff2f8fe8);

    juce::Font makeFont (float size, int style = juce::Font::plain)
    {
        return juce::Font (juce::FontOptions (size, style));
    }
}

//==============================================================================
RetroLookAndFeel::RetroLookAndFeel()
{
    setColour (juce::ComboBox::textColourId, inkColour);
    setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xffeef0f2));
    setColour (juce::PopupMenu::textColourId, inkColour);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accentBlue);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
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

    // Marcas alrededor
    g.setColour (juce::Colour (0xff5a5f66));
    for (int i = 0; i <= 10; ++i)
    {
        const float a  = startAngle + (endAngle - startAngle) * (float) i / 10.0f;
        const float tr = R * 0.93f;
        g.fillEllipse (c.x + std::sin (a) * tr - 1.4f, c.y - std::cos (a) * tr - 1.4f, 2.8f, 2.8f);
    }

    // Arco activo (azul)
    juce::Path arc;
    arc.addCentredArc (c.x, c.y, R * 0.80f, R * 0.80f, 0.0f, startAngle, angle, true);
    g.setColour (accentBlue);
    g.strokePath (arc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));

    // Sombra y cuerpo
    g.setColour (juce::Colour (0x45000000));
    g.fillEllipse (c.x - body + 1.0f, c.y - body + 3.0f, body * 2.0f, body * 2.0f);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffbfbfc), c.x, c.y - body,
                                             juce::Colour (0xffbfc3c8), c.x, c.y + body, false));
    g.fillEllipse (c.x - body, c.y - body, body * 2.0f, body * 2.0f);
    g.setColour (juce::Colour (0xff6c7178));
    g.drawEllipse (c.x - body, c.y - body, body * 2.0f, body * 2.0f, 1.2f);

    // Tapa interior
    const float cap = body * 0.70f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffcdd1d5), c.x, c.y - cap,
                                             juce::Colour (0xfff6f7f8), c.x, c.y + cap, false));
    g.fillEllipse (c.x - cap, c.y - cap, cap * 2.0f, cap * 2.0f);
    g.setColour (juce::Colour (0xff9a9fa6));
    g.drawEllipse (c.x - cap, c.y - cap, cap * 2.0f, cap * 2.0f, 1.0f);

    // Indicador
    const float sa = std::sin (angle), ca = -std::cos (angle);
    g.setColour (juce::Colour (0xff1d1f23));
    g.drawLine (c.x + sa * body * 0.30f, c.y + ca * body * 0.30f,
                c.x + sa * body * 0.92f, c.y + ca * body * 0.92f, 3.2f);
}

void RetroLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                     int, int, int, int, juce::ComboBox&)
{
    const auto b = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height);
    g.setColour (juce::Colour (0xffeef0f2));
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (juce::Colour (0xff6c7178));
    g.drawRoundedRectangle (b.reduced (0.5f), 4.0f, 1.0f);

    juce::Path p;
    const float cx = (float) width - 12.0f, cy = (float) height * 0.5f;
    p.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour (inkColour);
    g.fillPath (p);
}

//==============================================================================
void LcdComponent::paint (juce::Graphics& g)
{
    const auto b  = getLocalBounds().toFloat();
    const auto in = b.reduced (7.0f);

    g.setColour (juce::Colour (0xff2a2d33));
    g.fillRoundedRectangle (b, 9.0f);
    g.setColour (juce::Colour (0xff4a4e56));
    g.drawRoundedRectangle (b.reduced (1.0f), 9.0f, 1.5f);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd3e7fc), in.getX(), in.getY(),
                                             juce::Colour (0xff9ec3ea), in.getX(), in.getBottom(), false));
    g.fillRoundedRectangle (in, 4.0f);

    // Líneas de escaneo
    g.setColour (juce::Colour (0x0f000000));
    for (float yy = in.getY(); yy < in.getBottom(); yy += 3.0f)
        g.drawHorizontalLine ((int) yy, in.getX(), in.getRight());

    const juce::Colour text (0xff17324f);
    const auto mono = juce::Font::getDefaultMonospacedFontName();

    g.setColour (text.withAlpha (0.75f));
    g.setFont (juce::Font (juce::FontOptions (mono, 12.0f, juce::Font::bold)));
    g.drawText ("ACID303  //  BASS LINE", in.reduced (10.0f, 6.0f).removeFromTop (18.0f),
                juce::Justification::centredLeft);

    g.setColour (text);
    g.setFont (juce::Font (juce::FontOptions (mono, 26.0f, juce::Font::bold)));
    g.drawText (name, in.withTrimmedTop (34.0f).removeFromTop (44.0f), juce::Justification::centred);

    g.setFont (juce::Font (juce::FontOptions (mono, 20.0f, juce::Font::plain)));
    g.drawText (value, in.withTrimmedTop (80.0f).removeFromTop (34.0f), juce::Justification::centred);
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

    addAndMakeVisible (lcd);

    setSize (880, 540);
}

Acid303Editor::~Acid303Editor()
{
    setLookAndFeel (nullptr);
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
        lcd.setReadout (lcdName, s->getTextFromValue (s->getValue()));
    };

    k->label.setText (labelText, juce::dontSendNotification);
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setFont (makeFont (14.0f));
    k->label.setColour (juce::Label::textColourId, inkColour);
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

    logoRect    = { center.getX(), center.getY() + 6, center.getWidth(), 52 };
    lcd.setBounds (center.getX() + 4, center.getY() + 66, center.getWidth() - 8, 150);
    captionRect = { center.getX(), lcd.getBottom() + 8, center.getWidth(), 20 };

    // Fondo con degradado y textura
    background = juce::Image (juce::Image::ARGB, juce::jmax (1, getWidth()), juce::jmax (1, getHeight()), true);
    juce::Graphics ig (background);
    ig.setGradientFill (juce::ColourGradient (juce::Colour (0xffeceef0), 0.0f, 0.0f,
                                              juce::Colour (0xffcfd2d6), 0.0f, (float) getHeight(), false));
    ig.fillAll();

    juce::Random r (42);
    for (int i = 0; i < 7000; ++i)
    {
        ig.setColour (juce::Colour::fromFloatRGBA (0.0f, 0.0f, 0.0f, r.nextFloat() * 0.045f));
        ig.fillRect (r.nextInt (getWidth()), r.nextInt (getHeight()), 1, 1);
    }
}

void Acid303Editor::drawPanel (juce::Graphics& g, const Panel& p)
{
    const auto b = p.bounds.toFloat();

    g.setColour (juce::Colour (0x30000000));
    g.fillRoundedRectangle (b.translated (0.0f, 2.0f), 7.0f);
    g.setColour (panelColour);
    g.fillRoundedRectangle (b, 7.0f);
    g.setColour (juce::Colour (0xffb0b5bb));
    g.drawRoundedRectangle (b.reduced (0.5f), 7.0f, 1.0f);

    // Línea superior del encabezado
    g.setColour (juce::Colour (0xff2a2c30));
    g.fillRect (b.getX() + 10.0f, b.getY() + 8.0f, b.getWidth() - 20.0f, 2.0f);

    // Título
    g.setColour (inkColour);
    g.setFont (makeFont (16.0f, juce::Font::bold));
    g.drawText (p.title, p.bounds.getX() + 12, p.bounds.getY() + 12, 180, 20,
                juce::Justification::centredLeft);

    // Rayas diagonales
    const float textW = (float) p.title.length() * 9.2f;
    const float sx    = (float) p.bounds.getX() + 12.0f + textW + 8.0f;
    const float ex    = (float) p.bounds.getRight() - 12.0f - (float) p.reserveRight;
    const float sy    = (float) p.bounds.getY() + 14.0f;

    g.setColour (juce::Colour (0xff9aa0a7));
    for (float xx = sx; xx < ex - 8.0f; xx += 6.0f)
        g.drawLine (xx, sy + 16.0f, xx + 8.0f, sy, 1.6f);
}

void Acid303Editor::paint (juce::Graphics& g)
{
    g.drawImageAt (background, 0, 0);

    for (const auto& p : panels)
        drawPanel (g, p);

    // Logo
    g.setColour (inkColour);
    g.setFont (makeFont (44.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("acid303", logoRect, juce::Justification::centred);

    g.setColour (juce::Colour (0xff6c7178));
    g.setFont (makeFont (12.0f));
    g.drawText ("monophonic bass synthesizer", captionRect, juce::Justification::centred);
}
