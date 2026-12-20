#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Lista única de parámetros: se usa para generar IDs y punteros atómicos.
#define VRD_ALL_PARAMS(X)                                                                                  \
    X (power) X (bypass) X (mode) X (mix_global) X (in_gain) X (out_gain)                                  \
    X (tune_on) X (tune_key) X (tune_scale) X (tune_speed) X (tune_amount) X (tune_human)                  \
    X (harm_on) X (harm_interval) X (harm_voices) X (harm_mix) X (harm_pan)                                \
    X (comp_on) X (comp_thresh) X (comp_ratio) X (comp_attack) X (comp_release) X (comp_knee)              \
    X (comp_makeup) X (comp_mix)                                                                           \
    X (heat_on) X (heat_drive) X (heat_sat) X (heat_tone) X (heat_warm) X (heat_mix)                       \
    X (air_on) X (air_bright) X (air_presence) X (air_freq) X (air_intensity) X (air_mix)                  \
    X (dbl_on) X (dbl_voices) X (dbl_detune) X (dbl_delay) X (dbl_stereo) X (dbl_width) X (dbl_mix)        \
    X (echo_on) X (echo_time) X (echo_sync) X (echo_div) X (echo_fb) X (echo_lp) X (echo_hp)               \
    X (echo_stereo) X (echo_mix)                                                                           \
    X (space_on) X (space_type) X (space_size) X (space_predelay) X (space_decay) X (space_damp)           \
    X (space_width) X (space_mix)

namespace vrd
{
namespace ID
{
#define X(n) inline constexpr const char* n = #n;
    VRD_ALL_PARAMS (X)
#undef X
}

namespace Choices
{
    inline juce::StringArray keys()      { return { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; }
    inline juce::StringArray scales()    { return { "Major", "Minor", "Chromatic" }; }
    inline juce::StringArray intervals() { return { "Tercera", "Quinta", "Octava" }; }
    inline juce::StringArray modes()     { return { "Vocal", "Rap", "Speech" }; }
    inline juce::StringArray spaces()    { return { "Room", "Hall", "Plate" }; }
    inline juce::StringArray divisions() { return { "1/2", "1/4", "1/4 D", "1/4 T", "1/8", "1/8 D", "1/8 T", "1/16", "1/16 T" }; }
    // Duración de cada división en negras (1.0 = una negra)
    inline constexpr float divBeats[9] = { 2.f, 1.f, 1.5f, 0.6666667f, 0.5f, 0.75f, 0.3333333f, 0.25f, 0.1666667f };
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto pid = [] (const char* s) { return ParameterID (s, 1); };

    auto F = [&] (const char* id, const String& name, float lo, float hi, float def, const String& unit,
                  int decimals = 1, float skew = 1.f)
    {
        NormalisableRange<float> r (lo, hi, 0.f, skew);
        p.push_back (std::make_unique<AudioParameterFloat> (
            pid (id), name, r, def,
            AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction (
                [decimals] (float v, int) { return String (v, decimals); })));
    };
    auto B = [&] (const char* id, const String& name, bool def)
    { p.push_back (std::make_unique<AudioParameterBool> (pid (id), name, def)); };
    auto C = [&] (const char* id, const String& name, const StringArray& items, int def)
    { p.push_back (std::make_unique<AudioParameterChoice> (pid (id), name, items, def)); };
    auto I = [&] (const char* id, const String& name, int lo, int hi, int def)
    { p.push_back (std::make_unique<AudioParameterInt> (pid (id), name, lo, hi, def)); };

    // --- Globales
    B (ID::power, "Encendido", true);
    B (ID::bypass, "Bypass", false);
    C (ID::mode, "Modo", Choices::modes(), 0);
    F (ID::mix_global, "Mix Global", 0.f, 100.f, 100.f, "%", 0);
    F (ID::in_gain, "Ganancia de entrada", -24.f, 24.f, 0.f, "dB", 1);
    F (ID::out_gain, "Ganancia de salida", -24.f, 12.f, 0.f, "dB", 1);

    // --- Afinar
    B (ID::tune_on, "Afinar activo", true);
    C (ID::tune_key, "Afinar Key", Choices::keys(), 0);
    C (ID::tune_scale, "Afinar Escala", Choices::scales(), 0);
    F (ID::tune_speed, "Retune Speed", 0.f, 400.f, 30.f, "ms", 0, 0.5f);
    F (ID::tune_amount, "Correction Amount", 0.f, 100.f, 75.f, "%", 0);
    F (ID::tune_human, "Humanize", 0.f, 100.f, 30.f, "%", 0);

    // --- Armonía
    B (ID::harm_on, "Armonía activa", false);
    C (ID::harm_interval, "Armonía Intervalo", Choices::intervals(), 0);
    I (ID::harm_voices, "Armonía Voces", 1, 4, 2);
    F (ID::harm_mix, "Armonía Mezcla", 0.f, 100.f, 35.f, "%", 0);
    F (ID::harm_pan, "Armonía Pan", 0.f, 100.f, 60.f, "%", 0);

    // --- Compresión
    B (ID::comp_on, "Compresión activa", true);
    F (ID::comp_thresh, "Threshold", -60.f, 0.f, -18.f, "dB", 1);
    F (ID::comp_ratio, "Ratio", 1.f, 20.f, 3.f, ":1", 1, 0.5f);
    F (ID::comp_attack, "Attack", 0.1f, 100.f, 15.f, "ms", 1, 0.4f);
    F (ID::comp_release, "Release", 10.f, 1000.f, 150.f, "ms", 0, 0.4f);
    F (ID::comp_knee, "Knee", 0.f, 24.f, 6.f, "dB", 1);
    F (ID::comp_makeup, "Makeup Gain", 0.f, 24.f, 3.f, "dB", 1);
    F (ID::comp_mix, "Compresión Mix", 0.f, 100.f, 100.f, "%", 0);

    // --- Calor
    B (ID::heat_on, "Calor activo", true);
    F (ID::heat_drive, "Drive", 0.f, 24.f, 4.f, "dB", 1);
    F (ID::heat_sat, "Saturation", 0.f, 100.f, 40.f, "%", 0);
    F (ID::heat_tone, "Tone", -100.f, 100.f, 0.f, "", 0);
    F (ID::heat_warm, "Warmth", 0.f, 100.f, 30.f, "%", 0);
    F (ID::heat_mix, "Calor Mix", 0.f, 100.f, 40.f, "%", 0);

    // --- Aire
    B (ID::air_on, "Aire activo", true);
    F (ID::air_bright, "Brillo", 0.f, 100.f, 50.f, "%", 0);
    F (ID::air_presence, "Presencia", 0.f, 100.f, 40.f, "%", 0);
    F (ID::air_freq, "Frecuencia", 4000.f, 16000.f, 10000.f, "Hz", 0, 0.6f);
    F (ID::air_intensity, "Intensidad", 0.f, 100.f, 40.f, "%", 0);
    F (ID::air_mix, "Aire Mix", 0.f, 100.f, 60.f, "%", 0);

    // --- Doblar
    B (ID::dbl_on, "Doblar activo", false);
    I (ID::dbl_voices, "Doblar Voces", 1, 4, 2);
    F (ID::dbl_detune, "Detune", 0.f, 50.f, 12.f, "ct", 0);
    F (ID::dbl_delay, "Delay", 5.f, 60.f, 22.f, "ms", 0);
    F (ID::dbl_stereo, "Estéreo", 0.f, 100.f, 80.f, "%", 0);
    F (ID::dbl_width, "Width", 0.f, 200.f, 100.f, "%", 0);
    F (ID::dbl_mix, "Doblar Mix", 0.f, 100.f, 30.f, "%", 0);

    // --- Eco
    B (ID::echo_on, "Eco activo", false);
    F (ID::echo_time, "Time", 20.f, 1500.f, 350.f, "ms", 0, 0.5f);
    B (ID::echo_sync, "Sync BPM", true);
    C (ID::echo_div, "División", Choices::divisions(), 4);
    F (ID::echo_fb, "Feedback", 0.f, 95.f, 30.f, "%", 0);
    F (ID::echo_lp, "Filtro LP", 500.f, 20000.f, 9000.f, "Hz", 0, 0.3f);
    F (ID::echo_hp, "Filtro HP", 20.f, 2000.f, 150.f, "Hz", 0, 0.4f);
    F (ID::echo_stereo, "Eco Stereo", 0.f, 100.f, 50.f, "%", 0);
    F (ID::echo_mix, "Eco Mix", 0.f, 100.f, 25.f, "%", 0);

    // --- Espacio
    B (ID::space_on, "Espacio activo", true);
    C (ID::space_type, "Tipo", Choices::spaces(), 1);
    F (ID::space_size, "Size", 0.f, 100.f, 50.f, "%", 0);
    F (ID::space_predelay, "Pre-Delay", 0.f, 200.f, 20.f, "ms", 0);
    F (ID::space_decay, "Decay", 0.f, 100.f, 50.f, "%", 0);
    F (ID::space_damp, "Damping", 0.f, 100.f, 50.f, "%", 0);
    F (ID::space_width, "Space Width", 0.f, 100.f, 100.f, "%", 0);
    F (ID::space_mix, "Espacio Mix", 0.f, 100.f, 20.f, "%", 0);

    return { p.begin(), p.end() };
}
} // namespace vrd
