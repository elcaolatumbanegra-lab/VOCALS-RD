#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "Biquad.h"
#include "ScaleUtils.h"

// ---------------------------------------------------------------------------
//  Motor de afinación y armonías de VOCALS RD (sin dependencias externas).
//
//  1) PitchDetector : algoritmo YIN sobre la señal diezmada (~11 kHz).
//  2) PitchShifter  : cambiador de tono en el dominio del tiempo con dos
//                     lecturas cruzadas cuya separación se bloquea a un
//                     múltiplo del periodo fundamental detectado (evita el
//                     efecto "peine" del shifter clásico).
//  3) PitchEngine   : afinador (cuantiza a la escala) + hasta 4 voces de
//                     armonía diatónica (tercera/quinta/octava).
// ---------------------------------------------------------------------------
namespace vrd
{
class PitchDetector
{
public:
    static constexpr int kWin = 512;       // ventana (muestras diezmadas)
    static constexpr int kHop = 64;        // salto entre análisis
    static constexpr int kTauCap = 256;    // lag máximo

    void prepare (double sr)
    {
        decim = std::max (1, (int) std::lround (sr / 11025.0));
        fsD = sr / decim;
        aa1.lowpass (sr, std::min (4200.0, fsD * 0.42));
        aa2 = aa1;
        aa1.reset();
        aa2.reset();
        ring.assign (kWin, 0.f);
        win.assign (kWin, 0.f);
        cm.assign (kTauCap + 2, 0.f);
        wpos = 0; decCount = 0; hopCount = 0;
        voiced = false; f0 = 0.f; conf = 0.f;
    }

    void setRange (float fMin, float fMax) { fmin = fMin; fmax = fMax; }

    // Devuelve true cuando hay un nuevo resultado disponible.
    bool push (float x) noexcept
    {
        const float y = aa2.process (aa1.process (x));
        if (++decCount < decim) return false;
        decCount = 0;
        ring[(size_t) wpos] = y;
        wpos = (wpos + 1) % kWin;
        if (++hopCount < kHop) return false;
        hopCount = 0;
        analyse();
        return true;
    }

    bool isVoiced() const noexcept { return voiced; }
    float getF0() const noexcept { return f0; }
    float getConfidence() const noexcept { return conf; }
    float hopSeconds (double sr) const noexcept { return (float) (kHop * decim / sr); }

private:
    void analyse() noexcept
    {
        for (int i = 0; i < kWin; ++i) win[(size_t) i] = ring[(size_t) ((wpos + i) % kWin)];

        float e = 0.f;
        for (int i = 0; i < kWin; ++i) e += win[(size_t) i] * win[(size_t) i];
        const float rms = std::sqrt (e / (float) kWin);
        voiced = false;
        if (rms < 0.0025f) return;

        const int tauMin = std::max (2, (int) (fsD / fmax));
        const int tauMax = std::min (kTauCap, (int) (fsD / fmin));
        if (tauMax <= tauMin + 2) return;

        const int H = kWin - kTauCap;
        const float* x = win.data();
        float running = 0.f;
        cm[0] = 1.f;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            float d = 0.f;
            for (int j = 0; j < H; ++j)
            {
                const float diff = x[j] - x[j + tau];
                d += diff * diff;
            }
            running += d;
            cm[(size_t) tau] = running > 1e-12f ? d * (float) tau / running : 1.f;
        }

        int tauEst = -1;
        for (int tau = tauMin; tau < tauMax; ++tau)
        {
            if (cm[(size_t) tau] < 0.15f)
            {
                while (tau + 1 < tauMax && cm[(size_t) tau + 1] < cm[(size_t) tau]) ++tau;
                tauEst = tau;
                break;
            }
        }
        if (tauEst < 0)
        {
            float mn = 1e9f; int arg = -1;
            for (int tau = tauMin; tau < tauMax; ++tau)
                if (cm[(size_t) tau] < mn) { mn = cm[(size_t) tau]; arg = tau; }
            if (arg < 0 || mn > 0.30f) return;
            tauEst = arg;
        }

        float t = (float) tauEst;
        if (tauEst > 1 && tauEst < tauMax - 1)
        {
            const float a = cm[(size_t) tauEst - 1], b = cm[(size_t) tauEst], c = cm[(size_t) tauEst + 1];
            const float den = a + c - 2.f * b;
            if (std::fabs (den) > 1e-9f) t += 0.5f * (a - c) / den;
        }
        f0 = (float) (fsD / t);
        conf = 1.f - cm[(size_t) tauEst];
        voiced = true;
    }

    Biquad aa1, aa2;
    std::vector<float> ring, win, cm;
    int decim = 4, wpos = 0, decCount = 0, hopCount = 0;
    double fsD = 11025.0;
    float fmin = 70.f, fmax = 1000.f;
    bool voiced = false;
    float f0 = 0.f, conf = 0.f;
};

// ---------------------------------------------------------------------------
class PitchShifter
{
public:
    void prepare (double sr)
    {
        defaultS = (float) (0.015 * sr);
        minS = (float) (0.006 * sr);
        maxS = (float) (0.030 * sr);
        size = 1;
        while (size < (int) (4.f * maxS) + 64) size <<= 1;
        mask = size - 1;
        buf.assign ((size_t) size, 0.f);
        w = 0; phase = 0.0;
        G1 = G2 = 2.0 * defaultS;
        period = 0.f;
    }

    // Retardo medio (muestras) que introduce a relación 1:1.
    static int nominalLatency (double sr) { return (int) std::lround (0.015 * sr) + 2; }

    void setPeriod (float periodSamples) noexcept { period = periodSamples; }

    // Escribe sin leer (mantiene el buffer actualizado cuando la voz está inactiva).
    inline void push (float in) noexcept
    {
        buf[(size_t) w] = in;
        w = (w + 1) & mask;
    }

    inline float process (float in, float ratio) noexcept
    {
        buf[(size_t) w] = in;

        const double p1 = phase;
        double p2 = phase + 0.5;
        if (p2 >= 1.0) p2 -= 1.0;

        const float d1 = 2.f + (float) (p1 * G1);
        const float d2 = 2.f + (float) (p2 * G2);
        const float s1 = std::sin ((float) M_PI * (float) p1);
        const float s2 = std::sin ((float) M_PI * (float) p2);
        const float out = s1 * s1 * read (d1) + s2 * s2 * read (d2);

        const double Gavg = 0.5 * (G1 + G2);
        double np = phase + (1.0 - (double) ratio) / Gavg;
        const bool wrap1 = (np >= 1.0 || np < 0.0);
        const bool wrap2 = ((phase < 0.5) != (np < 0.5));
        if (wrap1) np -= std::floor (np);
        if (wrap1) G1 = chooseG();
        if (wrap2) G2 = chooseG();
        phase = np;

        w = (w + 1) & mask;
        return out;
    }

private:
    double chooseG() const noexcept
    {
        float S = defaultS;
        if (period > 24.f)
        {
            const float k = std::max (1.f, std::round (defaultS / period));
            S = std::min (maxS, std::max (minS, k * period));
        }
        return 2.0 * (double) S;
    }

    static inline float hermite (float xm1, float x0, float x1, float x2, float t) noexcept
    {
        const float c0 = x0;
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * t + c2) * t + c1) * t + c0;
    }

    inline float read (float d) const noexcept
    {
        const float idx = (float) w - d;
        const int i0 = (int) std::floor (idx);
        const float t = idx - (float) i0;
        return hermite (buf[(size_t) ((i0 - 1) & mask)], buf[(size_t) (i0 & mask)],
                        buf[(size_t) ((i0 + 1) & mask)], buf[(size_t) ((i0 + 2) & mask)], t);
    }

    std::vector<float> buf;
    int size = 1, mask = 0, w = 0;
    double phase = 0.0, G1 = 1.0, G2 = 1.0;
    float defaultS = 600.f, minS = 250.f, maxS = 1200.f, period = 0.f;
};

// ---------------------------------------------------------------------------
class PitchEngine
{
public:
    static constexpr int kMaxVoices = 4;

    struct Params
    {
        bool tuneOn = false;
        int key = 0, scale = 0;
        float speedMs = 30.f, amount = 0.75f, human = 0.3f;
        bool harmOn = false;
        int interval = 0, voices = 2;
        float harmMix = 0.35f, harmPan = 0.6f;
        int mode = 0; // 0 Vocal, 1 Rap, 2 Speech
    };

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        detector.prepare (fs);
        for (auto& s : shifters) s.prepare (fs);
        latency = PitchShifter::nominalLatency (fs);
        dryL.prepare (latency);
        dryR.prepare (latency);
        hopSec = detector.hopSeconds (fs);
        slowCoef = 1.f - std::exp (-hopSec / 0.12f);
        blendCoef = 1.f - std::exp (-1.f / (0.010f * (float) fs));
        harmSmooth = 1.f - std::exp (-1.f / (0.020f * (float) fs));
        reset();
    }

    void reset()
    {
        cs = csTarget = 0.f;
        tuneBlend = 0.f; harmGain = 0.f;
        hasSlow = false; everVoiced = false; unvoicedHops = 0; lastNote = 60;
        for (int v = 0; v < kMaxVoices; ++v) { hs[v] = hTarget[v] = 0.f; vg[v] = 0.f; }
        ctr = 0; ratioT = 1.f;
        for (int v = 0; v < kMaxVoices; ++v) ratioH[v] = 1.f;
    }

    int getLatency() const noexcept { return latency; }

    // Procesa L/R in-place. La salida está retrasada `getLatency()` muestras.
    void process (float* L, float* R, int n, const Params& p) noexcept
    {
        switch (p.mode)
        {
            case 1:  detector.setRange (65.f, 600.f);  speedMul = 1.8f; humanMin = 0.f;  break;
            case 2:  detector.setRange (60.f, 400.f);  speedMul = 2.5f; humanMin = 0.5f; break;
            default: detector.setRange (70.f, 1000.f); speedMul = 1.f;  humanMin = 0.f;  break;
        }
        const float human = std::max (p.human, humanMin);
        const float tau = p.speedMs * speedMul;
        const float csCoef = tau <= 0.5f ? 1.f : 1.f - std::exp (-1.f / (tau * 0.001f * (float) fs));
        const int nv = std::max (1, std::min (kMaxVoices, p.voices));

        float gL[kMaxVoices], gR[kMaxVoices];
        for (int v = 0; v < kMaxVoices; ++v)
        {
            float pos = (v % 2 == 0 ? -1.f : 1.f) * p.harmPan * (v < 2 ? 1.f : 0.5f);
            if (nv == 1) pos = 0.5f * p.harmPan;
            const float a = (pos + 1.f) * (float) M_PI * 0.25f;
            gL[v] = std::cos (a) * 1.4142f;
            gR[v] = std::sin (a) * 1.4142f;
        }
        const float voiceLevel = p.harmMix * 0.9f / std::sqrt ((float) nv);

        if (! everVoiced) lastNote = 60 + p.key;
        setHarmTargets (p);

        for (int i = 0; i < n; ++i)
        {
            const float inL = L[i], inR = R[i];
            const float mono = 0.5f * (inL + inR);

            if (detector.push (mono)) onPitch (p, human);

            const float dl = dryL.process (inL);
            const float dr = dryR.process (inR);

            // --- afinador
            if (! p.tuneOn) csTarget = 0.f;
            cs += (csTarget - cs) * csCoef;
            tuneBlend += ((p.tuneOn ? 1.f : 0.f) - tuneBlend) * blendCoef;

            if ((ctr++ & 7) == 0)
            {
                ratioT = std::exp2 (cs * (1.f / 12.f));
                for (int v = 0; v < kMaxVoices; ++v)
                    ratioH[v] = std::exp2 ((cs + hs[v]) * (1.f / 12.f));
            }

            const float tuned = shifters[0].process (mono, ratioT);
            float outL = dl + (tuned - dl) * tuneBlend;
            float outR = dr + (tuned - dr) * tuneBlend;

            // --- armonías
            harmGain += ((p.harmOn ? 1.f : 0.f) - harmGain) * blendCoef;
            float hL = 0.f, hR = 0.f;
            for (int v = 0; v < kMaxVoices; ++v)
            {
                hs[v] += (hTarget[v] - hs[v]) * harmSmooth;
                vg[v] += (((v < nv) ? 1.f : 0.f) - vg[v]) * blendCoef;
                auto& sh = shifters[(size_t) v + 1];
                if (harmGain < 1e-4f && ! p.harmOn)
                {
                    sh.push (mono);
                }
                else if (vg[v] < 1e-4f && v >= nv)
                {
                    sh.push (mono);
                }
                else
                {
                    const float y = sh.process (mono, ratioH[v]) * vg[v];
                    hL += y * gL[v];
                    hR += y * gR[v];
                }
            }
            outL += hL * voiceLevel * harmGain;
            outR += hR * voiceLevel * harmGain;

            L[i] = outL;
            R[i] = outR;
        }
    }

private:
    void setHarmTargets (const Params& p) noexcept
    {
        static const int steps[3][kMaxVoices] = { { 2, -2, 9, -9 },     // Tercera
                                                   { 4, -3, 11, -10 },   // Quinta
                                                   { 7, -7, 14, -14 } }; // Octava
        const int s = std::max (0, std::min (2, p.interval));
        const int sc = (p.scale == 1) ? 1 : 0;
        for (int v = 0; v < kMaxVoices; ++v)
            hTarget[v] = (float) scaleStepSemis (lastNote, p.key, sc, steps[s][v]);
    }

    void onPitch (const Params& p, float human) noexcept
    {
        if (detector.isVoiced())
        {
            unvoicedHops = 0;
            everVoiced = true;
            const float f0 = detector.getF0();
            const float m = 69.f + 12.f * std::log2 (f0 / 440.f);

            if (! hasSlow || std::fabs (m - mSlow) > 0.9f) { mSlow = m; hasSlow = true; }
            else mSlow += slowCoef * (m - mSlow);

            const float T = snapToScale (mSlow, p.key, p.scale);
            lastNote = (int) std::lround (T);

            float c = (T - m) + human * (m - mSlow);
            c = std::max (-7.f, std::min (7.f, c * p.amount));
            csTarget = p.tuneOn ? c : 0.f;

            const float period = (float) (fs / f0);
            for (auto& s : shifters) s.setPeriod (period);
            setHarmTargets (p);
        }
        else
        {
            ++unvoicedHops;
            if (unvoicedHops > 10) csTarget = 0.f;
            if (unvoicedHops > 60) hasSlow = false;
        }
    }

    double fs = 44100.0;
    PitchDetector detector;
    std::array<PitchShifter, kMaxVoices + 1> shifters;
    IntDelay dryL, dryR;
    int latency = 0;

    float hopSec = 0.006f, slowCoef = 0.05f, blendCoef = 0.002f, harmSmooth = 0.001f;
    float speedMul = 1.f, humanMin = 0.f;
    float cs = 0.f, csTarget = 0.f, tuneBlend = 0.f, harmGain = 0.f;
    float mSlow = 60.f;
    bool hasSlow = false, everVoiced = false;
    int unvoicedHops = 0, lastNote = 60, ctr = 0;
    float hs[kMaxVoices] {}, hTarget[kMaxVoices] {}, vg[kMaxVoices] {}, ratioH[kMaxVoices] {};
    float ratioT = 1.f;
};
} // namespace vrd
