#include "PluginEditor.h"

using namespace vrd;
using namespace vrd::ui;

namespace
{
constexpr int W = VocalsRDAudioProcessorEditor::baseW;
constexpr int H = VocalsRDAudioProcessorEditor::baseH;
const juce::Rectangle<int> inPanel  { 16, 156, 114, 600 };
const juce::Rectangle<int> outPanel { 1730, 156, 114, 600 };
const juce::Rectangle<int> botBar   { 16, 768, 1828, 158 };
}

void VocalsRDAudioProcessorEditor::Content::paint (juce::Graphics& g)
{
    using namespace juce;
    g.setGradientFill (ColourGradient (Pal::bg1, 0.f, 0.f, Pal::bg0, 0.f, (float) H, false));
    g.fillAll();
    g.setColour (Pal::blue.withAlpha (0.05f));
    g.fillEllipse (-300.f, -400.f, 1200.f, 900.f);
    g.setColour (Pal::purple.withAlpha (0.05f));
    g.fillEllipse ((float) W - 800.f, (float) H - 500.f, 1100.f, 800.f);

    // Título y marca
    g.setFont (mkFont (46.f, true));
    g.setColour (Pal::text);
    g.drawText ("VOCALS", 26, 8, 230, 54, Justification::centredLeft);
    g.setColour (Pal::cyan);
    g.drawText ("RD", 232, 8, 90, 54, Justification::centredLeft);
    g.setColour (Pal::gold);
    g.setFont (Font (FontOptions (14.f, Font::bold).withKerningFactor (0.35f)));
    g.drawText ("FLAKITO GIL PROD", 30, 60, 300, 20, Justification::centredLeft);

    auto panel = [&] (juce::Rectangle<int> r, juce::Colour c, bool hl)
    {
        const auto f = r.toFloat();
        g.setColour (Pal::panel);
        g.fillRoundedRectangle (f, 14.f);
        g.setColour (c.withAlpha (hl ? 1.f : 0.35f));
        g.drawRoundedRectangle (f.reduced (1.f), 14.f, hl ? 2.2f : 1.3f);
    };
    panel (inPanel, Pal::cyan, focusIn);
    panel (outPanel, Pal::purple, focusOut);
    panel (botBar, Pal::blue, false);

    g.setFont (mkFont (17.f, true));
    g.setColour (Pal::text);
    g.drawText ("Entrada", inPanel.withHeight (26).translated (0, 6), Justification::centred);
    g.drawText ("Salida", outPanel.withHeight (26).translated (0, 6), Justification::centred);
    g.setFont (mkFont (12.f));
    g.setColour (Pal::dim);
    g.drawText ("Analizador de entrada", 292, botBar.getY() + 4, 300, 16, Justification::centredLeft);
}

VocalsRDAudioProcessorEditor::VocalsRDAudioProcessorEditor (VocalsRDAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      cardTune  (p.apvts, "Afinar",    Pal::cyan,   ID::tune_on),
      cardHarm  (p.apvts, "Armonía",   Pal::purple, ID::harm_on),
      cardComp  (p.apvts, "Compresión", Pal::green, ID::comp_on),
      cardHeat  (p.apvts, "Calor",     Pal::orange, ID::heat_on),
      cardAir   (p.apvts, "Aire",      Pal::teal,   ID::air_on),
      cardDbl   (p.apvts, "Doblar",    Pal::pink,   ID::dbl_on),
      cardEcho  (p.apvts, "Eco",       Pal::mint,   ID::echo_on),
      cardSpace (p.apvts, "Espacio",   Pal::blue,   ID::space_on),
      inMeter(), outMeter(),
      inGain  (p.apvts, ID::in_gain,  "Ganancia", Pal::cyan),
      outGain (p.apvts, ID::out_gain, "Ganancia", Pal::purple),
      topSpectrum    (p.outTap, Pal::cyan, Pal::pink),
      bottomSpectrum (p.inTap,  Pal::blue, Pal::cyan),
      modeBox (p.apvts, ID::mode, "Modo"),
      preDelay  (p.apvts, ID::space_predelay, "Pre-Delay",  Pal::cyan),
      damping   (p.apvts, ID::space_damp,     "Damping",    Pal::cyan),
      mixGlobal (p.apvts, ID::mix_global,     "Mix Global", Pal::cyan)
{
    setLookAndFeel (&laf);
    addAndMakeVisible (content);
    content.setBounds (0, 0, W, H);

    // --- contenido de las tarjetas
    cardTune.addCombo (ID::tune_key, "Key");
    cardTune.addCombo (ID::tune_scale, "Escala");
    cardTune.addKnob (ID::tune_amount, "Correction", true);
    cardTune.addKnob (ID::tune_speed, "Retune Speed");
    cardTune.addKnob (ID::tune_human, "Humanize");

    cardHarm.addCombo (ID::harm_interval, "Intervalo");
    cardHarm.addKnob (ID::harm_mix, "Mezcla", true);
    cardHarm.addKnob (ID::harm_voices, "Voces");
    cardHarm.addKnob (ID::harm_pan, "Pan estéreo");

    cardComp.addKnob (ID::comp_thresh, "Threshold", true);
    cardComp.addKnob (ID::comp_ratio, "Ratio");
    cardComp.addKnob (ID::comp_attack, "Attack");
    cardComp.addKnob (ID::comp_release, "Release");
    cardComp.addKnob (ID::comp_knee, "Knee");
    cardComp.addKnob (ID::comp_makeup, "Makeup");
    cardComp.addKnob (ID::comp_mix, "Mix");

    cardHeat.addKnob (ID::heat_sat, "Saturation", true);
    cardHeat.addKnob (ID::heat_drive, "Drive");
    cardHeat.addKnob (ID::heat_tone, "Tone");
    cardHeat.addKnob (ID::heat_warm, "Warmth");
    cardHeat.addKnob (ID::heat_mix, "Mix");

    cardAir.addKnob (ID::air_bright, "Brillo", true);
    cardAir.addKnob (ID::air_presence, "Presencia");
    cardAir.addKnob (ID::air_freq, "Frecuencia");
    cardAir.addKnob (ID::air_intensity, "Intensidad");
    cardAir.addKnob (ID::air_mix, "Mix");

    cardDbl.addKnob (ID::dbl_mix, "Mix", true);
    cardDbl.addKnob (ID::dbl_voices, "Voces");
    cardDbl.addKnob (ID::dbl_detune, "Detune");
    cardDbl.addKnob (ID::dbl_delay, "Delay");
    cardDbl.addKnob (ID::dbl_stereo, "Estéreo");
    cardDbl.addKnob (ID::dbl_width, "Width");

    cardEcho.addToggle (ID::echo_sync, "SYNC BPM");
    cardEcho.addCombo (ID::echo_div, "División");
    cardEcho.addKnob (ID::echo_mix, "Mix", true);
    cardEcho.addKnob (ID::echo_time, "Time");
    cardEcho.addKnob (ID::echo_fb, "Feedback");
    cardEcho.addKnob (ID::echo_lp, "Filtro LP");
    cardEcho.addKnob (ID::echo_hp, "Filtro HP");
    cardEcho.addKnob (ID::echo_stereo, "Stereo");

    cardSpace.addCombo (ID::space_type, "Tipo");
    cardSpace.addKnob (ID::space_mix, "Mix", true);
    cardSpace.addKnob (ID::space_size, "Size");
    cardSpace.addKnob (ID::space_predelay, "Pre-Delay");
    cardSpace.addKnob (ID::space_decay, "Decay");
    cardSpace.addKnob (ID::space_damp, "Damping");
    cardSpace.addKnob (ID::space_width, "Width");

    ModuleCard* cards[] = { &cardTune, &cardHarm, &cardComp, &cardHeat, &cardAir, &cardDbl, &cardEcho, &cardSpace };
    for (int i = 0; i < 8; ++i)
    {
        content.addAndMakeVisible (*cards[i]);
        cards[i]->setBounds (138 + i * 198, 156, 190, 600);
    }
    content.addAndMakeVisible (grBar);
    grBar.setBounds (cardComp.getX() + 14, 156 + 40, cardComp.getWidth() - 28, 6);

    // --- medidores y ganancias
    content.addAndMakeVisible (inMeter);
    content.addAndMakeVisible (outMeter);
    inMeter.setBounds  (inPanel.getX() + 12,  inPanel.getY() + 38, 90, 330);
    outMeter.setBounds (outPanel.getX() + 12, outPanel.getY() + 38, 90, 330);
    inMeter.onClipClick  = [this] { proc.inClip.store (false); };
    outMeter.onClipClick = [this] { proc.outClip.store (false); };
    content.addAndMakeVisible (inGain);
    content.addAndMakeVisible (outGain);
    inGain.setBounds  (inPanel.getX() + 7,  inPanel.getY() + 385, 100, 200);
    outGain.setBounds (outPanel.getX() + 7, outPanel.getY() + 385, 100, 200);

    // --- barra superior: presets
    for (auto* b : { &saveBtn, &loadBtn, &prevBtn, &nextBtn }) content.addAndMakeVisible (*b);
    content.addAndMakeVisible (presetBox);
    saveBtn.setBounds (480, 26, 108, 44);
    loadBtn.setBounds (596, 26, 108, 44);
    presetBox.setBounds (716, 26, 270, 44);
    prevBtn.setBounds (996, 26, 46, 44);
    nextBtn.setBounds (1050, 26, 46, 44);
    saveBtn.onClick = [this] { saveDialog(); };
    loadBtn.onClick = [this] { loadDialog(); };
    prevBtn.onClick = [this] { proc.presets.prev(); refreshPresetBox(); };
    nextBtn.onClick = [this] { proc.presets.next(); refreshPresetBox(); };
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0) { proc.presets.loadByIndex (id - 1); shownPreset = proc.presets.getCurrentName(); }
    };
    refreshPresetBox();

    content.addAndMakeVisible (topSpectrum);
    topSpectrum.setBounds (1130, 16, 700, 70);

    // --- navegación
    const char* names[] = { "Entrada", "Afinar", "Armonía", "Compresión", "Calor", "Aire", "Doblar", "Eco", "Espacio", "Salida" };
    const juce::Colour cols[] = { Pal::cyan, Pal::cyan, Pal::purple, Pal::green, Pal::orange, Pal::teal, Pal::pink, Pal::mint, Pal::blue, Pal::purple };
    for (int i = 0; i < 10; ++i)
    {
        auto b = std::make_unique<juce::TextButton> (names[i]);
        b->setClickingTogglesState (false);
        b->setColour (juce::TextButton::buttonOnColourId, cols[i].darker (0.2f));
        b->onClick = [this, i] { setFocusTab (i == focusIndex ? -1 : i); };
        b->setBounds (16 + i * 184, 98, 176, 44);
        content.addAndMakeVisible (*b);
        navButtons.push_back (std::move (b));
    }

    // --- barra inferior
    content.addAndMakeVisible (modeBox);
    modeBox.setBounds (botBar.getX() + 20, botBar.getY() + 38, 240, 66);
    content.addAndMakeVisible (bottomSpectrum);
    bottomSpectrum.setBounds (292, botBar.getY() + 22, 640, 118);
    for (auto* k : { &preDelay, &damping, &mixGlobal })
        content.addAndMakeVisible (*k);
    preDelay.setBounds  (970,  botBar.getY() + 10, 140, 138);
    damping.setBounds   (1130, botBar.getY() + 10, 140, 138);
    mixGlobal.setBounds (1290, botBar.getY() + 10, 140, 138);

    content.addAndMakeVisible (bypassBtn);
    bypassBtn.setClickingTogglesState (true);
    bypassBtn.setColour (juce::TextButton::buttonOnColourId, Pal::orange);
    bypassBtn.setBounds (1520, botBar.getY() + 42, 190, 70);
    content.addAndMakeVisible (powerBtn);
    powerBtn.setBounds (1730, botBar.getY() + 42, 84, 70);
    bypassAtt = std::make_unique<Apvts::ButtonAttachment> (proc.apvts, ID::bypass, bypassBtn);
    powerAtt  = std::make_unique<Apvts::ButtonAttachment> (proc.apvts, ID::power, powerBtn);

    constrainer.setFixedAspectRatio ((double) W / (double) H);
    constrainer.setSizeLimits (930, 470, 3720, 1880);
    setConstrainer (&constrainer);
    setResizable (true, true);
    const int w0 = juce::jlimit (930, 3720, proc.uiWidth);
    setSize (w0, (int) std::round (w0 * (double) H / (double) W));

    topSpectrum.setSampleRate (proc.getSampleRate() > 0 ? proc.getSampleRate() : 44100.0);
    bottomSpectrum.setSampleRate (proc.getSampleRate() > 0 ? proc.getSampleRate() : 44100.0);
    startTimerHz (30);
}

VocalsRDAudioProcessorEditor::~VocalsRDAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VocalsRDAudioProcessorEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colours::black); }

void VocalsRDAudioProcessorEditor::resized()
{
    const float s = (float) getWidth() / (float) W;
    content.setTransform (juce::AffineTransform::scale (s));
    proc.uiWidth = getWidth();
}

void VocalsRDAudioProcessorEditor::setFocusTab (int index)
{
    focusIndex = index;
    for (size_t i = 0; i < navButtons.size(); ++i) navButtons[i]->setToggleState ((int) i == index, juce::dontSendNotification);
    content.focusIn = (index == 0);
    content.focusOut = (index == 9);
    ModuleCard* cards[] = { &cardTune, &cardHarm, &cardComp, &cardHeat, &cardAir, &cardDbl, &cardEcho, &cardSpace };
    for (int i = 0; i < 8; ++i) cards[i]->setHighlight (index == i + 1);
    content.repaint();
}

void VocalsRDAudioProcessorEditor::refreshPresetBox()
{
    const auto names = proc.presets.getNames();
    presetBox.clear (juce::dontSendNotification);
    for (int i = 0; i < names.size(); ++i) presetBox.addItem (names[i], i + 1);
    shownPreset = proc.presets.getCurrentName();
    const int idx = names.indexOf (shownPreset);
    if (idx >= 0) presetBox.setSelectedItemIndex (idx, juce::dontSendNotification);
    else presetBox.setText (shownPreset, juce::dontSendNotification);
}

void VocalsRDAudioProcessorEditor::saveDialog()
{
    auto* w = new juce::AlertWindow ("Guardar preset", "Nombre del preset:", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", proc.presets.getCurrentName());
    w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<VocalsRDAudioProcessorEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (result != 1 || safe == nullptr) return;
        if (safe->proc.presets.saveUser (w->getTextEditorContents ("name")))
            safe->refreshPresetBox();
    }), true);
}

void VocalsRDAudioProcessorEditor::loadDialog()
{
    chooser = std::make_unique<juce::FileChooser> ("Cargar preset", proc.presets.getUserFolder(),
                                                   juce::String ("*") + vrd::PresetManager::fileExtension);
    juce::Component::SafePointer<VocalsRDAudioProcessorEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        const auto f = fc.getResult();
        if (f.existsAsFile() && safe->proc.presets.loadFile (f)) safe->refreshPresetBox();
    });
}

void VocalsRDAudioProcessorEditor::timerCallback()
{
    auto fall = [] (std::atomic<float>& a, float& lv)
    {
        const float v = a.exchange (0.f);
        const float db = 20.f * std::log10 (std::max (v, 1.0e-5f));
        lv = std::max (db, lv - 2.2f);
    };
    fall (proc.inPeakL, lvInL);   fall (proc.inPeakR, lvInR);
    fall (proc.outPeakL, lvOutL); fall (proc.outPeakR, lvOutR);
    inMeter.setLevels (lvInL, lvInR, proc.inClip.load());
    outMeter.setLevels (lvOutL, lvOutR, proc.outClip.load());
    grBar.setValue (proc.compressor.grDb.load());

    const double sr = proc.getSampleRate();
    if (sr > 0.0) { topSpectrum.setSampleRate (sr); bottomSpectrum.setSampleRate (sr); }
    topSpectrum.update();
    bottomSpectrum.update();

    if (shownPreset != proc.presets.getCurrentName()) refreshPresetBox();
}
