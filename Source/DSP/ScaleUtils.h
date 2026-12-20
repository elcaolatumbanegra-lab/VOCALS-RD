#pragma once
#include <cmath>

namespace vrd
{
// scale: 0 = Major, 1 = Minor (natural), 2 = Chromatic
inline bool inScale (int pitchClass, int key, int scale) noexcept
{
    static const bool major[12] = { 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1 };
    static const bool minor[12] = { 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0 };
    if (scale == 2) return true;
    const int rel = (((pitchClass - key) % 12) + 12) % 12;
    return scale == 1 ? minor[rel] : major[rel];
}

// Nota MIDI (entera) de la escala más cercana a una nota MIDI fraccionaria.
inline float snapToScale (float midi, int key, int scale) noexcept
{
    const int base = (int) std::floor (midi + 0.5f);
    float best = (float) base, bestD = 1e9f;
    for (int k = -6; k <= 6; ++k)
    {
        const int cand = base + k;
        if (! inScale (((cand % 12) + 12) % 12, key, scale)) continue;
        const float d = std::fabs ((float) cand - midi);
        if (d < bestD) { bestD = d; best = (float) cand; }
    }
    return best;
}

// Semitonos que hay que sumar a `note` para subir `steps` grados de la escala
// (steps puede ser negativo). scale: 0 = mayor, 1 = menor (cromática usa mayor).
inline int scaleStepSemis (int note, int key, int scale, int steps) noexcept
{
    static const int majorIv[7] = { 0, 2, 4, 5, 7, 9, 11 };
    static const int minorIv[7] = { 0, 2, 3, 5, 7, 8, 10 };
    const int* iv = (scale == 1) ? minorIv : majorIv;
    const int rel = (((note - key) % 12) + 12) % 12;
    int idx = 0;
    for (int i = 0; i < 7; ++i) if (iv[i] <= rel) idx = i;
    const int newIdx = idx + steps;
    const int oct = newIdx >= 0 ? newIdx / 7 : -((-newIdx + 6) / 7);
    const int di = newIdx - 7 * oct;
    return iv[di] + 12 * oct - iv[idx];
}
} // namespace vrd
