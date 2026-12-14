#include "PluginEditor.h"

//==============================================================================
// Look and feel
//==============================================================================
VoidLookAndFeel::VoidLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, Pal::bg0);
}

juce::Font VoidLookAndFeel::font (float height, bool bold)
{
    // Bahnschrift ships with Windows 10/11; JUCE falls back to the default sans elsewhere.
    return juce::Font (juce::FontOptions ("Bahnschrift", height,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

juce::Path VoidLookAndFeel::chamfer (juce::Rectangle<float> r, float c)
{
    juce::Path p;
    p.startNewSubPath (r.getX() + c, r.getY());
    p.lineTo (r.getRight(), r.getY());
    p.lineTo (r.getRight(), r.getBottom() - c);
    p.lineTo (r.getRight() - c, r.getBottom());
    p.lineTo (r.getX(), r.getBottom());
    p.lineTo (r.getX(), r.getY() + c);
    p.closeSubPath();
    return p;
}

void VoidLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                        float pos, float a0, float a1, juce::Slider& s)
{
    using namespace juce;

    const Rectangle<float> b ((float) x, (float) y, (float) w, (float) h);
    const float size = jmin (b.getWidth(), b.getHeight());
    const auto  c    = b.getCentre();
    const float r    = size * 0.43f;
    const bool bipolar = (bool) s.getProperties()["bipolar"];
    const float ang    = a0 + pos * (a1 - a0);
    const float startA = bipolar ? 0.5f * (a0 + a1) : a0;
    const float thick  = jmax (2.5f, size * 0.04f);
    const bool hot     = s.isMouseOverOrDragging();

    auto arc = [&] (float rad, float from, float to)
    {
        Path p;
        p.addCentredArc (c.x, c.y, rad, rad, 0.0f, from, to, true);
        return p;
    };
    auto pt = [&] (float rad, float a) { return Point<float> (c.x + rad * std::sin (a), c.y - rad * std::cos (a)); };

    // track
    g.setColour (Pal::track);
    g.strokePath (arc (r, a0, a1), PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));

    // value arc with glow
    const float lo = jmin (startA, ang), hi = jmax (startA, ang);
    const Colour col = Pal::cyan.interpolatedWith (Pal::violet, pos);
    if (hi - lo > 0.002f)
    {
        const auto v = arc (r, lo, hi);
        g.setColour (col.withAlpha (hot ? 0.16f : 0.10f));
        g.strokePath (v, PathStrokeType (thick * 3.4f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (col.withAlpha (0.22f));
        g.strokePath (v, PathStrokeType (thick * 2.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (col);
        g.strokePath (v, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // tick ring
    for (int i = 0; i <= 24; ++i)
    {
        const float t = (float) i / 24.0f;
        const float a = a0 + t * (a1 - a0);
        const bool major = (i % 6) == 0;
        const bool lit = bipolar ? (a >= lo - 0.001f && a <= hi + 0.001f) : (a <= ang + 0.001f);
        g.setColour (lit ? col.withAlpha (0.9f) : Pal::dim.withAlpha (0.55f));
        g.drawLine (Line<float> (pt (r * (major ? 0.70f : 0.74f), a), pt (r * 0.80f, a)),
                    major ? 1.6f : 1.0f);
    }

    // knob body
    const float rd = r * 0.64f;
    g.setGradientFill (ColourGradient (Colour (0xff1e2262), c.x, c.y - rd, Colour (0xff080a1f), c.x, c.y + rd, false));
    g.fillEllipse (c.x - rd, c.y - rd, rd * 2.0f, rd * 2.0f);
    g.setColour (hot ? Pal::cyan.withAlpha(0.8f) : Pal::edge.withAlpha (0.8f));
    g.drawEllipse (c.x - rd, c.y - rd, rd * 2.0f, rd * 2.0f, 1.2f);

    // pointer
    g.setColour (Pal::ice);
    g.drawLine (Line<float> (pt (rd * 0.62f, ang), pt (rd * 0.98f, ang)), 2.2f);
    const auto tip = pt (rd * 0.98f, ang);
    g.setColour (col);
    g.fillEllipse (tip.x - 2.6f, tip.y - 2.6f, 5.2f, 5.2f);

    // value text
    const String txt  = s.getTextFromValue (s.getValue());
    const String unit = s.getProperties().getWithDefault ("unit", "").toString();
    const float fs = size * (size > 150.0f ? 0.15f : 0.18f);
    const float shift = unit.isNotEmpty() ? fs * 0.3f : 0.0f;
    g.setColour (Pal::ice);
    g.setFont (font (fs, true));
    g.drawText (txt, Rectangle<float> (c.x - rd, c.y - fs * 0.6f - shift + 1.0f, rd * 2.0f, fs * 1.2f),
                Justification::centred, false);
    if (unit.isNotEmpty())
    {
        g.setColour (Pal::dim);
        g.setFont (font (fs * 0.62f));
        g.drawText (unit, Rectangle<float> (c.x - rd, c.y + fs * 0.35f, rd * 2.0f, fs * 0.8f),
                    Justification::centredTop, false);
    }
}

void VoidLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hl, bool)
{
    using namespace juce;

    const auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    const Colour acc ((uint32) (int) b.getProperties()["accent"]);
    const bool on = b.getToggleState();
    const auto path = chamfer (r, r.getHeight() * 0.28f);

    if (on)
        g.setGradientFill (ColourGradient (acc.withAlpha (0.34f), r.getX(), r.getY(),
                                           acc.withAlpha (0.08f), r.getRight(), r.getBottom(), false));
    else
        g.setColour (Pal::bg0.withAlpha (0.6f));
    g.fillPath (path);

    g.setColour (on ? acc : (hl ? Pal::text : Pal::edge));
    g.strokePath (path, PathStrokeType (on ? 1.6f : 1.0f));

    const float led = r.getHeight() * 0.26f;
    const Rectangle<float> l (r.getX() + r.getHeight() * 0.5f, r.getCentreY() - led * 0.5f, led, led);
    if (on)
    {
        g.setColour (acc.withAlpha (0.28f));
        g.fillRect (l.expanded (led * 0.5f));
        g.setColour (acc);
        g.fillRect (l);
    }
    else
    {
        g.setColour (Pal::dim);
        g.drawRect (l, 1.0f);
    }

    g.setColour (on ? Pal::ice : Pal::text);
    g.setFont (font (r.getHeight() * 0.40f, on));
    g.drawText (b.getButtonText(),
                Rectangle<float> (l.getRight() + r.getHeight() * 0.3f, r.getY(),
                                  r.getRight() - l.getRight() - r.getHeight() * 0.3f, r.getHeight()),
                Justification::centredLeft, false);
}

void VoidLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                            bool hl, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const auto path = chamfer (r, r.getHeight() * 0.3f);
    g.setColour (down ? Pal::cyan.withAlpha (0.35f)
                      : (hl ? Pal::violet.withAlpha (0.25f) : Pal::bg0.withAlpha (0.6f)));
    g.fillPath (path);
    g.setColour ((hl || down) ? Pal::cyan : Pal::edge);
    g.strokePath (path, juce::PathStrokeType (1.0f));
}

void VoidLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool hl, bool down)
{
    g.setFont (font ((float) b.getHeight() * 0.5f, true));
    g.setColour ((hl || down) ? Pal::ice : Pal::text);
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, false);
}

//==============================================================================
// Scope view
//==============================================================================
namespace
{
    juce::Colour modeColour (int m)
    {
        switch (m)
        {
            case 1:  return Pal::violet;
            case 2:  return Pal::cyan;
            case 3:  return Pal::amber;
            default: return Pal::coral;
        }
    }
}

ScopeView::ScopeView (VoidShiftProcessor& p) : proc (p)
{
    setOpaque (false);
    startTimerHz (30);
}

void ScopeView::timerCallback()
{
    constexpr int N = VoidShiftProcessor::scopeSize;
    const int w = proc.scopeWrite.load (std::memory_order_relaxed);
    for (int i = 0; i < N; ++i)
        local[(size_t) i] = proc.scope[(size_t) ((w + i) & (N - 1))].load (std::memory_order_relaxed);

    const int t = proc.triggerCount.load();
    if (t != lastTrigger) { lastTrigger = t; flash = 1.0f; }
    flash *= 0.88f;

    for (int c = 0; c < 2; ++c)
        lvl[c] = juce::jmax (proc.outPeak[c].load(), lvl[c] * 0.84f);

    repaint();
}

void ScopeView::paint (juce::Graphics& g)
{
    using namespace juce;

    auto b = getLocalBounds().toFloat();
    const float u = b.getWidth() / 264.0f; // design unit
    auto stepsArea = b.removeFromBottom (44.0f * u);
    b.removeFromBottom (6.0f * u);
    auto meterArea = b.removeFromRight (30.0f * u);
    b.removeFromRight (6.0f * u);
    auto wave = b;

    // --- waveform window ---
    const auto frame = VoidLookAndFeel::chamfer (wave, 10.0f * u);
    g.setColour (Pal::bg0.withAlpha (0.85f));
    g.fillPath (frame);

    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (frame);

        g.setColour (Pal::edge.withAlpha (0.16f));
        for (int i = 1; i < 8; ++i)
            g.drawVerticalLine ((int) (wave.getX() + wave.getWidth() * (float) i / 8.0f), wave.getY(), wave.getBottom());
        for (int i = 1; i < 4; ++i)
            g.drawHorizontalLine ((int) (wave.getY() + wave.getHeight() * (float) i / 4.0f), wave.getX(), wave.getRight());
        g.setColour (Pal::edge.withAlpha (0.45f));
        g.drawHorizontalLine ((int) wave.getCentreY(), wave.getX(), wave.getRight());

        if (flash > 0.02f)
        {
            g.setColour (Pal::coral.withAlpha (flash * 0.12f));
            g.fillRect (wave);
        }

        constexpr int N = VoidShiftProcessor::scopeSize;
        const float mid = wave.getCentreY();
        const float amp = wave.getHeight() * 0.46f;

        Path p;
        for (int i = 0; i < N; ++i)
        {
            const float px = wave.getX() + wave.getWidth() * (float) i / (float) (N - 1);
            const float py = mid - jlimit (-1.0f, 1.0f, local[(size_t) i] * 1.6f) * amp;
            if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
        }
        const Colour wc = Pal::cyan.interpolatedWith (Pal::coral, jlimit (0.0f, 1.0f, flash));
        g.setColour (wc.withAlpha (0.10f));
        g.strokePath (p, PathStrokeType (6.0f * u));
        g.setColour (wc.withAlpha (0.25f));
        g.strokePath (p, PathStrokeType (3.0f * u));
        g.setColour (wc);
        g.strokePath (p, PathStrokeType (1.3f * u));

        // glitch tear lines
        if (flash > 0.25f)
        {
            for (int k = 0; k < 3; ++k)
            {
                const float ty = wave.getY() + rng.nextFloat() * wave.getHeight();
                const float tx = wave.getX() + rng.nextFloat() * wave.getWidth() * 0.6f;
                g.setColour ((k == 1 ? Pal::cyan : Pal::coral).withAlpha (0.5f * flash));
                g.fillRect (tx, ty, wave.getWidth() * (0.2f + rng.nextFloat() * 0.4f), (1.0f + rng.nextFloat() * 3.0f) * u);
            }
        }

        // "now" edge
        g.setColour (Pal::ice.withAlpha (0.8f));
        g.fillRect (wave.getRight() - 2.0f * u, wave.getY(), 2.0f * u, wave.getHeight());
    }
    g.setColour (Pal::edge.withAlpha (0.7f));
    g.strokePath (frame, PathStrokeType (1.0f));

    // --- step history ---
    const int cur = proc.currentStep.load();
    const float gap = 3.0f * u;
    const float cw = (stepsArea.getWidth() - gap * 15.0f) / 16.0f;
    for (int i = 0; i < 16; ++i)
    {
        const int m = proc.stepModes[i].load();
        const float cx = stepsArea.getX() + (float) i * (cw + gap);
        const Rectangle<float> cell (cx, stepsArea.getY() + stepsArea.getHeight() * 0.38f,
                                     cw, stepsArea.getHeight() * 0.62f);
        if (i % 4 == 0)
        {
            g.setColour (Pal::dim);
            g.fillRect (cx, stepsArea.getY() + stepsArea.getHeight() * 0.12f, 1.5f * u, stepsArea.getHeight() * 0.2f);
        }
        if (m > 0)
        {
            g.setColour (modeColour (m).withAlpha (0.25f));
            g.fillRect (cell.expanded (2.0f * u));
            g.setColour (modeColour (m));
            g.fillRect (cell);
        }
        else
        {
            g.setColour (Pal::edge.withAlpha (0.28f));
            g.fillRect (cell);
        }
        if (i == cur)
        {
            g.setColour (Pal::ice);
            g.drawRect (cell.expanded (1.5f * u), 1.4f);
        }
    }

    // --- output meters ---
    const float mgap = 4.0f * u;
    const float mw = (meterArea.getWidth() - mgap) / 2.0f;
    constexpr int segs = 16;
    for (int c = 0; c < 2; ++c)
    {
        const float db = Decibels::gainToDecibels (lvl[c], -60.0f);
        const int lit = (int) std::round (jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f) * (float) segs);
        const float mx = meterArea.getX() + (float) c * (mw + mgap);
        const float sh = meterArea.getHeight() / (float) segs;
        for (int sIdx = 0; sIdx < segs; ++sIdx)
        {
            const float frac = (float) sIdx / (float) (segs - 1);
            const Colour sc = frac < 0.6f ? Pal::cyan.interpolatedWith (Pal::violet, frac / 0.6f)
                                          : Pal::violet.interpolatedWith (Pal::coral, (frac - 0.6f) / 0.4f);
            const float sy = meterArea.getBottom() - (float) (sIdx + 1) * sh;
            g.setColour (sIdx < lit ? sc : Pal::edge.withAlpha (0.25f));
            g.fillRect (mx, sy + 1.0f, mw, sh - 2.0f);
        }
    }
}

//==============================================================================
// Editor
//==============================================================================
VoidShiftEditor::VoidShiftEditor (VoidShiftProcessor& p)
    : AudioProcessorEditor (&p), proc (p), scope (p)
{
    setLookAndFeel (&laf);

    auto setupKnob = [this] (juce::Slider& s, bool bipolar, const juce::String& unit)
    {
        s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                               juce::MathConstants<float>::pi * 2.8f, true);
        s.setMouseDragSensitivity (220);
        s.getProperties().set ("bipolar", bipolar);
        s.getProperties().set ("unit", unit);
        addAndMakeVisible (s);
    };
    setupKnob (pitch,   true,  "semitones");
    setupKnob (formant, true,  "semitones");
    setupKnob (mix,     false, "");
    setupKnob (chance,  false, "");
    setupKnob (rate,    false, "");
    setupKnob (crush,   false, "");
    setupKnob (decim,   false, "");
    setupKnob (gain,    true,  "dB");

    aPitch   = std::make_unique<SA> (proc.apvts, "pitch",   pitch);
    aFormant = std::make_unique<SA> (proc.apvts, "formant", formant);
    aMix     = std::make_unique<SA> (proc.apvts, "mix",     mix);
    aChance  = std::make_unique<SA> (proc.apvts, "chance",  chance);
    aRate    = std::make_unique<SA> (proc.apvts, "rate",    rate);
    aCrush   = std::make_unique<SA> (proc.apvts, "crush",   crush);
    aDecim   = std::make_unique<SA> (proc.apvts, "decim",   decim);
    aGain    = std::make_unique<SA> (proc.apvts, "gain",    gain);

    // readouts (set after the attachments, which install their own text functions)
    auto oneDecimal = [] (double v) { return juce::String (v, 1); };
    auto percent    = [] (double v) { return juce::String ((int) std::lround (v * 100.0)) + "%"; };
    pitch.textFromValueFunction   = oneDecimal;
    formant.textFromValueFunction = oneDecimal;
    gain.textFromValueFunction    = oneDecimal;
    mix.textFromValueFunction     = percent;
    chance.textFromValueFunction  = percent;
    rate.textFromValueFunction    = [] (double v)
    {
        static const char* names[] = { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
        return juce::String (names[juce::jlimit (0, 5, (int) std::lround (v))]);
    };
    crush.textFromValueFunction = [] (double v)
    {
        return juce::String ((int) std::lround (VoidShiftProcessor::bitsFromParam ((float) v))) + " bit";
    };
    decim.textFromValueFunction = [] (double v)
    {
        return juce::String ("1/") + juce::String (VoidShiftProcessor::holdFromParam ((float) v));
    };

    auto setupToggle = [this] (juce::ToggleButton& b, const juce::String& text, juce::Colour acc)
    {
        b.setButtonText (text);
        b.getProperties().set ("accent", (int) acc.getARGB());
        addAndMakeVisible (b);
    };
    setupToggle (bStutter, "Stutter",   Pal::violet);
    setupToggle (bReverse, "Reverse",   Pal::cyan);
    setupToggle (bTape,    "Tape stop", Pal::amber);
    setupToggle (bGate,    "Gate",      Pal::coral);
    aStutter = std::make_unique<BA> (proc.apvts, "stutter", bStutter);
    aReverse = std::make_unique<BA> (proc.apvts, "reverse", bReverse);
    aTape    = std::make_unique<BA> (proc.apvts, "tape",    bTape);
    aGate    = std::make_unique<BA> (proc.apvts, "gate",    bGate);

    auto setupChip = [this] (juce::TextButton& b, const juce::String& text, float semis)
    {
        b.setButtonText (text);
        b.onClick = [this, semis] { setPitchPreset (semis); };
        addAndMakeVisible (b);
    };
    setupChip (chip24, "-24", -24.0f);
    setupChip (chip12, "-12", -12.0f);
    setupChip (chip7,  "-7",  -7.0f);
    setupChip (chip0,  "0",    0.0f);

    addAndMakeVisible (scope);

    setResizable (true, true);
    setResizeLimits (675, 420, 1800, 1120);
    getConstrainer()->setFixedAspectRatio (900.0 / 560.0);
    setSize (900, 560);

    startTimerHz (30);
}

VoidShiftEditor::~VoidShiftEditor()
{
    setLookAndFeel (nullptr);
}

void VoidShiftEditor::setPitchPreset (float semitones)
{
    if (auto* prm = proc.apvts.getParameter ("pitch"))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (semitones));
        prm->endChangeGesture();
    }
}

void VoidShiftEditor::timerCallback()
{
    const int t = proc.triggerCount.load();
    if (t != lastTrigger) { lastTrigger = t; flash = 1.0f; }
    flash *= 0.88f;
    repaint (getLocalBounds().removeFromTop ((int) (74.0f * scale())));
}

juce::Rectangle<float> VoidShiftEditor::R (float x, float y, float w, float h) const
{
    const float s = scale();
    return { x * s, y * s, w * s, h * s };
}

void VoidShiftEditor::resized()
{
    pitch.setBounds   (R (56, 108, 200, 200).toNearestInt());
    chip24.setBounds  (R (31,  330, 58, 24).toNearestInt());
    chip12.setBounds  (R (95,  330, 58, 24).toNearestInt());
    chip7.setBounds   (R (159, 330, 58, 24).toNearestInt());
    chip0.setBounds   (R (223, 330, 58, 24).toNearestInt());
    formant.setBounds (R (91,  366, 130, 130).toNearestInt());

    scope.setBounds   (R (318, 108, 264, 232).toNearestInt());
    mix.setBounds     (R (330, 384, 108, 108).toNearestInt());
    gain.setBounds    (R (462, 384, 108, 108).toNearestInt());

    chance.setBounds  (R (659, 106, 170, 170).toNearestInt());
    rate.setBounds    (R (612, 296, 80, 80).toNearestInt());
    crush.setBounds   (R (704, 296, 80, 80).toNearestInt());
    decim.setBounds   (R (796, 296, 80, 80).toNearestInt());

    bStutter.setBounds (R (612, 424, 128, 38).toNearestInt());
    bReverse.setBounds (R (752, 424, 128, 38).toNearestInt());
    bTape.setBounds    (R (612, 470, 128, 38).toNearestInt());
    bGate.setBounds    (R (752, 470, 128, 38).toNearestInt());
}

void VoidShiftEditor::drawPanel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title)
{
    using namespace juce;
    const float s = scale();
    const float cut = 14.0f * s;
    const auto path = VoidLookAndFeel::chamfer (r, cut);

    g.setGradientFill (ColourGradient (Pal::panel.withAlpha (0.88f), r.getX(), r.getY(),
                                       Pal::bg0.withAlpha (0.88f), r.getX(), r.getBottom(), false));
    g.fillPath (path);
    g.setColour (Pal::edge.withAlpha (0.55f));
    g.strokePath (path, PathStrokeType (1.0f));

    // bright brackets on the two square corners
    const float bl = 18.0f * s;
    g.setColour (Pal::cyan);
    g.drawLine (r.getRight() - bl, r.getY(), r.getRight(), r.getY(), 1.8f);
    g.drawLine (r.getRight(), r.getY(), r.getRight(), r.getY() + bl, 1.8f);
    g.drawLine (r.getX(), r.getBottom() - bl, r.getX(), r.getBottom(), 1.8f);
    g.drawLine (r.getX(), r.getBottom(), r.getX() + bl, r.getBottom(), 1.8f);

    // title + rule with tick marks
    const Font f = VoidLookAndFeel::font (12.5f * s, true);
    const float tw = f.getStringWidthFloat (title);
    g.setColour (Pal::ice);
    g.setFont (f);
    g.drawText (title, Rectangle<float> (r.getX() + 16.0f * s, r.getY() + 8.0f * s, tw + 6.0f, 16.0f * s),
                Justification::centredLeft, false);
    const float ly = r.getY() + 16.0f * s;
    const float lx0 = r.getX() + 16.0f * s + tw + 12.0f * s;
    const float lx1 = r.getRight() - 22.0f * s;
    g.setColour (Pal::edge.withAlpha (0.7f));
    g.drawHorizontalLine ((int) ly, lx0, lx1);
    for (int i = 0; i < 6; ++i)
        g.fillRect (lx1 - (float) i * 6.0f * s, ly - 3.0f * s, 1.5f, 6.0f * s);
}

void VoidShiftEditor::drawKnobLabel (juce::Graphics& g, const juce::Slider& sl, const juce::String& text)
{
    const float s = scale();
    const auto b = sl.getBounds().toFloat();
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.43f;
    const float cy = b.getCentreY() + r * 0.86f;
    g.setColour (Pal::text);
    g.setFont (VoidLookAndFeel::font (juce::jmax (10.0f * s, b.getHeight() * 0.075f)));
    g.drawText (text, juce::Rectangle<float> (b.getX(), cy - 8.0f * s, b.getWidth(), 16.0f * s),
                juce::Justification::centred, false);
}

void VoidShiftEditor::paint (juce::Graphics& g)
{
    using namespace juce;

    const float s = scale();
    const auto full = getLocalBounds().toFloat();

    // --- backdrop ---
    g.setGradientFill (ColourGradient (Pal::bg1, 0.0f, 0.0f, Pal::bg0, 0.0f, full.getBottom(), false));
    g.fillAll();
    g.setGradientFill (ColourGradient (Pal::violet.withAlpha (0.22f), full.getRight(), 0.0f,
                                       Pal::violet.withAlpha (0.0f), full.getRight() - 560.0f * s, 280.0f * s, true));
    g.fillAll();
    g.setGradientFill (ColourGradient (Pal::cyan.withAlpha (0.10f), 0.0f, full.getBottom(),
                                       Pal::cyan.withAlpha (0.0f), 480.0f * s, full.getBottom() - 240.0f * s, true));
    g.fillAll();
    g.setColour (Pal::edge.withAlpha (0.09f));
    for (float x = 0.0f; x < full.getWidth(); x += 30.0f * s)
        g.drawVerticalLine ((int) x, 0.0f, full.getBottom());
    for (float y = 0.0f; y < full.getHeight(); y += 30.0f * s)
        g.drawHorizontalLine ((int) y, 0.0f, full.getRight());

    // --- wordmark with chromatic split; it tears when a glitch fires ---
    auto drawWord = [&] (Colour col, float dx)
    {
        const Font f = VoidLookAndFeel::font (34.0f * s, true);
        g.setFont (f);
        g.setColour (col);
        float x = 26.0f * s + dx;
        const float spacing = 7.0f * s;
        for (auto ch : String ("VOIDSHIFT"))
        {
            const String t = String::charToString (ch);
            const float cw = f.getStringWidthFloat (t);
            g.drawText (t, Rectangle<float> (x, 8.0f * s, cw + 4.0f, 44.0f * s), Justification::centredLeft, false);
            x += cw + spacing;
        }
    };
    const float ab = (1.3f + flash * 7.0f) * s;
    drawWord (Pal::coral.withAlpha (0.8f), -ab);
    drawWord (Pal::cyan.withAlpha (0.8f), ab);
    drawWord (Pal::ice, 0.0f);
    if (flash > 0.25f)
    {
        for (int k = 0; k < 2; ++k)
        {
            Graphics::ScopedSaveState ss (g);
            const int sy = (int) ((12.0f + (float) rng.nextInt (34)) * s);
            const int sh = (int) ((3.0f + (float) rng.nextInt (7)) * s);
            g.reduceClipRegion (Rectangle<int> (0, sy, (int) (420.0f * s), sh));
            drawWord (k == 0 ? Pal::coral : Pal::cyan, (rng.nextFloat() - 0.5f) * 44.0f * s * flash);
        }
    }

    g.setFont (VoidLookAndFeel::font (11.5f * s));
    g.setColour (Pal::dim);
    g.drawText ("Vocal pitch and glitch engine", Rectangle<float> (28.0f * s, 52.0f * s, 300.0f * s, 16.0f * s),
                Justification::centredLeft, false);

    g.setGradientFill (ColourGradient (Pal::cyan, 26.0f * s, 0.0f, Pal::violet.withAlpha (0.0f), 360.0f * s, 0.0f, false));
    g.fillRect (26.0f * s, 70.0f * s, 340.0f * s, 1.5f);

    // header readout
    {
        const Rectangle<float> ro = R (640.0f, 16.0f, 244.0f, 18.0f);
        g.setFont (VoidLookAndFeel::font (12.5f * s, true));
        g.setColour (Pal::ice);
        g.drawText (String (proc.latencyMs.load(), 1) + " ms latency", ro, Justification::centredRight, false);
        g.setFont (VoidLookAndFeel::font (11.5f * s));
        g.setColour (Pal::dim);
        g.drawText ("Dry path delay-matched", R (640.0f, 36.0f, 244.0f, 16.0f), Justification::centredRight, false);
        const auto led = R (872.0f, 56.0f, 12.0f, 6.0f);
        g.setColour (Pal::coral.interpolatedWith (Pal::cyan, 1.0f - jlimit (0.0f, 1.0f, flash * 2.0f)));
        g.fillRect (led);
    }

    // --- panels ---
    drawPanel (g, R (16.0f,  78.0f, 280.0f, 466.0f), "Pitch core");
    drawPanel (g, R (308.0f, 78.0f, 284.0f, 270.0f), "Live signal");
    drawPanel (g, R (308.0f, 360.0f, 284.0f, 184.0f), "Output");
    drawPanel (g, R (604.0f, 78.0f, 280.0f, 466.0f), "Glitch engine");

    drawKnobLabel (g, pitch,   "Pitch");
    drawKnobLabel (g, formant, "Formant");
    drawKnobLabel (g, mix,     "Mix");
    drawKnobLabel (g, gain,    "Output");
    drawKnobLabel (g, chance,  "Chance");
    drawKnobLabel (g, rate,    "Rate");
    drawKnobLabel (g, crush,   "Crush");
    drawKnobLabel (g, decim,   "Decimate");

    g.setFont (VoidLookAndFeel::font (11.5f * s));
    g.setColour (Pal::dim);
    g.drawText ("Glitch types", R (616.0f, 400.0f, 200.0f, 16.0f), Justification::centredLeft, false);

    // signal chain strip (the Glitch block lights up on every hit)
    {
        const char* names[4] = { "In", "Pitch", "Glitch", "Out" };
        const float bx0 = 322.0f, bw = 52.0f, gapx = 17.0f, by = 514.0f, bh = 20.0f;
        for (int i = 0; i < 4; ++i)
        {
            const float x = bx0 + (float) i * (bw + gapx);
            const auto rr = R (x, by, bw, bh);
            const bool hit = (i == 2) && flash > 0.1f;
            const Colour c = hit ? Pal::coral : Pal::edge;
            const auto path = VoidLookAndFeel::chamfer (rr, 5.0f * s);
            g.setColour (c.withAlpha (hit ? 0.35f : 0.18f));
            g.fillPath (path);
            g.setColour (hit ? Pal::coral : Pal::edge);
            g.strokePath (path, PathStrokeType (1.0f));
            g.setColour (hit ? Pal::ice : Pal::text);
            g.setFont (VoidLookAndFeel::font (11.0f * s, hit));
            g.drawText (names[i], rr, Justification::centred, false);
            if (i < 3)
            {
                g.setColour (Pal::dim);
                const float ax = (x + bw + 3.0f * s * 0.0f) * 1.0f;
                const auto a = R (ax, by + bh * 0.5f, gapx, 0.0f);
                g.drawLine (a.getX() + 2.0f * s, a.getY(), a.getRight() - 2.0f * s, a.getY(), 1.2f);
            }
        }
    }
}
