#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace vrd
{
// Presets de fábrica (valores reales de cada parámetro) + presets de usuario
// guardados como archivos .vrdpreset en la carpeta de datos de la aplicación.
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& state);

    static constexpr const char* fileExtension = ".vrdpreset";

    juce::StringArray getNames();
    int getNumFactory() const;
    int getCurrentIndex();
    juce::String getCurrentName() const { return currentName; }
    void setCurrentName (const juce::String& n) { currentName = n; }

    void loadByIndex (int index);
    void next();
    void prev();
    bool saveUser (const juce::String& name);
    bool loadFile (const juce::File& file);
    juce::File getUserFolder() const;

private:
    juce::Array<juce::File> userFiles();
    void resetToDefaults();
    void setReal (const juce::String& id, float value);
    static bool isExcluded (const juce::String& id);

    juce::AudioProcessorValueTreeState& apvts;
    juce::String currentName { "Voz Natural" };
};
}
