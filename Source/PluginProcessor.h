#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include "Parameters.h"
#include "PresetManager.h"
#include "DSP/Modules.h"
#include "DSP/PitchEngine.h"

namespace vrd
{
// Buffer circular sin bloqueos para el analizador de espectro.
struct SpectrumTap
{
    static constexpr int N = 4096;
    SpectrumTap() { for (auto& a : data) a.store (0.f, std::memory_order_relaxed); }

    void push (const float* x, int n) noexcept
    {
        int p = pos.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i)
        {
            data[(size_t) p].store (x[i], std::memory_order_relaxed);
            p = (p + 1) & (N - 1);
        }
        pos.store (p, std::memory_order_release);
    }

    void copyLatest (float* dst, int count) const noexcept
    {
        const int p = pos.load (std::memory_order_acquire);
        for (int i = 0; i < count; ++i)
            dst[i] = data[(size_t) ((p - count + i) & (N - 1))].load (std::memory_order_relaxed);
    }

    std::array<std::atomic<float>, N> data;
    std::atomic<int> pos { 0 };
};
}

class VocalsRDAudioProcessor : public juce::AudioProcessor
{
public:
    VocalsRDAudioProcessor();
    ~VocalsRDAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VOCALS RD"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    vrd::PresetManager presets;

    // Medidores (el editor los lee y los pone a cero)
    std::atomic<float> inPeakL { 0.f }, inPeakR { 0.f }, outPeakL { 0.f }, outPeakR { 0.f };
    std::atomic<bool> inClip { false }, outClip { false };
    vrd::SpectrumTap inTap, outTap;
    vrd::Compressor compressor;

    int uiWidth = 1395;

private:
    void processChunk (float* l, float* r, bool stereoIn, int n);

    template <typename Fn>
    void runGated (juce::SmoothedValue<float>& en, bool on, float* L, float* R, int n, Fn&& fn);

#define X(n) std::atomic<float>* p_##n = nullptr;
    VRD_ALL_PARAMS (X)
#undef X

    double sr = 44100.0;
    int maxChunk = 512;
    double bpm = 120.0;

    vrd::PitchEngine pitch;
    vrd::Heat heat;
    vrd::Air air;
    vrd::Doubler doubler;
    vrd::Echo echo;
    vrd::Space space;

    vrd::IntDelay dryLineL, dryLineR;
    std::vector<float> rawL, rawR, dryL, dryR, wL, wR, tmpL, tmpR, monoIn, monoOut;

    juce::SmoothedValue<float> enComp, enHeat, enAir, enDbl, enEcho, enSpace;
    juce::SmoothedValue<float> inGainSm, outGainSm, mixSm, bypassSm, powerSm;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalsRDAudioProcessor)
};
