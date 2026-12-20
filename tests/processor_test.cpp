// Prueba de integración: carga el procesador real, aplica cada preset y procesa audio.
#include "../Source/PluginProcessor.h"
#include <cstdio>

static void fillVoice (juce::AudioBuffer<float>& b, double fs, long& t, double f0)
{
    for (int i = 0; i < b.getNumSamples(); ++i, ++t)
    {
        const double vib = std::pow (2.0, 15.0 * std::sin (2 * M_PI * 5.5 * t / fs) / 1200.0);
        double s = 0; for (int h = 1; h <= 10; ++h) s += std::sin (2 * M_PI * f0 * vib * h * t / fs) / h;
        const double env = (std::fmod (t / fs, 1.0) < 0.8) ? 1.0 : 0.0; // pausas
        b.setSample (0, i, (float) (0.3 * s * env));
        b.setSample (1, i, (float) (0.3 * s * env));
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    int fails = 0;
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        VocalsRDAudioProcessor p;
        p.setPlayConfigDetails (2, 2, fs, 512);
        p.prepareToPlay (fs, 512);
        const int nPresets = p.presets.getNumFactory();
        std::printf ("fs=%.0f latency=%d samples, presets=%d\n", fs, p.getLatencySamples(), nPresets);
        for (int pr = 0; pr < nPresets; ++pr)
        {
            p.presets.loadByIndex (pr);
            juce::AudioBuffer<float> buf (2, 512);
            juce::MidiBuffer midi;
            long t = 0; bool bad = false; float peak = 0.f; double energy = 0;
            for (int blk = 0; blk < (int) (fs * 3 / 512); ++blk)
            {
                fillVoice (buf, fs, t, 196.0 + 20.0 * (blk / 100));
                p.processBlock (buf, midi);
                for (int c = 0; c < 2; ++c)
                    for (int i = 0; i < 512; ++i)
                    {
                        const float v = buf.getSample (c, i);
                        if (! std::isfinite (v)) bad = true;
                        peak = std::max (peak, std::fabs (v)); energy += v * v;
                    }
            }
            std::printf ("  %-18s peak %.3f rms %.3f %s\n", p.presets.getCurrentName().toRawUTF8(), peak,
                         std::sqrt (energy / (fs * 3 * 2)), bad ? "NaN/Inf!" : "ok");
            if (bad || peak > 1.001f || energy < 1e-3) ++fails;
        }

        // estado: guardar / restaurar
        p.presets.loadByIndex (4);
        juce::MemoryBlock mb; p.getStateInformation (mb);
        VocalsRDAudioProcessor q; q.setPlayConfigDetails (2, 2, fs, 512); q.prepareToPlay (fs, 512);
        q.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool same = std::abs (q.apvts.getRawParameterValue ("comp_thresh")->load() - p.apvts.getRawParameterValue ("comp_thresh")->load()) < 1e-4
                       && q.presets.getCurrentName() == p.presets.getCurrentName()
                       && (int) q.apvts.getRawParameterValue ("tune_key")->load() == 0;
        std::printf ("  state roundtrip: %s (preset '%s')\n", same ? "ok" : "FAIL", q.presets.getCurrentName().toRawUTF8());
        if (! same) ++fails;

        // preset de usuario
        const bool saved = p.presets.saveUser ("TestUser_VRD");
        p.presets.loadByIndex (0);
        const bool loaded = p.presets.loadFile (p.presets.getUserFolder().getChildFile ("TestUser_VRD.vrdpreset"));
        std::printf ("  user preset save/load: %s/%s, tune_key=%d\n", saved ? "ok" : "FAIL", loaded ? "ok" : "FAIL",
                     (int) p.apvts.getRawParameterValue ("tune_key")->load());
        p.presets.getUserFolder().getChildFile ("TestUser_VRD.vrdpreset").deleteFile();
        if (! saved || ! loaded) ++fails;

        // bypass / power
        p.apvts.getParameter ("bypass")->setValueNotifyingHost (1.f);
        juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi; long t = 0;
        for (int blk = 0; blk < 60; ++blk) { fillVoice (buf, fs, t, 200.0); p.processBlock (buf, midi); }
        p.apvts.getParameter ("power")->setValueNotifyingHost (0.f);
        for (int blk = 0; blk < 20; ++blk) { fillVoice (buf, fs, t, 200.0); p.processBlock (buf, midi); }
        std::printf ("  power off -> output peak %.4f\n", buf.getMagnitude (0, 512));
        if (buf.getMagnitude (0, 512) > 1e-6f) ++fails;

        // tamaño de bloque irregular y mono
        p.apvts.getParameter ("power")->setValueNotifyingHost (1.f);
        p.apvts.getParameter ("bypass")->setValueNotifyingHost (0.f);
        for (int sz : { 1, 7, 64, 333, 2048, 5000 })
        {
            juce::AudioBuffer<float> b2 (2, sz);
            fillVoice (b2, fs, t, 220.0);
            p.processBlock (b2, midi);
            for (int i = 0; i < sz; ++i) if (! std::isfinite (b2.getSample (0, i))) { ++fails; break; }
        }
    }
    std::puts (fails ? "RESULT: FAILURES" : "RESULT: ALL OK");
    return fails ? 1 : 0;
}
