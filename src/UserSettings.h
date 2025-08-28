#pragma once
#include <juce_core/juce_core.h>

struct UserSettingsData {
    int    blockSize = 2048;
    double hopPct = 50.0;
    double noiseGate = 0.008;
    double yinThresh = 0.10;
    double minHz = 50.0;
    double maxHz = 1200.0;
    bool   useMidi = false;
    juce::String midiDevice;
    juce::String lastBindingsJson;
};

class UserSettings {
public:
    static juce::PropertiesFile& file() {
        static std::unique_ptr<juce::PropertiesFile> pf([] {
            juce::PropertiesFile::Options o;
            o.applicationName = "PitchBind";
            o.filenameSuffix = "settings";
            o.folderName = "PitchBind";
            o.osxLibrarySubFolder = "Application Support";
            o.storageFormat = juce::PropertiesFile::storeAsXML;
            return new juce::PropertiesFile(o);
            }());
        return *pf;
    }

    static UserSettingsData load() {
        auto& pf = file();
        UserSettingsData s;
        s.blockSize = pf.getIntValue("blockSize", s.blockSize);
        s.hopPct = pf.getDoubleValue("hopPct", s.hopPct);
        s.noiseGate = pf.getDoubleValue("noiseGate", s.noiseGate);
        s.yinThresh = pf.getDoubleValue("yinThresh", s.yinThresh);
        s.minHz = pf.getDoubleValue("minHz", s.minHz);
        s.maxHz = pf.getDoubleValue("maxHz", s.maxHz);
        s.useMidi = pf.getBoolValue("useMidi", s.useMidi);
        s.midiDevice = pf.getValue("midiDevice", {});
        s.lastBindingsJson = pf.getValue("lastBindingsJson", {});
        return s;
    }

    static void save(const UserSettingsData& s) {
        auto& pf = file();
        pf.setValue("blockSize", s.blockSize);
        pf.setValue("hopPct", s.hopPct);
        pf.setValue("noiseGate", s.noiseGate);
        pf.setValue("yinThresh", s.yinThresh);
        pf.setValue("minHz", s.minHz);
        pf.setValue("maxHz", s.maxHz);
        pf.setValue("useMidi", s.useMidi);
        pf.setValue("midiDevice", s.midiDevice);
        pf.setValue("lastBindingsJson", s.lastBindingsJson);
        pf.saveIfNeeded();
    }
};
