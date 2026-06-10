#include "ModelManager.h"

ModelManager::ModelManager() {
    propsFile = std::make_unique<juce::PropertiesFile>(propsOptions());
    modelPath = propsFile->getValue("modelPath", "");
}

void ModelManager::setModelPath(const juce::String& path) {
    modelPath = path;
    propsFile->setValue("modelPath", path);
    propsFile->saveIfNeeded();
}

bool ModelManager::isModelValid() const {
    return modelPath.isNotEmpty() && juce::File(modelPath).existsAsFile();
}

juce::PropertiesFile::Options ModelManager::propsOptions() {
    juce::PropertiesFile::Options opts;
    opts.applicationName     = "waekyuci";
    opts.filenameSuffix      = ".settings";
    opts.osxLibrarySubFolder = "Application Support";
    return opts;
}
