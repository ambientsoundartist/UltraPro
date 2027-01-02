#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

class PresetManager {
public:
    static constexpr const char* kExtension = ".up94";

    PresetManager() {
        ensureFoldersExist();
        refresh();
    }

    static juce::File getLibraryRoot() {
        return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
            .getChildFile("UltraProteus Z-Plane");
    }

    static juce::File getPresetsDir() { return getLibraryRoot().getChildFile("Presets"); }
    static juce::File getSamplesDir() { return getLibraryRoot().getChildFile("Samples"); }

    static void ensureFoldersExist() {
        getPresetsDir().createDirectory();
        getSamplesDir().createDirectory();
    }

    void refresh() {
        ensureFoldersExist();
        presetFiles.clear();
        getPresetsDir().findChildFiles(presetFiles, juce::File::findFiles, false, juce::String("*") + kExtension);
        presetFiles.sort();
    }

    const juce::Array<juce::File>& getPresetFiles() const noexcept { return presetFiles; }

    juce::String getCurrentPresetName() const { return currentPresetName; }
    void setCurrentPresetName(const juce::String& n) { currentPresetName = n; }

    static juce::String sanitizeFileName(const juce::String& raw) {
        juce::String s = raw.trim();
        if (s.isEmpty()) s = "Untitled Preset";
        s = juce::File::createLegalFileName(s);
        if (s.isEmpty()) s = "Untitled Preset";
        return s;
    }

    bool savePreset(const juce::String& rawName,
                    juce::AudioProcessorValueTreeState& apvts,
                    const juce::String& priSamplePath,
                    const juce::String& secSamplePath,
                    bool copyWavsToLibrary,
                    int priExbPresetIdx = 0,
                    int secExbPresetIdx = 0,
                    bool priAutoRemap = false,
                    bool secAutoRemap = false,
                    juce::String& outStatus) {
        ensureFoldersExist();
        const juce::String cleanName = sanitizeFileName(rawName);
        const juce::File outFile = getPresetsDir().getChildFile(cleanName + kExtension);

        auto copyIfNeeded = [&](const juce::String& pathStr) -> juce::String {
            if (pathStr.isEmpty()) return {};
            juce::File src(pathStr);
            if (!src.existsAsFile()) return pathStr;
            // Never copy .exb or .sfz bank files without their companion SamplePool/Samples folders
            if (!copyWavsToLibrary || src.hasFileExtension(".exb") || src.hasFileExtension(".sfz"))
                return src.getFullPathName();

            juce::File dest = getSamplesDir().getChildFile(src.getFileName());
            if (src != dest) {
                src.copyFileTo(dest);
            }
            return dest.getFullPathName();
        };

        const juce::String savedPri = copyIfNeeded(priSamplePath);
        const juce::String savedSec = copyIfNeeded(secSamplePath);

        std::unique_ptr<juce::XmlElement> root(new juce::XmlElement("UltraProPreset"));
        root->setAttribute("version", "0.6.1");
        root->setAttribute("name", cleanName);
        root->setAttribute("priPath", savedPri);
        root->setAttribute("secPath", savedSec);
        root->setAttribute("priExbPresetIdx", priExbPresetIdx);
        root->setAttribute("secExbPresetIdx", secExbPresetIdx);
        root->setAttribute("priAutoRemap", priAutoRemap);
        root->setAttribute("secAutoRemap", secAutoRemap);

        auto state = apvts.copyState();
        if (auto stateXml = state.createXml())
            root->addChildElement(stateXml.release());

        if (!root->writeTo(outFile)) {
            outStatus = "Failed to write preset file.";
            return false;
        }

        currentPresetName = cleanName;
        refresh();
        outStatus = "Saved \"" + cleanName + "\"" + (copyWavsToLibrary ? " (WAVs copied)" : "");
        return true;
    }

    bool loadPreset(const juce::File& file,
                    juce::AudioProcessorValueTreeState& apvts,
                    juce::String& outPriPath,
                    juce::String& outSecPath,
                    juce::String& outStatus) {
        if (!file.existsAsFile()) {
            outStatus = "Preset file not found.";
            return false;
        }

        std::unique_ptr<juce::XmlElement> root(juce::parseXML(file));
        if (root == nullptr || !root->hasTagName("UltraProPreset")) {
            outStatus = "Invalid preset format.";
            return false;
        }

        if (auto* stateXml = root->getChildByName(apvts.state.getType().toString())) {
            apvts.replaceState(juce::ValueTree::fromXml(*stateXml));
        }

        outPriPath = root->getStringAttribute("priPath");
        outSecPath = root->getStringAttribute("secPath");
        currentPresetName = root->getStringAttribute("name", file.getFileNameWithoutExtension());
        outStatus = "Loaded \"" + currentPresetName + "\"";
        return true;
    }

    bool deletePreset(const juce::File& file, juce::String& outStatus) {
        if (!file.existsAsFile()) {
            outStatus = "Nothing to delete.";
            return false;
        }
        const juce::String name = file.getFileNameWithoutExtension();
        if (file.moveToTrash()) {
            if (currentPresetName == name) currentPresetName = {};
            refresh();
            outStatus = "Deleted \"" + name + "\"";
            return true;
        }
        outStatus = "Could not delete \"" + name + "\"";
        return false;
    }

private:
    juce::Array<juce::File> presetFiles;
    juce::String currentPresetName;
};
