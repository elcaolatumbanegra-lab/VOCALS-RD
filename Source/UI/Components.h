#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "../PluginProcessor.h"

namespace vrd::ui
{
namespace Pal
{
    const juce::Colour bg0 (0xff06080d), bg1 (0xff0c1018), panel (0xff10151f), panel2 (0xff161d2b);
    const juce::Colour text (0xffe8eef8), dim (0xff8691a8), edge (0xff263049);
    const juce::Colour cyan (0xff2fd8ff), blue (0xff4a8bff), purple (0xffa855f7), green (0xff25e07c);
    const juce::Colour orange (0xffff7a1a), teal (0xff22d3c5), pink (0xffe052ff), mint (0xff2ee59d);
    const juce::Colour red (0xffff4455), gold (0xffe8c56a);
}

static inline juce::Font mkFont (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}

// ---------------------------------------------------------------------------
class VRDLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VRDLookAndFeel()
    {
        using namespace juce;
        setColour (ComboBox::backgroundColourId, Pal::bg1);
        setColour (ComboBox::outlineColourId, Pal::edge);
        setColour (ComboBox::textColourId, Pal::text);
        setColour (ComboBox::arrowColourId, Pal::dim);
        setColour (PopupMenu::backgroundColourId, Pal::bg1);
        setColour (PopupMenu::textColourId, Pal::text);
        setColour (PopupMenu::highlightedBackgroundColourId, Pal::blue.withAlpha (0.6f));
        setColour (PopupMenu::highlightedTextColourId, Colours::white);
        setColour (TextButton::buttonColourId, Pal::panel2);
        setColour (TextButton::buttonOnColourId, Pal::blue);
        setColour (TextButton::textColourOffId, Pal::text);
        setColour (TextButton::textColourOnId, Colours::white);
        setColour (Label::textColourId, Pal::text);
        setColour (AlertWindow::backgroundColourId, Pal::bg1);
        setColour (AlertWindow::textColourId, Pal::text);
        setColour (TextEditor::backgroundColourId, Pal::bg0);
        setColour (TextEditor::textColourId, Pal::text);
        setColour (TextEditor::outlineColourId, Pal::edge);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float a0, float a1, juce::Slider& s) override
    {
        using namespace juce;
        const Colour col = s.findColour (Slider::rotarySliderFillColourId);
        const auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.f);
        const float d = jmin (b.getWidth(), b.getHeight()), r = d * 0.5f;
        const auto c = b.getCentre();
        const float arcR = r - 3.f;
        const float ang = a0 + pos * (a1 - a0);
        const float th = jmax (3.f, d * 0.06f);

        Path track;
        track.addCentredArc (c.x, c.y, arcR, arcR, 0.f, a0, a1, true);
        g.setColour (Colour (0xff1a2133));
        g.strokePath (track, PathStrokeType (th, PathStrokeType::curved, PathStrokeType::rounded));

        Path val;
        val.addCentredArc (c.x, c.y, arcR, arcR, 0.f, a0, ang, true);
        g.setColour (col.withAlpha (0.22f));
        g.strokePath (val, PathStrokeType (th * 2.4f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (col);
        g.strokePath (val, PathStrokeType (th, PathStrokeType::curved, PathStrokeType::rounded));

        const float br = arcR - th - 3.f;
        ColourGradient grad (Colour (0xff434b63), c.x - br * 0.5f, c.y - br * 0.7f,
                             Colour (0xff0a0d14), c.x + br * 0.6f, c.y + br * 0.8f, false);
        g.setGradientFill (grad);
        g.fillEllipse (c.x - br, c.y - br, br * 2.f, br * 2.f);
        g.setColour (Colours::black.withAlpha (0.7f));
        g.drawEllipse (c.x - br, c.y - br, br * 2.f, br * 2.f, 1.4f);
        g.setColour (Colours::white.withAlpha (0.07f));
        g.drawEllipse (c.x - br + 1.5f, c.y - br + 1.5f, br * 2.f - 3.f, br * 2.f - 3.f, 1.f);

        const float sx = std::sin (ang), sy = -std::cos (ang);
        g.setColour (Colours::white);
        g.drawLine (c.x + sx * br * 0.35f, c.y + sy * br * 0.35f, c.x + sx * br * 0.88f, c.y + sy * br * 0.88f,
                    jmax (2.f, d * 0.035f));
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        using namespace juce;
        const auto b = Rectangle<float> (0.f, 0.f, (float) w, (float) h).reduced (0.5f);
        g.setColour (box.findColour (ComboBox::backgroundColourId));
        g.fillRoundedRectangle (b, 7.f);
        g.setColour (box.findColour (ComboBox::outlineColourId));
        g.drawRoundedRectangle (b, 7.f, 1.2f);
        Path arrow;
        const float ax = (float) w - 16.f, ay = (float) h * 0.5f;
        arrow.addTriangle (ax - 4.5f, ay - 2.f, ax + 4.5f, ay - 2.f, ax, ay + 3.5f);
        g.setColour (box.findColour (ComboBox::arrowColourId));
        g.fillPath (arrow);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return mkFont (14.f, true); }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (9, 1, box.getWidth() - 30, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    juce::Font getPopupMenuFont() override { return mkFont (15.f); }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&, bool over, bool down) override
    {
        using namespace juce;
        const auto b = button.getLocalBounds().toFloat().reduced (1.f);
        const bool on = button.getToggleState();
        Colour base = on ? button.findColour (TextButton::buttonOnColourId) : button.findColour (TextButton::buttonColourId);
        if (over) base = base.brighter (0.12f);
        if (down) base = base.darker (0.12f);
        if (on)
        {
            g.setColour (base.withAlpha (0.28f));
            g.fillRoundedRectangle (b.expanded (1.5f), 10.f);
        }
        g.setColour (base);
        g.fillRoundedRectangle (b, 8.f);
        g.setColour (on ? base.brighter (0.4f) : Pal::edge);
        g.drawRoundedRectangle (b, 8.f, 1.2f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int) override { return mkFont (15.f, true); }
};

// ---------------------------------------------------------------------------
class ParamKnob : public juce::Component
{
public:
    ParamKnob (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& title, juce::Colour c)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        slider.setColour (juce::Slider::rotarySliderFillColourId, c);
        addAndMakeVisible (slider);

        nameLabel.setText (title, juce::dontSendNotification);
        nameLabel.setJustificationType (juce::Justification::centred);
        nameLabel.setFont (mkFont (12.5f));
        nameLabel.setColour (juce::Label::textColourId, Pal::dim);
        nameLabel.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (nameLabel);

        valueLabel.setJustificationType (juce::Justification::centred);
        valueLabel.setFont (mkFont (14.f, true));
        valueLabel.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (valueLabel);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
        unit = s.getParameter (id)->getLabel();
        slider.onValueChange = [this] { updateValue(); };
        updateValue();
    }

    void resized() override
    {
        auto b = getLocalBounds();
        valueLabel.setBounds (b.removeFromBottom (18));
        nameLabel.setBounds (b.removeFromBottom (16));
        slider.setBounds (b);
    }

private:
    void updateValue()
    {
        const auto t = slider.getTextFromValue (slider.getValue());
        valueLabel.setText (unit.isEmpty() ? t : t + " " + unit, juce::dontSendNotification);
    }

    juce::Slider slider;
    juce::Label nameLabel, valueLabel;
    juce::String unit;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class ParamCombo : public juce::Component
{
public:
    ParamCombo (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& title)
    {
        cap.setText (title, juce::dontSendNotification);
        cap.setFont (mkFont (12.5f));
        cap.setColour (juce::Label::textColourId, Pal::dim);
        addAndMakeVisible (cap);
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id)))
            box.addItemList (p->choices, 1);
        addAndMakeVisible (box);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, id, box);
    }

    void resized() override
    {
        auto b = getLocalBounds();
        cap.setBounds (b.removeFromTop (16));
        box.setBounds (b.reduced (0, 1));
    }

private:
    juce::Label cap;
    juce::ComboBox box;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

class PowerLed : public juce::ToggleButton
{
public:
    explicit PowerLed (juce::Colour c) : colour (c) { setTooltip ("Activar / desactivar módulo"); }

    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        const auto b = getLocalBounds().toFloat().reduced (4.f);
        const auto c = b.getCentre();
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const bool on = getToggleState();
        if (on)
        {
            g.setColour (colour.withAlpha (0.25f));
            g.fillEllipse (c.x - r * 1.4f, c.y - r * 1.4f, r * 2.8f, r * 2.8f);
        }
        g.setColour (on ? colour : juce::Colour (0xff2a3248));
        g.fillEllipse (c.x - r * 0.7f, c.y - r * 0.7f, r * 1.4f, r * 1.4f);
        g.setColour (over ? juce::Colours::white : Pal::edge);
        g.drawEllipse (c.x - r, c.y - r, r * 2.f, r * 2.f, 1.4f);
    }

private:
    juce::Colour colour;
};

class MasterPower : public juce::ToggleButton
{
public:
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        using namespace juce;
        const auto b = getLocalBounds().toFloat().reduced (2.f);
        const bool on = getToggleState();
        if (on)
        {
            g.setColour (Pal::blue.withAlpha (0.3f));
            g.fillRoundedRectangle (b.expanded (2.f), 14.f);
        }
        g.setColour (on ? Pal::blue : Pal::panel2);
        g.fillRoundedRectangle (b, 12.f);
        g.setColour (over ? Colours::white.withAlpha (0.8f) : Pal::edge);
        g.drawRoundedRectangle (b, 12.f, 1.4f);

        const auto c = b.getCentre();
        const float r = jmin (b.getWidth(), b.getHeight()) * 0.26f;
        Path arc;
        arc.addCentredArc (c.x, c.y, r, r, 0.f, MathConstants<float>::pi * 0.18f, MathConstants<float>::pi * 1.82f, true);
        g.setColour (Colours::white);
        g.strokePath (arc, PathStrokeType (3.4f, PathStrokeType::curved, PathStrokeType::rounded));
        g.drawLine (c.x, c.y - r * 1.15f, c.x, c.y - r * 0.1f, 3.4f);
    }
};

// ---------------------------------------------------------------------------
class ModuleCard : public juce::Component
{
public:
    ModuleCard (juce::AudioProcessorValueTreeState& s, const juce::String& t, juce::Colour c, const char* onId)
        : state (s), title (t), colour (c), led (c)
    {
        addAndMakeVisible (led);
        ledAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, onId, led);
    }

    // El primer knob añadido con hero=true se dibuja grande.
    void addKnob (const char* id, const juce::String& name, bool hero = false)
    {
        auto k = std::make_unique<ParamKnob> (state, id, name, colour);
        addAndMakeVisible (*k);
        if (hero) heroKnob = std::move (k); else knobs.push_back (std::move (k));
    }

    void addCombo (const char* id, const juce::String& name)
    {
        auto c = std::make_unique<ParamCombo> (state, id, name);
        addAndMakeVisible (*c);
        combos.push_back (std::move (c));
    }

    void addToggle (const char* id, const juce::String& name)
    {
        auto b = std::make_unique<juce::TextButton> (name);
        b->setClickingTogglesState (true);
        b->setColour (juce::TextButton::buttonOnColourId, colour.darker (0.3f));
        addAndMakeVisible (*b);
        toggleAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, id, *b));
        toggles.push_back (std::move (b));
    }

    void setHighlight (bool h) { highlight = h; repaint(); }

    void paint (juce::Graphics& g) override
    {
        using namespace juce;
        const auto b = getLocalBounds().toFloat().reduced (2.f);
        ColourGradient bg (colour.withAlpha (0.16f), b.getX(), b.getY(), Pal::panel, b.getX(), b.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (b, 14.f);
        g.setColour (colour.withAlpha (highlight ? 0.30f : 0.12f));
        g.drawRoundedRectangle (b.expanded (1.5f), 15.f, 3.f);
        g.setColour (colour.withAlpha (highlight ? 1.f : 0.6f));
        g.drawRoundedRectangle (b, 14.f, highlight ? 2.2f : 1.4f);
        g.setColour (colour);
        g.setFont (mkFont (22.f, true));
        g.drawText (title, 14, 8, getWidth() - 56, 30, Justification::centredLeft);
    }

    void resized() override
    {
        auto b = getLocalBounds().reduced (9, 6);
        auto head = b.removeFromTop (44);
        led.setBounds (head.removeFromRight (34).withSizeKeepingCentre (30, 30));
        b.removeFromTop (6);

        for (auto& t : toggles) t->setBounds (b.removeFromTop (30).reduced (0, 1)), b.removeFromTop (4);
        for (auto& c : combos) c->setBounds (b.removeFromTop (46)), b.removeFromTop (2);
        if (heroKnob != nullptr) heroKnob->setBounds (b.removeFromTop (142));

        const int cw = b.getWidth() / 2;
        const int ch = 100;
        int i = 0;
        while (i < (int) knobs.size())
        {
            auto row = b.removeFromTop (ch);
            knobs[(size_t) i]->setBounds (row.removeFromLeft (cw));
            if (i + 1 < (int) knobs.size()) knobs[(size_t) i + 1]->setBounds (row);
            i += 2;
        }
    }

private:
    juce::AudioProcessorValueTreeState& state;
    juce::String title;
    juce::Colour colour;
    bool highlight = false;
    PowerLed led;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ledAttachment;
    std::unique_ptr<ParamKnob> heroKnob;
    std::vector<std::unique_ptr<ParamKnob>> knobs;
    std::vector<std::unique_ptr<ParamCombo>> combos;
    std::vector<std::unique_ptr<juce::TextButton>> toggles;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> toggleAtt;
};

// ---------------------------------------------------------------------------
class LevelMeter : public juce::Component
{
public:
    std::function<void()> onClipClick;

    void setLevels (float dbL, float dbR, bool clipping)
    {
        lvL = dbL; lvR = dbR; clip = clipping;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace juce;
        auto b = getLocalBounds().toFloat();
        auto top = b.removeFromTop (22.f);
        g.setColour (clip ? Pal::red : Pal::panel2);
        g.fillEllipse (top.withSizeKeepingCentre (13.f, 13.f));
        g.setColour (clip ? Colours::white : Pal::edge);
        g.drawEllipse (top.withSizeKeepingCentre (13.f, 13.f), 1.2f);

        b.removeFromTop (4.f);
        b.removeFromBottom (6.f);
        const float scaleW = 34.f;
        auto scale = b.removeFromRight (scaleW);
        const float bw = (b.getWidth() - 6.f) * 0.5f;
        drawBar (g, b.removeFromLeft (bw), lvL);
        b.removeFromLeft (6.f);
        drawBar (g, b.removeFromLeft (bw), lvR);

        g.setFont (mkFont (11.f));
        g.setColour (Pal::dim);
        for (int db : { 0, -6, -12, -18, -24, -36, -48 })
        {
            const float y = scale.getY() + scale.getHeight() * (float) (-db) / 60.f;
            g.drawText (String (db), scale.withY (y - 7.f).withHeight (14.f).toNearestInt(), Justification::centredRight);
        }
    }

    void mouseDown (const juce::MouseEvent&) override { if (onClipClick) onClipClick(); }

private:
    static void drawBar (juce::Graphics& g, juce::Rectangle<float> r, float db)
    {
        using namespace juce;
        g.setColour (Colour (0xff0a0d14));
        g.fillRoundedRectangle (r, 3.f);
        const float frac = jlimit (0.f, 1.f, (db + 60.f) / 60.f);
        auto fill = r.withTop (r.getBottom() - r.getHeight() * frac);
        ColourGradient grad (Pal::red, r.getX(), r.getY(), Pal::green, r.getX(), r.getBottom(), false);
        grad.addColour (0.18, Colour (0xffffd23f));
        grad.addColour (0.45, Pal::green);
        g.saveState();
        g.reduceClipRegion (fill.toNearestInt());
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, 3.f);
        g.restoreState();
        g.setColour (Colour (0xff0a0d14));
        for (float y = r.getY(); y < r.getBottom(); y += 4.f) g.fillRect (r.getX(), y, r.getWidth(), 1.2f);
    }

    float lvL = -90.f, lvR = -90.f;
    bool clip = false;
};

class GainReductionBar : public juce::Component
{
public:
    void setValue (float grDb) { v = grDb; repaint(); }
    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff0a0d14));
        g.fillRoundedRectangle (b, 3.f);
        const float frac = juce::jlimit (0.f, 1.f, -v / 24.f);
        g.setColour (Pal::green);
        g.fillRoundedRectangle (b.withWidth (b.getWidth() * frac), 3.f);
    }
private:
    float v = 0.f;
};

// ---------------------------------------------------------------------------
class SpectrumView : public juce::Component
{
public:
    SpectrumView (const vrd::SpectrumTap& t, juce::Colour a, juce::Colour b, double sampleRateGuess = 44100.0)
        : tap (t), c1 (a), c2 (b), sr (sampleRateGuess),
          fft (order), window ((size_t) N, juce::dsp::WindowingFunction<float>::hann)
    {
        bars.assign (nBars, 0.f);
        fftData.assign ((size_t) N * 2, 0.f);
        timeBuf.assign ((size_t) N, 0.f);
    }

    void setSampleRate (double s) { sr = s; }

    void update()
    {
        tap.copyLatest (timeBuf.data(), N);
        std::copy (timeBuf.begin(), timeBuf.end(), fftData.begin());
        std::fill (fftData.begin() + N, fftData.end(), 0.f);
        window.multiplyWithWindowingTable (fftData.data(), (size_t) N);
        fft.performFrequencyOnlyForwardTransform (fftData.data());

        const float fLo = 30.f, fHi = 16000.f;
        for (int b = 0; b < nBars; ++b)
        {
            const float f0 = fLo * std::pow (fHi / fLo, (float) b / (float) nBars);
            const float f1 = fLo * std::pow (fHi / fLo, (float) (b + 1) / (float) nBars);
            const int k0 = juce::jlimit (1, N / 2 - 1, (int) (f0 * N / sr));
            const int k1 = juce::jlimit (k0 + 1, N / 2, (int) std::ceil (f1 * N / sr));
            float m = 0.f;
            for (int k = k0; k < k1; ++k) m = std::max (m, fftData[(size_t) k]);
            const float db = juce::Decibels::gainToDecibels (m / (float) (N / 4), -100.f);
            const float target = juce::jlimit (0.f, 1.f, (db + 85.f) / 70.f);
            bars[(size_t) b] = target > bars[(size_t) b] ? target : bars[(size_t) b] * 0.88f + target * 0.12f;
        }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace juce;
        auto r = getLocalBounds().toFloat();
        g.setColour (Colour (0xff070a10));
        g.fillRoundedRectangle (r, 10.f);
        g.setColour (Pal::edge);
        g.drawRoundedRectangle (r.reduced (0.5f), 10.f, 1.f);
        r = r.reduced (8.f, 6.f);
        const float bw = r.getWidth() / (float) nBars;
        for (int b = 0; b < nBars; ++b)
        {
            const float h = juce::jmax (1.5f, r.getHeight() * bars[(size_t) b]);
            const float t = (float) b / (float) nBars;
            g.setColour (c1.interpolatedWith (c2, t));
            g.fillRoundedRectangle (r.getX() + bw * (float) b + 1.f, r.getBottom() - h, bw - 2.f, h, 1.5f);
        }
    }

private:
    static constexpr int order = 11, N = 1 << order, nBars = 56;
    const vrd::SpectrumTap& tap;
    juce::Colour c1, c2;
    double sr;
    juce::dsp::FFT fft;
    juce::dsp::WindowingFunction<float> window;
    std::vector<float> bars, fftData, timeBuf;
};
} // namespace vrd::ui
