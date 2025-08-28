#pragma once
#include <optional>
#include <atomic>

#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_dsp/juce_dsp.h>

#include "PitchDetector.h"
#include "KeyMapper.h"

class BindingRow : public juce::Component
{
public:
    explicit BindingRow(std::function<void(BindingRow*)> onDeleteFn);
    void paint(juce::Graphics& g) override;
    void resized() override;
    std::optional<NoteBinding> toBinding() const;
    void setFromBinding(const NoteBinding& b);

private:
    std::function<void(BindingRow*)> onDelete;
    juce::TextEditor   noteEd, keyEd;
    juce::ToggleButton sustain;
    juce::TextButton   delBtn{ "Delete" };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BindingRow)
};


class BindingList : public juce::Component
{
public:
    BindingList();
    BindingRow* addRow();
    void clear();
    std::vector<NoteBinding> collectBindings() const;
    void setBindings(const std::vector<NoteBinding>& v);
    void resized() override;

private:
    void removeRow(BindingRow* row);
    juce::Viewport               viewport;
    juce::Component              content;
    juce::OwnedArray<BindingRow> rows;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BindingList)
};


class BackgroundVisualizer : public juce::Component, private juce::Timer
{
public:
    BackgroundVisualizer();
    void setLevel(float newLevel) { level.store(juce::jlimit(0.0f, 1.0f, newLevel)); }
    void setFrequency(float newFreq) { freq.store(juce::jmax(0.0f, newFreq)); }
    void paint(juce::Graphics& g) override;

private:
    void timerCallback() override;
    std::atomic<float> level{ 0.0f };
    std::atomic<float> freq{ 0.0f };
    float  drawLevel = 0.0f;
    float  drawFreq = 0.0f;
    double lastMs = 0.0;
    float  phase = 0.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BackgroundVisualizer)
};


class AppLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AppLookAndFeel();
    juce::Typeface::Ptr getTypefaceForFont(const juce::Font& f) override;
};

class MainComponent : public juce::Component,
    private juce::AudioIODeviceCallback,
    private juce::MidiInputCallback,
    private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void resized() override;

    void applySettingsFromDialog(int newBlockSize,
        float newHopPercent,
        float newGateLevel,
        float newYinThreshold,
        float newMinHz,
        float newMaxHz,
        bool  newUseMidi);

    void openMidiByIndex(int idx);
    void refreshMidiDevices();


    void launchLoadBindingsDialog();
    void launchSaveBindingsDialog();

private:

    BackgroundVisualizer background;
    AppLookAndFeel appLnf;

    juce::TextButton fileBtn{ "File" };
    juce::TextButton settingsBtn{ "Settings" };
    juce::TextButton addBindingBtn{ "Add Binding" };
    juce::TextButton applyBindingsBtn{ "Apply Bindings" };


    BindingList      bindingList;
    juce::Label      freqLbl{ {}, "Freq: - Hz" };
    juce::Label      noteLbl{ {}, "Note: -" };

   
    juce::AudioDeviceManager deviceManager;
    juce::Component::SafePointer<juce::DialogWindow> settingsWindow;


    juce::Array<juce::MidiDeviceInfo>   midiDevices;
    std::unique_ptr<juce::MidiInput>    midiInput;
    int currentMidiIndex = -1;


    int   blockSize = 2048;
    float hopPercent = 50.0f;
    float gateLevel = 0.008f;
    float yinThreshold = 0.10f;
    float minHz = 50.0f;
    float maxHz = 1200.0f;
    bool  useMidi = false;

    PitchDetectorYIN yin;
    double sampleRate = 48000.0;

    std::vector<float> fifo, work;
    size_t fifoWrite = 0;
    int    hopCount = 0;
    float  lastFreq = -1.0f;
    float  lastLevel = 0.0f;


    std::unique_ptr<juce::FileChooser> fileChooser;

    KeyMapper        keyMapper;

    void showSettingsDialog();
    void applyAudioPitchSettings();
    void handleNote(int midiNote);
    void releaseIfNeeded();

    void loadUserSettings();
    void saveUserSettings() const;

    void saveBindingsIntoSettings() const;
    void loadBindingsFromSettings();

    void saveBindingsToFile(const std::vector<NoteBinding>& v);

    std::optional<std::vector<NoteBinding>> loadBindingsFromFile();


    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceIOCallbackWithContext(const float* const* input, int numIn,
        float* const* output, int numOut,
        int numSamples,
        const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceStopped() override {}
    void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& msg) override;
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
