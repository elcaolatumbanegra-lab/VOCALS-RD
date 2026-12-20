#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace vrd
{
// Filtro bicuadrático (forma transpuesta II) con coeficientes RBJ.
// No reserva memoria: se puede reconfigurar desde el hilo de audio.
struct Biquad
{
    float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
    float z1 = 0.f, z2 = 0.f;

    inline float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void reset() noexcept { z1 = z2 = 0.f; }

    void setCoeffs (double B0, double B1, double B2, double A0, double A1, double A2) noexcept
    {
        const double inv = 1.0 / A0;
        b0 = (float) (B0 * inv);
        b1 = (float) (B1 * inv);
        b2 = (float) (B2 * inv);
        a1 = (float) (A1 * inv);
        a2 = (float) (A2 * inv);
    }

    static double limitFreq (double fs, double f) noexcept { return std::min (std::max (f, 10.0), fs * 0.45); }

    void lowpass (double fs, double f, double q = 0.70710678) noexcept
    {
        f = limitFreq (fs, f);
        const double w = 2.0 * M_PI * f / fs, c = std::cos (w), s = std::sin (w), al = s / (2.0 * q);
        setCoeffs ((1 - c) * 0.5, 1 - c, (1 - c) * 0.5, 1 + al, -2 * c, 1 - al);
    }

    void highpass (double fs, double f, double q = 0.70710678) noexcept
    {
        f = limitFreq (fs, f);
        const double w = 2.0 * M_PI * f / fs, c = std::cos (w), s = std::sin (w), al = s / (2.0 * q);
        setCoeffs ((1 + c) * 0.5, -(1 + c), (1 + c) * 0.5, 1 + al, -2 * c, 1 - al);
    }

    void peak (double fs, double f, double q, double gainDb) noexcept
    {
        f = limitFreq (fs, f);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * M_PI * f / fs, c = std::cos (w), s = std::sin (w), al = s / (2.0 * q);
        setCoeffs (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }

    void lowShelf (double fs, double f, double gainDb, double S = 1.0) noexcept
    {
        f = limitFreq (fs, f);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * M_PI * f / fs, c = std::cos (w), s = std::sin (w);
        const double al = s * 0.5 * std::sqrt ((A + 1 / A) * (1 / S - 1) + 2);
        const double sq = 2 * std::sqrt (A) * al;
        setCoeffs (A * ((A + 1) - (A - 1) * c + sq),
                   2 * A * ((A - 1) - (A + 1) * c),
                   A * ((A + 1) - (A - 1) * c - sq),
                   (A + 1) + (A - 1) * c + sq,
                   -2 * ((A - 1) + (A + 1) * c),
                   (A + 1) + (A - 1) * c - sq);
    }

    void highShelf (double fs, double f, double gainDb, double S = 1.0) noexcept
    {
        f = limitFreq (fs, f);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * M_PI * f / fs, c = std::cos (w), s = std::sin (w);
        const double al = s * 0.5 * std::sqrt ((A + 1 / A) * (1 / S - 1) + 2);
        const double sq = 2 * std::sqrt (A) * al;
        setCoeffs (A * ((A + 1) + (A - 1) * c + sq),
                   -2 * A * ((A - 1) + (A + 1) * c),
                   A * ((A + 1) + (A - 1) * c - sq),
                   (A + 1) - (A - 1) * c + sq,
                   2 * ((A - 1) - (A + 1) * c),
                   (A + 1) - (A - 1) * c - sq);
    }
};

// Retardo entero estéreo/mono para compensar latencia en las rutas "dry".
struct IntDelay
{
    std::vector<float> buf;
    int w = 0, size = 1, d = 0;

    void prepare (int delaySamples)
    {
        d = std::max (0, delaySamples);
        size = d + 1;
        buf.assign ((size_t) size, 0.f);
        w = 0;
    }

    inline float process (float x) noexcept
    {
        if (d == 0) return x;
        buf[(size_t) w] = x;
        int r = w - d;
        if (r < 0) r += size;
        const float y = buf[(size_t) r];
        if (++w == size) w = 0;
        return y;
    }
};
} // namespace vrd
