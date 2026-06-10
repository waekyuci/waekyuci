#pragma once
#include <JuceHeader.h>

class ModelManager {
public:
    ModelManager();

    juce::String getModelPath() const { return modelPath; }
    void         setModelPath(const juce::String& path);
    bool         isModelValid() const;

private:
    std::unique_ptr<juce::PropertiesFile> propsFile;
    juce::String modelPath;

    static juce::PropertiesFile::Options propsOptions();
};
