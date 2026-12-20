#include "PresetManager.h"
#include "Parameters.h"

namespace vrd
{
namespace
{
    struct Item { const char* id; float v; };
    struct Factory { const char* name; std::vector<Item> items; };

    // Índices: tune_scale 0 Major/1 Minor/2 Chromatic; harm_interval 0 Tercera/1 Quinta/2 Octava;
    // mode 0 Vocal/1 Rap/2 Speech; space_type 0 Room/1 Hall/2 Plate;
    // echo_div 0 1/2, 1 1/4, 2 1/4D, 3 1/4T, 4 1/8, 5 1/8D, 6 1/8T, 7 1/16, 8 1/16T.
    // Lo que no se indica vuelve al valor por defecto del parámetro.
    const std::vector<Factory>& factory()
    {
        static const std::vector<Factory> f = {
            { "Dembow Dominicano", {
                { "mode", 0 }, { "tune_on", 1 }, { "tune_key", 9 }, { "tune_scale", 1 }, { "tune_speed", 8 }, { "tune_amount", 90 }, { "tune_human", 10 },
                { "harm_on", 1 }, { "harm_interval", 0 }, { "harm_voices", 1 }, { "harm_mix", 22 }, { "harm_pan", 50 },
                { "comp_on", 1 }, { "comp_thresh", -22 }, { "comp_ratio", 4 }, { "comp_attack", 8 }, { "comp_release", 90 }, { "comp_knee", 5 }, { "comp_makeup", 5 }, { "comp_mix", 100 },
                { "heat_on", 1 }, { "heat_drive", 8 }, { "heat_sat", 55 }, { "heat_tone", 10 }, { "heat_warm", 40 }, { "heat_mix", 50 },
                { "air_on", 1 }, { "air_bright", 60 }, { "air_presence", 55 }, { "air_freq", 11000 }, { "air_intensity", 40 }, { "air_mix", 45 },
                { "dbl_on", 1 }, { "dbl_voices", 2 }, { "dbl_detune", 14 }, { "dbl_delay", 20 }, { "dbl_stereo", 70 }, { "dbl_width", 110 }, { "dbl_mix", 32 },
                { "echo_on", 1 }, { "echo_sync", 1 }, { "echo_div", 4 }, { "echo_fb", 25 }, { "echo_lp", 7000 }, { "echo_hp", 200 }, { "echo_stereo", 60 }, { "echo_mix", 16 },
                { "space_on", 1 }, { "space_type", 2 }, { "space_size", 35 }, { "space_predelay", 15 }, { "space_decay", 35 }, { "space_damp", 45 }, { "space_width", 100 }, { "space_mix", 14 } } },

            { "Reggaetón Moderno", {
                { "mode", 0 }, { "tune_on", 1 }, { "tune_key", 0 }, { "tune_scale", 1 }, { "tune_speed", 0 }, { "tune_amount", 100 }, { "tune_human", 0 },
                { "harm_on", 1 }, { "harm_interval", 2 }, { "harm_voices", 1 }, { "harm_mix", 18 }, { "harm_pan", 40 },
                { "comp_on", 1 }, { "comp_thresh", -20 }, { "comp_ratio", 4 }, { "comp_attack", 6 }, { "comp_release", 100 }, { "comp_knee", 6 }, { "comp_makeup", 5 },
                { "heat_on", 1 }, { "heat_drive", 6 }, { "heat_sat", 45 }, { "heat_warm", 30 }, { "heat_mix", 40 },
                { "air_on", 1 }, { "air_bright", 70 }, { "air_presence", 50 }, { "air_freq", 12000 }, { "air_intensity", 50 }, { "air_mix", 50 },
                { "dbl_on", 1 }, { "dbl_voices", 3 }, { "dbl_detune", 12 }, { "dbl_delay", 18 }, { "dbl_stereo", 80 }, { "dbl_width", 120 }, { "dbl_mix", 30 },
                { "echo_on", 1 }, { "echo_sync", 1 }, { "echo_div", 2 }, { "echo_fb", 30 }, { "echo_mix", 18 },
                { "space_on", 1 }, { "space_type", 2 }, { "space_size", 45 }, { "space_decay", 40 }, { "space_mix", 16 } } },

            { "Bachata Vocal", {
                { "mode", 0 }, { "tune_on", 1 }, { "tune_key", 0 }, { "tune_scale", 0 }, { "tune_speed", 70 }, { "tune_amount", 60 }, { "tune_human", 55 },
                { "harm_on", 0 },
                { "comp_on", 1 }, { "comp_thresh", -16 }, { "comp_ratio", 3 }, { "comp_attack", 20 }, { "comp_release", 200 }, { "comp_knee", 8 }, { "comp_makeup", 3 },
                { "heat_on", 1 }, { "heat_drive", 3 }, { "heat_sat", 35 }, { "heat_warm", 55 }, { "heat_mix", 35 },
                { "air_on", 1 }, { "air_bright", 35 }, { "air_presence", 35 }, { "air_mix", 50 },
                { "dbl_on", 1 }, { "dbl_voices", 2 }, { "dbl_detune", 8 }, { "dbl_delay", 24 }, { "dbl_mix", 20 },
                { "echo_on", 0 },
                { "space_on", 1 }, { "space_type", 1 }, { "space_size", 50 }, { "space_decay", 45 }, { "space_mix", 22 } } },

            { "Rap Profesional", {
                { "mode", 1 }, { "tune_on", 0 }, { "harm_on", 0 },
                { "comp_on", 1 }, { "comp_thresh", -24 }, { "comp_ratio", 5 }, { "comp_attack", 5 }, { "comp_release", 80 }, { "comp_knee", 4 }, { "comp_makeup", 6 },
                { "heat_on", 1 }, { "heat_drive", 6 }, { "heat_sat", 45 }, { "heat_warm", 25 }, { "heat_mix", 40 },
                { "air_on", 1 }, { "air_bright", 50 }, { "air_presence", 60 }, { "air_intensity", 40 }, { "air_mix", 55 },
                { "dbl_on", 1 }, { "dbl_voices", 2 }, { "dbl_detune", 8 }, { "dbl_delay", 14 }, { "dbl_stereo", 60 }, { "dbl_mix", 22 },
                { "echo_on", 1 }, { "echo_sync", 1 }, { "echo_div", 4 }, { "echo_fb", 15 }, { "echo_mix", 12 },
                { "space_on", 1 }, { "space_type", 0 }, { "space_size", 25 }, { "space_decay", 25 }, { "space_mix", 10 } } },

            { "Trap Vocal", {
                { "mode", 0 }, { "tune_on", 1 }, { "tune_key", 0 }, { "tune_scale", 1 }, { "tune_speed", 0 }, { "tune_amount", 100 }, { "tune_human", 0 },
                { "harm_on", 1 }, { "harm_interval", 1 }, { "harm_voices", 2 }, { "harm_mix", 25 }, { "harm_pan", 80 },
                { "comp_on", 1 }, { "comp_thresh", -20 }, { "comp_ratio", 4 }, { "comp_attack", 8 }, { "comp_release", 110 }, { "comp_makeup", 5 },
                { "heat_on", 1 }, { "heat_drive", 10 }, { "heat_sat", 55 }, { "heat_tone", -10 }, { "heat_warm", 35 }, { "heat_mix", 45 },
                { "air_on", 1 }, { "air_bright", 65 }, { "air_presence", 45 }, { "air_freq", 12000 }, { "air_mix", 50 },
                { "dbl_on", 1 }, { "dbl_voices", 2 }, { "dbl_detune", 10 }, { "dbl_delay", 20 }, { "dbl_mix", 26 },
                { "echo_on", 1 }, { "echo_sync", 1 }, { "echo_div", 4 }, { "echo_fb", 40 }, { "echo_lp", 6000 }, { "echo_stereo", 80 }, { "echo_mix", 28 },
                { "space_on", 1 }, { "space_type", 2 }, { "space_size", 60 }, { "space_decay", 60 }, { "space_mix", 22 } } },

            { "Voz Brillante", {
                { "mode", 0 }, { "tune_on", 1 }, { "tune_speed", 60 }, { "tune_amount", 50 }, { "tune_human", 50 },
                { "harm_on", 0 },
                { "comp_on", 1 }, { "comp_thresh", -18 }, { "comp_ratio", 3 }, { "comp_makeup", 4 },
                { "heat_on", 1 }, { "heat_drive", 3 }, { "heat_sat", 30 }, { "heat_tone", 35 }, { "heat_warm", 15 }, { "heat_mix", 30 },
                { "air_on", 1 }, { "air_bright", 85 }, { "air_presence", 70 }, { "air_freq", 11000 }, { "air_intensity", 60 }, { "air_mix", 70 },
                { "dbl_on", 0 }, { "echo_on", 0 },
                { "space_on", 1 }, { "space_type", 2 }, { "space_size", 40 }, { "space_decay", 40 }, { "space_mix", 18 } } },

            { "Voz Cálida", {
                { "mode", 0 }, { "tune_on", 1 }, { "tune_speed", 90 }, { "tune_amount", 45 }, { "tune_human", 60 },
                { "harm_on", 0 },
                { "comp_on", 1 }, { "comp_thresh", -16 }, { "comp_ratio", 3 }, { "comp_attack", 18 }, { "comp_release", 180 }, { "comp_makeup", 3 },
                { "heat_on", 1 }, { "heat_drive", 6 }, { "heat_sat", 55 }, { "heat_tone", -25 }, { "heat_warm", 80 }, { "heat_mix", 55 },
                { "air_on", 1 }, { "air_bright", 20 }, { "air_presence", 25 }, { "air_intensity", 15 }, { "air_mix", 35 },
                { "dbl_on", 0 }, { "echo_on", 0 },
                { "space_on", 1 }, { "space_type", 1 }, { "space_size", 45 }, { "space_decay", 40 }, { "space_mix", 16 } } },

            { "Voz Natural", {
                { "mode", 0 }, { "tune_on", 1 }, { "tune_speed", 120 }, { "tune_amount", 40 }, { "tune_human", 70 },
                { "harm_on", 0 },
                { "comp_on", 1 }, { "comp_thresh", -14 }, { "comp_ratio", 2.5f }, { "comp_attack", 20 }, { "comp_release", 160 }, { "comp_knee", 10 }, { "comp_makeup", 2 },
                { "heat_on", 1 }, { "heat_drive", 2 }, { "heat_sat", 20 }, { "heat_warm", 25 }, { "heat_mix", 25 },
                { "air_on", 1 }, { "air_bright", 30 }, { "air_presence", 25 }, { "air_intensity", 20 }, { "air_mix", 40 },
                { "dbl_on", 0 }, { "echo_on", 0 },
                { "space_on", 1 }, { "space_type", 0 }, { "space_size", 30 }, { "space_decay", 30 }, { "space_mix", 8 } } },

            { "Vocal Estéreo", {
                { "mode", 0 }, { "tune_on", 1 }, { "tune_speed", 50 }, { "tune_amount", 65 }, { "tune_human", 40 },
                { "harm_on", 1 }, { "harm_interval", 0 }, { "harm_voices", 2 }, { "harm_mix", 22 }, { "harm_pan", 100 },
                { "comp_on", 1 }, { "comp_thresh", -18 }, { "comp_ratio", 3 }, { "comp_makeup", 3 },
                { "heat_on", 1 }, { "heat_drive", 4 }, { "heat_sat", 35 }, { "heat_mix", 35 },
                { "air_on", 1 }, { "air_bright", 55 }, { "air_presence", 40 }, { "air_mix", 55 },
                { "dbl_on", 1 }, { "dbl_voices", 4 }, { "dbl_detune", 18 }, { "dbl_delay", 28 }, { "dbl_stereo", 100 }, { "dbl_width", 160 }, { "dbl_mix", 45 },
                { "echo_on", 0 },
                { "space_on", 1 }, { "space_type", 1 }, { "space_size", 55 }, { "space_decay", 50 }, { "space_width", 100 }, { "space_mix", 20 } } },

            { "Voz Potente", {
                { "mode", 0 }, { "tune_on", 1 }, { "tune_speed", 35 }, { "tune_amount", 60 }, { "tune_human", 30 },
                { "harm_on", 0 },
                { "comp_on", 1 }, { "comp_thresh", -26 }, { "comp_ratio", 6 }, { "comp_attack", 6 }, { "comp_release", 100 }, { "comp_knee", 4 }, { "comp_makeup", 8 },
                { "heat_on", 1 }, { "heat_drive", 9 }, { "heat_sat", 60 }, { "heat_warm", 45 }, { "heat_mix", 55 },
                { "air_on", 1 }, { "air_bright", 45 }, { "air_presence", 70 }, { "air_intensity", 40 }, { "air_mix", 55 },
                { "dbl_on", 1 }, { "dbl_voices", 2 }, { "dbl_detune", 10 }, { "dbl_delay", 18 }, { "dbl_mix", 22 },
                { "echo_on", 0 },
                { "space_on", 1 }, { "space_type", 2 }, { "space_size", 40 }, { "space_decay", 35 }, { "space_mix", 14 } } },

            { "Vocal Suave", {
                { "mode", 0 }, { "tune_on", 1 }, { "tune_speed", 150 }, { "tune_amount", 45 }, { "tune_human", 65 },
                { "harm_on", 0 },
                { "comp_on", 1 }, { "comp_thresh", -14 }, { "comp_ratio", 2 }, { "comp_attack", 25 }, { "comp_release", 250 }, { "comp_knee", 12 }, { "comp_makeup", 2 },
                { "heat_on", 1 }, { "heat_drive", 3 }, { "heat_sat", 30 }, { "heat_tone", -15 }, { "heat_warm", 50 }, { "heat_mix", 35 },
                { "air_on", 1 }, { "air_bright", 40 }, { "air_presence", 20 }, { "air_intensity", 25 }, { "air_mix", 45 },
                { "dbl_on", 1 }, { "dbl_voices", 2 }, { "dbl_detune", 6 }, { "dbl_delay", 26 }, { "dbl_mix", 15 },
                { "echo_on", 0 },
                { "space_on", 1 }, { "space_type", 1 }, { "space_size", 60 }, { "space_decay", 55 }, { "space_damp", 55 }, { "space_mix", 28 } } },

            { "Vocal Presente", {
                { "mode", 0 }, { "tune_on", 1 }, { "tune_speed", 45 }, { "tune_amount", 70 }, { "tune_human", 35 },
                { "harm_on", 0 },
                { "comp_on", 1 }, { "comp_thresh", -20 }, { "comp_ratio", 4 }, { "comp_attack", 10 }, { "comp_release", 120 }, { "comp_makeup", 5 },
                { "heat_on", 1 }, { "heat_drive", 5 }, { "heat_sat", 40 }, { "heat_tone", 15 }, { "heat_mix", 40 },
                { "air_on", 1 }, { "air_bright", 50 }, { "air_presence", 85 }, { "air_freq", 8000 }, { "air_intensity", 45 }, { "air_mix", 60 },
                { "dbl_on", 0 }, { "echo_on", 0 },
                { "space_on", 1 }, { "space_type", 0 }, { "space_size", 30 }, { "space_decay", 25 }, { "space_mix", 10 } } },
        };
        return f;
    }
} // namespace

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state) : apvts (state) {}

juce::File PresetManager::getUserFolder() const
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("Flakito Gil Prod").getChildFile ("VOCALS RD").getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

juce::Array<juce::File> PresetManager::userFiles()
{
    juce::Array<juce::File> files;
    for (const auto& e : juce::RangedDirectoryIterator (getUserFolder(), false, juce::String ("*") + fileExtension, juce::File::findFiles))
        files.add (e.getFile());
    files.sort();
    return files;
}

int PresetManager::getNumFactory() const { return (int) factory().size(); }

juce::StringArray PresetManager::getNames()
{
    juce::StringArray names;
    for (const auto& f : factory()) names.add (f.name);
    for (const auto& f : userFiles()) names.add (f.getFileNameWithoutExtension());
    return names;
}

int PresetManager::getCurrentIndex()
{
    return getNames().indexOf (currentName);
}

bool PresetManager::isExcluded (const juce::String& id)
{
    return id == ID::power || id == ID::bypass;
}

void PresetManager::setReal (const juce::String& id, float value)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        p->endChangeGesture();
    }
    else
        jassertfalse; // id de preset inexistente
}

void PresetManager::resetToDefaults()
{
    for (auto* ap : apvts.processor.getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (ap))
        {
            const auto id = p->getParameterID();
            if (isExcluded (id) || id == ID::in_gain || id == ID::out_gain) continue;
            p->setValueNotifyingHost (p->getDefaultValue());
        }
}

void PresetManager::loadByIndex (int index)
{
    const auto& fac = factory();
    if (index >= 0 && index < (int) fac.size())
    {
        resetToDefaults();
        for (const auto& it : fac[(size_t) index].items) setReal (it.id, it.v);
        currentName = fac[(size_t) index].name;
        return;
    }
    auto files = userFiles();
    const int u = index - (int) fac.size();
    if (u >= 0 && u < files.size()) loadFile (files[u]);
}

void PresetManager::next()
{
    const int n = getNames().size();
    if (n > 0) loadByIndex ((juce::jmax (0, getCurrentIndex()) + 1) % n);
}

void PresetManager::prev()
{
    const int n = getNames().size();
    if (n > 0) loadByIndex ((juce::jmax (0, getCurrentIndex()) + n - 1) % n);
}

bool PresetManager::saveUser (const juce::String& rawName)
{
    auto name = juce::File::createLegalFileName (rawName.trim());
    if (name.isEmpty()) return false;

    auto xml = std::make_unique<juce::XmlElement> ("VRDPreset");
    xml->setAttribute ("name", name);
    xml->setAttribute ("version", 1);
    for (auto* ap : apvts.processor.getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (ap))
        {
            const auto id = p->getParameterID();
            if (isExcluded (id)) continue;
            auto* e = xml->createNewChildElement ("PARAM");
            e->setAttribute ("id", id);
            e->setAttribute ("value", (double) p->convertFrom0to1 (p->getValue()));
        }

    const auto file = getUserFolder().getChildFile (name + fileExtension);
    if (! xml->writeTo (file)) return false;
    currentName = name;
    return true;
}

bool PresetManager::loadFile (const juce::File& file)
{
    auto xml = juce::parseXML (file);
    if (xml == nullptr || ! xml->hasTagName ("VRDPreset")) return false;

    for (auto* e : xml->getChildWithTagNameIterator ("PARAM"))
    {
        const auto id = e->getStringAttribute ("id");
        if (id.isEmpty() || isExcluded (id)) continue;
        if (apvts.getParameter (id) != nullptr) setReal (id, (float) e->getDoubleAttribute ("value"));
    }
    currentName = file.getFileNameWithoutExtension();
    return true;
}
} // namespace vrd
