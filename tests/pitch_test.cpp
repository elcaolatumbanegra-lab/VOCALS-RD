// Prueba numérica del motor de afinación (sin JUCE).
// g++ -std=c++17 -O2 -I../Source/DSP pitch_test.cpp -o pitch_test && ./pitch_test
#include <cstdio>
#include <cmath>
#include <vector>
#include "PitchEngine.h"

using namespace vrd;

static std::vector<float> makeVoice (double fs, double f0, double seconds, double vibCents = 0.0)
{
    const int n = (int) (fs * seconds);
    std::vector<float> x ((size_t) n);
    double ph = 0.0;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / fs;
        const double f = f0 * std::pow (2.0, vibCents * std::sin (2 * M_PI * 5.0 * t) / 1200.0);
        ph += 2 * M_PI * f / fs;
        double s = 0.0;
        for (int h = 1; h <= 12; ++h) s += std::sin (h * ph) / h;   // timbre armónico
        x[(size_t) i] = (float) (0.25 * s);
    }
    return x;
}

static double measureF0 (const std::vector<float>& x, double fs, size_t from, size_t to)
{
    PitchDetector d;
    d.prepare (fs);
    d.setRange (60.f, 1000.f);
    std::vector<double> v;
    for (size_t i = 0; i < x.size() && i < to; ++i)
        if (d.push (x[i]) && i >= from && d.isVoiced()) v.push_back (d.getF0());
    if (v.empty()) return 0.0;
    double s = 0; for (double a : v) s += a;
    return s / (double) v.size();
}

static double cents (double a, double b) { return 1200.0 * std::log2 (a / b); }

int main()
{
    int fails = 0;
    for (double fs : { 44100.0, 48000.0 })
    {
        std::printf ("=== fs = %.0f ===\n", fs);

        // 1) Detector: 215 Hz
        auto in = makeVoice (fs, 215.0, 2.0);
        const double fin = measureF0 (in, fs, (size_t) (fs * 0.5), in.size());
        std::printf ("detector 215 Hz -> %.2f Hz (%.1f cents)\n", fin, cents (fin, 215.0));
        if (std::fabs (cents (fin, 215.0)) > 15.0) { std::puts ("FAIL detector"); ++fails; }

        // 2) Afinación cromática: 215 Hz -> A3 = 220 Hz (instantánea)
        {
            PitchEngine e; e.prepare (fs);
            PitchEngine::Params p; p.tuneOn = true; p.key = 0; p.scale = 2; p.speedMs = 0.f; p.amount = 1.f; p.human = 0.f;
            std::vector<float> L = in, R = in;
            const int blk = 256;
            for (size_t i = 0; i + blk <= L.size(); i += blk) e.process (L.data() + i, R.data() + i, blk, p);
            const double fo = measureF0 (L, fs, (size_t) (fs * 1.0), L.size());
            std::printf ("tune chromatic 215 -> %.2f Hz (target 220.00, err %.1f cents), latency %d smp\n", fo, cents (fo, 220.0), e.getLatency());
            if (std::fabs (cents (fo, 220.0)) > 12.0) { std::puts ("FAIL tune"); ++fails; }
        }

        // 3) Afinación Do mayor: 233 Hz (A#3) -> la nota más cercana de la escala (A3=220 o B3=246.9)
        {
            auto y = makeVoice (fs, 233.0, 2.0);
            PitchEngine e; e.prepare (fs);
            PitchEngine::Params p; p.tuneOn = true; p.key = 0; p.scale = 0; p.speedMs = 0.f; p.amount = 1.f; p.human = 0.f;
            std::vector<float> L = y, R = y;
            for (size_t i = 0; i + 256 <= L.size(); i += 256) e.process (L.data() + i, R.data() + i, 256, p);
            const double fo = measureF0 (L, fs, (size_t) (fs * 1.0), L.size());
            const double a3 = 220.0, b3 = 246.94;
            const double err = std::min (std::fabs (cents (fo, a3)), std::fabs (cents (fo, b3)));
            std::printf ("tune C major 233 -> %.2f Hz (nearest scale note err %.1f cents)\n", fo, err);
            if (err > 12.0) { std::puts ("FAIL scale"); ++fails; }
        }

        // 4) Sin corrección: la señal debe salir (retrasada) con energía parecida y mismo tono
        {
            PitchEngine e; e.prepare (fs);
            PitchEngine::Params p; p.tuneOn = false; p.harmOn = false;
            std::vector<float> L = in, R = in;
            for (size_t i = 0; i + 256 <= L.size(); i += 256) e.process (L.data() + i, R.data() + i, 256, p);
            double ei = 0, eo = 0;
            for (size_t i = (size_t) fs; i < L.size(); ++i) { ei += (double) in[i - (size_t) e.getLatency()] * in[i - (size_t) e.getLatency()]; eo += (double) L[i] * L[i]; }
            const double err = 10.0 * std::log10 (eo / ei);
            std::printf ("bypass passthrough level diff: %.3f dB\n", err);
            if (std::fabs (err) > 0.5) { std::puts ("FAIL passthrough"); ++fails; }
        }

        // 5) Ratio 1 con tune activo y nota ya afinada (220 Hz): sin efecto peine
        {
            auto y = makeVoice (fs, 220.0, 2.0);
            PitchEngine e; e.prepare (fs);
            PitchEngine::Params p; p.tuneOn = true; p.scale = 2; p.speedMs = 20.f; p.amount = 1.f; p.human = 0.f;
            std::vector<float> L = y, R = y;
            for (size_t i = 0; i + 256 <= L.size(); i += 256) e.process (L.data() + i, R.data() + i, 256, p);
            double ei = 0, eo = 0;
            for (size_t i = (size_t) (fs * 1.0); i < L.size(); ++i) { ei += (double) y[i] * y[i]; eo += (double) L[i] * L[i]; }
            const double err = 10.0 * std::log10 (eo / ei);
            std::printf ("tune on, already in tune: level diff %.2f dB (comb filtering would show a large loss)\n", err);
            if (std::fabs (err) > 1.5) { std::puts ("FAIL comb"); ++fails; }
        }

        // 6) Armonías: aislamos la voz añadida (salida - original retrasada) y medimos su tono
        {
            struct Case { int interval, voices; double f0; double expect; const char* name; };
            // Do mayor, tónica C. 220 Hz = A3 (grado 6). Tercera arriba diatónica = C4 (261.63). Quinta arriba = E4 (329.63). Octava = 440.
            const Case cases[] = { { 2, 1, 220.0, 440.0, "octave" }, { 0, 1, 220.0, 261.63, "third (A->C)" }, { 1, 1, 220.0, 329.63, "fifth (A->E)" } };
            for (const auto& c : cases)
            {
                auto y = makeVoice (fs, c.f0, 2.0);
                PitchEngine e; e.prepare (fs);
                PitchEngine::Params p; p.tuneOn = false; p.harmOn = true; p.interval = c.interval; p.voices = c.voices;
                p.harmMix = 1.f / 0.9f; p.harmPan = 0.f; p.scale = 0; p.key = 0;
                std::vector<float> L = y, R = y;
                for (size_t i = 0; i + 256 <= L.size(); i += 256) e.process (L.data() + i, R.data() + i, 256, p);
                const size_t lat = (size_t) e.getLatency();
                std::vector<float> res (L.size(), 0.f);
                for (size_t i = lat; i < L.size(); ++i) res[i] = L[i] - y[i - lat];
                const double fo = measureF0 (res, fs, (size_t) (fs * 1.0), res.size());
                std::printf ("harmony %-13s -> %.2f Hz (expected %.2f, err %.1f cents)\n", c.name, fo, c.expect, cents (fo, c.expect));
                if (std::fabs (cents (fo, c.expect)) > 15.0) { std::puts ("FAIL harmony"); ++fails; }
            }
        }
    }
    std::puts (fails ? "\nRESULT: FAILURES" : "\nRESULT: ALL OK");
    return fails ? 1 : 0;
}
