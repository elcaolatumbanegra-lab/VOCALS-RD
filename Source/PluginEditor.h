#pragma once
#include "PluginProcessor.h"
#include "UI/Components.h"

class VocalsRDAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VocalsRDAudioProcessorEditor (VocalsRDAudioProcessor&);
    ~VocalsRDAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Tamaño de diseño (la ventana se escala manteniendo la proporción)
    static constexpr int baseW = 1860, baseH = 940;

private:
    using Apvts = juce::AudioProcessorValueTreeState;

    struct Content : juce::Component
    {
        void paint (juce::Graphics&) override;
        bool focusIn = false, focusOut = false;
    };

    void timerCallback() override;
    void setFocusTab (int index);
    void saveDialog();
    void loadDialog();
    void refreshPresetBox();

    VocalsRDAudioProcessor& proc;
    vrd::ui::VRDLookAndFeel laf;
    juce::ComponentBoundsConstrainer constrainer;

    Content content;

    // Tarjetas de módulos
    vrd::ui::ModuleCard cardTune, cardHarm, cardComp, cardHeat, cardAir, cardDbl, cardEcho, cardSpace;
    vrd::ui::GainReductionBar grBar;

    // Entrada / salida
    vrd::ui::LevelMeter inMeter, outMeter;
    vrd::ui::ParamKnob inGain, outGain;

    // Barra superior
    juce::TextButton saveBtn { "Guardar" }, loadBtn { "Cargar" }, prevBtn { "<" }, nextBtn { ">" };
    juce::ComboBox presetBox;
    vrd::ui::SpectrumView topSpectrum, bottomSpectrum;
    std::vector<std::unique_ptr<juce::TextButton>> navButtons;
    int focusIndex = -1;

    // Barra inferior
    vrd::ui::ParamCombo modeBox;
    vrd::ui::ParamKnob preDelay, damping, mixGlobal;
    juce::TextButton bypassBtn { "BYPASS" };
    vrd::ui::MasterPower powerBtn;
    std::unique_ptr<Apvts::ButtonAttachment> bypassAtt, powerAtt;

    std::unique_ptr<juce::FileChooser> chooser;
    float lvInL = -90.f, lvInR = -90.f, lvOutL = -90.f, lvOutR = -90.f;
    juce::String shownPreset;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalsRDAudioProcessorEditor)
};
