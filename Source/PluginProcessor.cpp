#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace vrd;

namespace
{
inline float F (const std::atomic<float>* p) noexcept { return p->load (std::memory_order_relaxed); }

// Limitador suave de seguridad: solo actúa por encima de -0.9 FS.
inline float safetyClip (float x) noexcept
{
    const float t = 0.9f, a = std::fabs (x);
    if (a <= t) return x;
    const float s = t + (1.f - t) * std::tanh ((a - t) / (1.f - t));
    return x < 0.f ? -s : s;
}

inline void updatePeak (std::atomic<float>& a, float v) noexcept
{
    if (v > a.load (std::memory_order_relaxed)) a.store (v, std::memory_order_relaxed);
}
} // namespace

VocalsRDAudioProcessor::VocalsRDAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", vrd::createLayout()),
      presets (apvts)
{
#define X(n) p_##n = apvts.getRawParameterValue (vrd::ID::n);
    VRD_ALL_PARAMS (X)
#undef X
}

bool VocalsRDAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    if (in != out) return false;
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void VocalsRDAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    maxChunk = std::max (512, samplesPerBlock);
    for (auto* v : { &rawL, &rawR, &dryL, &dryR, &wL, &wR, &tmpL, &tmpR, &monoIn, &monoOut })
        v->assign ((size_t) maxChunk, 0.f);

    pitch.prepare (sr);
    compressor.prepare (sr);
    heat.prepare (sr);
    air.prepare (sr);
    doubler.prepare (sr);
    echo.prepare (sr);
    space.prepare (sr, maxChunk);

    dryLineL.prepare (pitch.getLatency());
    dryLineR.prepare (pitch.getLatency());
    setLatencySamples (pitch.getLatency());

    auto initGate = [this] (juce::SmoothedValue<float>& g, const std::atomic<float>* p)
    {
        g.reset (sr, 0.012);
        g.setCurrentAndTargetValue (F (p) > 0.5f ? 1.f : 0.f);
    };
    initGate (enComp, p_comp_on);
    initGate (enHeat, p_heat_on);
    initGate (enAir, p_air_on);
    initGate (enDbl, p_dbl_on);
    initGate (enEcho, p_echo_on);
    initGate (enSpace, p_space_on);

    inGainSm.reset (sr, 0.02);  inGainSm.setCurrentAndTargetValue (vrd::dbToLin (F (p_in_gain)));
    outGainSm.reset (sr, 0.02); outGainSm.setCurrentAndTargetValue (vrd::dbToLin (F (p_out_gain)));
    mixSm.reset (sr, 0.02);     mixSm.setCurrentAndTargetValue (F (p_mix_global) * 0.01f);
    bypassSm.reset (sr, 0.015); bypassSm.setCurrentAndTargetValue (F (p_bypass) > 0.5f ? 1.f : 0.f);
    powerSm.reset (sr, 0.02);   powerSm.setCurrentAndTargetValue (F (p_power) > 0.5f ? 1.f : 0.f);
}

template <typename Fn>
void VocalsRDAudioProcessor::runGated (juce::SmoothedValue<float>& en, bool on, float* L, float* R, int n, Fn&& fn)
{
    en.setTargetValue (on ? 1.f : 0.f);
    const bool settled = ! en.isSmoothing();
    if (settled && ! on) return;
    if (settled && on) { fn (L, R, n); return; }

    std::copy (L, L + n, tmpL.data());
    std::copy (R, R + n, tmpR.data());
    fn (tmpL.data(), tmpR.data(), n);
    for (int i = 0; i < n; ++i)
    {
        const float g = en.getNextValue();
        L[i] += (tmpL[(size_t) i] - L[i]) * g;
        R[i] += (tmpR[(size_t) i] - R[i]) * g;
    }
}

void VocalsRDAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int nIn = getTotalNumInputChannels(), nOut = getTotalNumOutputChannels();
    for (int c = nIn; c < nOut; ++c) buffer.clear (c, 0, n);
    if (nOut < 1 || n == 0) return;

    bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm())
                if (*b > 20.0) bpm = *b;

    float* ch0 = buffer.getWritePointer (0);
    float* ch1 = nOut > 1 ? buffer.getWritePointer (1) : nullptr;
    for (int pos = 0; pos < n; pos += maxChunk)
    {
        const int m = std::min (maxChunk, n - pos);
        processChunk (ch0 + pos, ch1 != nullptr ? ch1 + pos : nullptr, nIn > 1, m);
    }
}

void VocalsRDAudioProcessor::processChunk (float* l, float* r, bool stereoIn, int n)
{
    const bool power = F (p_power) > 0.5f;
    powerSm.setTargetValue (power ? 1.f : 0.f);

    // Apagado completo: silencio sin gastar CPU.
    if (! power && ! powerSm.isSmoothing() && powerSm.getCurrentValue() == 0.f)
    {
        std::fill (l, l + n, 0.f);
        if (r != nullptr) std::fill (r, r + n, 0.f);
        return;
    }

    // --- entrada
    float* wl = wL.data();
    float* wr = wR.data();
    for (int i = 0; i < n; ++i)
    {
        rawL[(size_t) i] = l[i];
        rawR[(size_t) i] = (r != nullptr && stereoIn) ? r[i] : l[i];
        dryL[(size_t) i] = dryLineL.process (rawL[(size_t) i]);
        dryR[(size_t) i] = dryLineR.process (rawR[(size_t) i]);
    }

    inGainSm.setTargetValue (vrd::dbToLin (F (p_in_gain)));
    float pkL = 0.f, pkR = 0.f;
    for (int i = 0; i < n; ++i)
    {
        const float g = inGainSm.getNextValue();
        wl[i] = rawL[(size_t) i] * g;
        wr[i] = rawR[(size_t) i] * g;
        pkL = std::max (pkL, std::fabs (wl[i]));
        pkR = std::max (pkR, std::fabs (wr[i]));
        monoIn[(size_t) i] = 0.5f * (wl[i] + wr[i]);
    }
    updatePeak (inPeakL, pkL);
    updatePeak (inPeakR, pkR);
    if (std::max (pkL, pkR) >= 0.999f) inClip.store (true, std::memory_order_relaxed);
    inTap.push (monoIn.data(), n);

    // --- afinación + armonías
    {
        PitchEngine::Params pp;
        pp.tuneOn = F (p_tune_on) > 0.5f;
        pp.key = (int) F (p_tune_key);
        pp.scale = (int) F (p_tune_scale);
        pp.speedMs = F (p_tune_speed);
        pp.amount = F (p_tune_amount) * 0.01f;
        pp.human = F (p_tune_human) * 0.01f;
        pp.harmOn = F (p_harm_on) > 0.5f;
        pp.interval = (int) F (p_harm_interval);
        pp.voices = (int) F (p_harm_voices);
        pp.harmMix = F (p_harm_mix) * 0.01f;
        pp.harmPan = F (p_harm_pan) * 0.01f;
        pp.mode = (int) F (p_mode);
        pitch.process (wl, wr, n, pp);
    }

    // --- compresión
    runGated (enComp, F (p_comp_on) > 0.5f, wl, wr, n, [this] (float* L, float* R, int m)
    {
        vrd::Compressor::Params cp { F (p_comp_thresh), F (p_comp_ratio), F (p_comp_attack), F (p_comp_release),
                                     F (p_comp_knee), F (p_comp_makeup), F (p_comp_mix) * 0.01f };
        compressor.process (L, R, m, cp);
    });
    if (F (p_comp_on) < 0.5f) compressor.grDb.store (0.f, std::memory_order_relaxed);

    // --- calor
    runGated (enHeat, F (p_heat_on) > 0.5f, wl, wr, n, [this] (float* L, float* R, int m)
    {
        vrd::Heat::Params hp { F (p_heat_drive), F (p_heat_sat) * 0.01f, F (p_heat_tone) * 0.01f,
                               F (p_heat_warm) * 0.01f, F (p_heat_mix) * 0.01f };
        heat.process (L, R, m, hp);
    });

    // --- aire
    runGated (enAir, F (p_air_on) > 0.5f, wl, wr, n, [this] (float* L, float* R, int m)
    {
        vrd::Air::Params ap { F (p_air_bright) * 0.01f, F (p_air_presence) * 0.01f, F (p_air_freq),
                              F (p_air_intensity) * 0.01f, F (p_air_mix) * 0.01f };
        air.process (L, R, m, ap);
    });

    // --- doblar
    runGated (enDbl, F (p_dbl_on) > 0.5f, wl, wr, n, [this] (float* L, float* R, int m)
    {
        vrd::Doubler::Params dp { (int) F (p_dbl_voices), F (p_dbl_detune), F (p_dbl_delay),
                                  F (p_dbl_stereo) * 0.01f, F (p_dbl_width) * 0.01f, F (p_dbl_mix) * 0.01f };
        doubler.process (L, R, m, dp);
    });

    // --- eco (con sincronización al tempo del DAW)
    runGated (enEcho, F (p_echo_on) > 0.5f, wl, wr, n, [this] (float* L, float* R, int m)
    {
        float timeMs = F (p_echo_time);
        if (F (p_echo_sync) > 0.5f)
        {
            const int div = std::max (0, std::min (8, (int) F (p_echo_div)));
            timeMs = (float) (60000.0 / bpm) * vrd::Choices::divBeats[div];
        }
        vrd::Echo::Params ep { std::min (timeMs, 3000.f), F (p_echo_fb) * 0.01f, F (p_echo_lp), F (p_echo_hp),
                               F (p_echo_stereo) * 0.01f, F (p_echo_mix) * 0.01f };
        echo.process (L, R, m, ep);
    });

    // --- espacio
    runGated (enSpace, F (p_space_on) > 0.5f, wl, wr, n, [this] (float* L, float* R, int m)
    {
        vrd::Space::Params sp { (int) F (p_space_type), F (p_space_size) * 0.01f, F (p_space_predelay),
                                F (p_space_decay) * 0.01f, F (p_space_damp) * 0.01f,
                                F (p_space_width) * 0.01f, F (p_space_mix) * 0.01f };
        space.process (L, R, m, sp);
    });

    // --- salida: ganancia, mix global, bypass, encendido
    outGainSm.setTargetValue (vrd::dbToLin (F (p_out_gain)));
    mixSm.setTargetValue (F (p_mix_global) * 0.01f);
    bypassSm.setTargetValue (F (p_bypass) > 0.5f ? 1.f : 0.f);

    float oPkL = 0.f, oPkR = 0.f;
    for (int i = 0; i < n; ++i)
    {
        const float og = outGainSm.getNextValue(), mx = mixSm.getNextValue();
        const float by = bypassSm.getNextValue(), pw = powerSm.getNextValue();
        const float dl = dryL[(size_t) i], dr = dryR[(size_t) i];

        float oL = dl + (wl[i] * og - dl) * mx;
        float oR = dr + (wr[i] * og - dr) * mx;
        oL = safetyClip (oL);
        oR = safetyClip (oR);
        oL += (dl - oL) * by;
        oR += (dr - oR) * by;
        oL *= pw;
        oR *= pw;

        oPkL = std::max (oPkL, std::fabs (oL));
        oPkR = std::max (oPkR, std::fabs (oR));
        monoOut[(size_t) i] = 0.5f * (oL + oR);

        if (r != nullptr) { l[i] = oL; r[i] = oR; }
        else l[i] = monoOut[(size_t) i];
    }
    updatePeak (outPeakL, oPkL);
    updatePeak (outPeakR, oPkR);
    if (std::max (oPkL, oPkR) >= 0.999f) outClip.store (true, std::memory_order_relaxed);
    outTap.push (monoOut.data(), n);
}

juce::AudioProcessorEditor* VocalsRDAudioProcessor::createEditor()
{
    return new VocalsRDAudioProcessorEditor (*this);
}

void VocalsRDAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", presets.getCurrentName(), nullptr);
    state.setProperty ("uiWidth", uiWidth, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void VocalsRDAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            apvts.replaceState (vt);
            const auto name = vt.getProperty ("preset", presets.getCurrentName()).toString();
            if (name.isNotEmpty()) presets.setCurrentName (name);
            uiWidth = juce::jlimit (700, 3600, (int) vt.getProperty ("uiWidth", uiWidth));
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalsRDAudioProcessor();
}
