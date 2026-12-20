#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <cmath>
#include <vector>
#include "Biquad.h"

namespace vrd
{
inline float dbToLin (float db) noexcept { return std::exp (db * 0.115129255f); }

// ===========================================================================
//  COMPRESIÓN: compresor feed-forward, detector de picos enlazado estéreo,
//  rodilla suave, suavizado attack/release en el dominio dB.
// ===========================================================================
class Compressor
{
public:
    struct Params { float threshDb, ratio, attackMs, releaseMs, kneeDb, makeupDb, mix; };

    void prepare (double sr) { fs = (float) sr; env = 0.f; grDb.store (0.f); }
    void reset() { env = 0.f; }

    void process (float* L, float* R, int n, const Params& p) noexcept
    {
        const float aAtt = std::exp (-1.f / (0.001f * std::max (0.05f, p.attackMs) * fs));
        const float aRel = std::exp (-1.f / (0.001f * std::max (1.f, p.releaseMs) * fs));
        const float invR = 1.f / std::max (1.f, p.ratio);
        const float W = p.kneeDb;
        float minEnv = 0.f;

        for (int i = 0; i < n; ++i)
        {
            const float lvl = std::max (std::fabs (L[i]), std::fabs (R[i]));
            const float db = 20.f * std::log10 (std::max (lvl, 1.0e-6f));
            const float over = db - p.threshDb;
            float outDb;
            if (W < 0.01f)
                outDb = over <= 0.f ? db : p.threshDb + over * invR;
            else if (2.f * over < -W)
                outDb = db;
            else if (2.f * std::fabs (over) <= W)
            {
                const float t = over + W * 0.5f;
                outDb = db + (invR - 1.f) * t * t / (2.f * W);
            }
            else
                outDb = p.threshDb + over * invR;

            const float gr = outDb - db; // <= 0
            env = (gr < env) ? aAtt * env + (1.f - aAtt) * gr
                             : aRel * env + (1.f - aRel) * gr;
            minEnv = std::min (minEnv, env);

            const float g = dbToLin (env + p.makeupDb);
            const float k = 1.f + p.mix * (g - 1.f); // mezcla paralela
            L[i] *= k;
            R[i] *= k;
        }
        grDb.store (minEnv, std::memory_order_relaxed);
    }

    std::atomic<float> grDb { 0.f };

private:
    float fs = 44100.f, env = 0.f;
};

// ===========================================================================
//  CALOR: saturación tanh asimétrica (armónicos pares/impares), compensación
//  de nivel, bloqueo de DC, tilt de tono y realce de graves.
// ===========================================================================
class Heat
{
public:
    struct Params { float driveDb, sat, tone, warm, mix; }; // sat/warm/mix 0..1, tone -1..1

    void prepare (double sr)
    {
        fs = sr;
        for (int c = 0; c < 2; ++c) { lp[c].reset(); hs[c].reset(); ls[c].reset(); xm1[c] = ym1[c] = 0.f; }
    }

    void process (float* L, float* R, int n, const Params& p) noexcept
    {
        const float tone = p.tone;
        for (int c = 0; c < 2; ++c)
        {
            lp[c].lowpass (fs, tone < 0.f ? 20000.0 * std::pow (0.15, (double) -tone) : 20000.0);
            hs[c].highShelf (fs, 3000.0, tone > 0.f ? 6.0 * tone : 0.0);
            ls[c].lowShelf (fs, 180.0, 5.0 * p.warm);
        }
        const float g = dbToLin (p.driveDb);
        const float comp = 1.f / std::pow (g, 0.7f);
        const float bias = 0.18f * p.warm;
        const float tb = std::tanh (bias);
        float* ch[2] = { L, R };

        for (int c = 0; c < 2; ++c)
        {
            float* x = ch[c];
            for (int i = 0; i < n; ++i)
            {
                const float dry = x[i];
                const float shaped = (std::tanh (g * dry + bias) - tb) * comp;
                float wet = dry + p.sat * (shaped - dry);

                // bloqueo de DC (la asimetría genera offset)
                const float y = wet - xm1[c] + 0.995f * ym1[c];
                xm1[c] = wet;
                ym1[c] = y;
                wet = y;

                wet = ls[c].process (wet);
                wet = hs[c].process (wet);
                wet = lp[c].process (wet);
                x[i] = dry + p.mix * (wet - dry);
            }
        }
    }

private:
    double fs = 44100.0;
    Biquad lp[2], hs[2], ls[2];
    float xm1[2] {}, ym1[2] {};
};

// ===========================================================================
//  AIRE: shelf de brillo + campana de presencia + excitador armónico suave.
// ===========================================================================
class Air
{
public:
    struct Params { float bright, presence, freq, intensity, mix; }; // 0..1 salvo freq (Hz)

    void prepare (double sr)
    {
        fs = sr;
        for (int c = 0; c < 2; ++c) { shelf[c].reset(); pk[c].reset(); hp1[c].reset(); hp2[c].reset(); }
    }

    void process (float* L, float* R, int n, const Params& p) noexcept
    {
        const double presF = std::min (5500.0, std::max (2500.0, (double) p.freq * 0.33));
        for (int c = 0; c < 2; ++c)
        {
            shelf[c].highShelf (fs, p.freq, 9.0 * p.bright, 0.9);
            pk[c].peak (fs, presF, 0.9, 5.0 * p.presence);
            hp1[c].highpass (fs, p.freq * 0.6);
            hp2[c].highpass (fs, p.freq * 0.8);
        }
        float* ch[2] = { L, R };
        const float exAmt = 0.5f * p.intensity;
        for (int c = 0; c < 2; ++c)
        {
            float* x = ch[c];
            for (int i = 0; i < n; ++i)
            {
                const float dry = x[i];
                float eq = pk[c].process (shelf[c].process (dry));
                const float h = hp1[c].process (dry);
                const float e = hp2[c].process (std::tanh (4.f * h) * 0.25f);
                const float wet = eq + exAmt * e;
                x[i] = dry + p.mix * (wet - dry);
            }
        }
    }

private:
    double fs = 44100.0;
    Biquad shelf[2], pk[2], hp1[2], hp2[2];
};

// ===========================================================================
//  DOBLAR: voces duplicadas con retardo + modulación (detune real por
//  efecto Doppler del retardo), panorama estéreo y ancho M/S.
// ===========================================================================
class Doubler
{
public:
    struct Params { int voices; float detuneCents, delayMs, stereo, width, mix; };

    void prepare (double sr)
    {
        fs = (float) sr;
        size = 1;
        while (size < (int) (0.35f * fs)) size <<= 1;
        mask = size - 1;
        buf.assign ((size_t) size, 0.f);
        w = 0;
        for (int k = 0; k < 4; ++k) phase[k] = 0.25f * (float) k * 2.f * (float) M_PI;
    }

    void process (float* L, float* R, int n, const Params& p) noexcept
    {
        static const float rate[4] = { 0.60f, 0.75f, 0.90f, 1.10f };
        static const float mult[4] = { 1.f, 1.35f, 1.7f, 2.05f };
        const int nv = std::max (1, std::min (4, p.voices));
        const float ratio = std::pow (2.f, p.detuneCents / 1200.f) - 1.f;

        float gl[4], gr[4], depth[4], base[4], inc[4];
        for (int k = 0; k < nv; ++k)
        {
            base[k] = p.delayMs * 0.001f * fs * mult[k];
            depth[k] = std::min (ratio / (2.f * (float) M_PI * rate[k]) * fs, base[k] * 0.8f);
            float pos = (k % 2 == 0 ? -1.f : 1.f) * p.stereo * (k < 2 ? 1.f : 0.5f);
            if (nv == 1) pos = 0.5f * p.stereo;
            const float a = (pos + 1.f) * (float) M_PI * 0.25f;
            const float norm = 1.4142f * 0.9f / std::sqrt ((float) nv);
            gl[k] = std::cos (a) * norm;
            gr[k] = std::sin (a) * norm;
            inc[k] = 2.f * (float) M_PI * rate[k] / fs;
        }

        for (int i = 0; i < n; ++i)
        {
            buf[(size_t) w] = 0.5f * (L[i] + R[i]);
            float wl = 0.f, wr = 0.f;
            for (int k = 0; k < nv; ++k)
            {
                const float d = base[k] + depth[k] * std::sin (phase[k]);
                phase[k] += inc[k];
                if (phase[k] > 6.2831853f) phase[k] -= 6.2831853f;
                const float y = readLin (d);
                wl += y * gl[k];
                wr += y * gr[k];
            }
            const float m = 0.5f * (wl + wr), s = 0.5f * (wl - wr) * p.width;
            w = (w + 1) & mask;
            L[i] += (m + s) * p.mix;
            R[i] += (m - s) * p.mix;
        }
    }

private:
    inline float readLin (float d) const noexcept
    {
        const float idx = (float) w - d;
        const int i0 = (int) std::floor (idx);
        const float t = idx - (float) i0;
        return buf[(size_t) (i0 & mask)] * (1.f - t) + buf[(size_t) ((i0 + 1) & mask)] * t;
    }

    std::vector<float> buf;
    int size = 1, mask = 0, w = 0;
    float fs = 44100.f;
    float phase[4] {};
};

// ===========================================================================
//  ECO: delay estéreo con filtros en el lazo de realimentación, ping-pong
//  continuo y tiempo suavizado (sin saltos de tono al cambiar de valor).
// ===========================================================================
class Echo
{
public:
    struct Params { float timeMs, fb, lpHz, hpHz, stereo, mix; };

    void prepare (double sr)
    {
        fs = sr;
        size = 1;
        while (size < (int) (3.2 * sr)) size <<= 1;
        mask = size - 1;
        bufL.assign ((size_t) size, 0.f);
        bufR.assign ((size_t) size, 0.f);
        w = 0;
        time.reset (sr, 0.08);
        time.setCurrentAndTargetValue (0.35f * (float) sr);
        for (int c = 0; c < 2; ++c) { lp[c].reset(); hp[c].reset(); }
    }

    void process (float* L, float* R, int n, const Params& p) noexcept
    {
        const float maxD = (float) (size - 8);
        time.setTargetValue (std::max (32.f, std::min (maxD, p.timeMs * 0.001f * (float) fs)));
        for (int c = 0; c < 2; ++c)
        {
            lp[c].lowpass (fs, p.lpHz);
            hp[c].highpass (fs, p.hpHz);
        }
        const float fb = std::min (p.fb, 0.95f), s = p.stereo;

        for (int i = 0; i < n; ++i)
        {
            const float d = time.getNextValue();
            const float yl = hp[0].process (lp[0].process (read (bufL, d)));
            const float yr = hp[1].process (lp[1].process (read (bufR, d)));
            const float fl = std::tanh (yl * fb), fr = std::tanh (yr * fb);
            const float inL = L[i], inR = R[i], mono = 0.5f * (inL + inR);

            bufL[(size_t) w] = inL * (1.f - s) + mono * s + fl * (1.f - s) + fr * s;
            bufR[(size_t) w] = inR * (1.f - s) + fr * (1.f - s) + fl * s;
            w = (w + 1) & mask;

            L[i] = inL + yl * p.mix;
            R[i] = inR + yr * p.mix;
        }
    }

private:
    inline float read (const std::vector<float>& b, float d) const noexcept
    {
        const float idx = (float) w - d;
        const int i0 = (int) std::floor (idx);
        const float t = idx - (float) i0;
        return b[(size_t) (i0 & mask)] * (1.f - t) + b[(size_t) ((i0 + 1) & mask)] * t;
    }

    std::vector<float> bufL, bufR;
    int size = 1, mask = 0, w = 0;
    double fs = 44100.0;
    Biquad lp[2], hp[2];
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> time;
};

// ===========================================================================
//  ESPACIO: reverb (Room / Hall / Plate) con pre-delay, decay, damping, ancho.
//  Núcleo: juce::Reverb (Freeverb) con mapeos distintos por tipo.
// ===========================================================================
class Space
{
public:
    struct Params { int type; float size, predelayMs, decay, damp, width, mix; };

    void prepare (double sr, int maxBlock)
    {
        fs = sr;
        reverb.setSampleRate (sr);
        reverb.reset();
        pdSize = 1;
        while (pdSize < (int) (0.3 * sr)) pdSize <<= 1;
        pdMask = pdSize - 1;
        pdL.assign ((size_t) pdSize, 0.f);
        pdR.assign ((size_t) pdSize, 0.f);
        pdW = 0;
        tmpL.assign ((size_t) maxBlock, 0.f);
        tmpR.assign ((size_t) maxBlock, 0.f);
        lastRoom = lastDamp = lastWidth = -1.f;
    }

    void process (float* L, float* R, int n, const Params& p) noexcept
    {
        static const float base[3] = { 0.25f, 0.55f, 0.45f };
        static const float span[3] = { 0.35f, 0.45f, 0.50f };
        const int t = std::max (0, std::min (2, p.type));
        float room = (base[t] + span[t] * p.size) * (0.35f + 0.65f * p.decay);
        room = std::max (0.f, std::min (1.f, room));
        const float damp = t == 2 ? p.damp * 0.6f : p.damp;

        if (room != lastRoom || damp != lastDamp || p.width != lastWidth)
        {
            juce::Reverb::Parameters rp;
            rp.roomSize = room;
            rp.damping = damp;
            rp.wetLevel = 0.33f;
            rp.dryLevel = 0.f;
            rp.width = p.width;
            rp.freezeMode = 0.f;
            reverb.setParameters (rp);
            lastRoom = room; lastDamp = damp; lastWidth = p.width;
        }

        const int pd = std::max (0, std::min (pdSize - 4, (int) (p.predelayMs * 0.001f * (float) fs)));
        for (int i = 0; i < n; ++i)
        {
            pdL[(size_t) pdW] = L[i];
            pdR[(size_t) pdW] = R[i];
            const int r = (pdW - pd) & pdMask;
            tmpL[(size_t) i] = pdL[(size_t) r];
            tmpR[(size_t) i] = pdR[(size_t) r];
            pdW = (pdW + 1) & pdMask;
        }
        reverb.processStereo (tmpL.data(), tmpR.data(), n);
        for (int i = 0; i < n; ++i)
        {
            L[i] += tmpL[(size_t) i] * p.mix;
            R[i] += tmpR[(size_t) i] * p.mix;
        }
    }

private:
    juce::Reverb reverb;
    std::vector<float> pdL, pdR, tmpL, tmpR;
    int pdSize = 1, pdMask = 0, pdW = 0;
    double fs = 44100.0;
    float lastRoom = -1.f, lastDamp = -1.f, lastWidth = -1.f;
};
} // namespace vrd
