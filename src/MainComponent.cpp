#include "MainComponent.h"
#include <cmath>
#include <algorithm>
#include "UserSettings.h"

namespace {
    constexpr int kPad = 16;
    constexpr int kTopBarH = 44;
    constexpr int kBottomH = 92;

    inline float rms(const float* x, int n)
    {
        double s = 0.0;
        for (int i = 0; i < n; ++i) s += x[i] * x[i];
        return (float)std::sqrt(s / std::max(1, n));
    }

    juce::var bindingsToVar(const std::vector<NoteBinding>& v)
    {
        juce::Array<juce::var> arr;
        for (const auto& b : v)
        {
            auto* obj = new juce::DynamicObject();
            obj->setProperty("midi", b.midiNote);
            obj->setProperty("key", b.keyName);
            obj->setProperty("sus", b.sustain);
            arr.add(juce::var(obj));
        }
        return juce::var(arr);
    }

    std::vector<NoteBinding> varToBindings(const juce::var& v)
    {
        std::vector<NoteBinding> out;
        if (!v.isArray()) return out;
        for (auto& elem : *v.getArray())
        {
            if (auto* o = elem.getDynamicObject())
            {
                NoteBinding b;
                b.midiNote = int(o->getProperty("midi"));
                b.keyName = o->getProperty("key").toString();
                b.sustain = bool(o->getProperty("sus"));
                out.push_back(std::move(b));
            }
        }
        return out;
    }
}

BindingRow::BindingRow(std::function<void(BindingRow*)> onDeleteFn)
    : onDelete(std::move(onDeleteFn))
{
    addAndMakeVisible(noteEd);
    addAndMakeVisible(keyEd);
    addAndMakeVisible(sustain);
    addAndMakeVisible(delBtn);

    noteEd.setText("C#3");
    keyEd.setText("W");
    sustain.setButtonText("Sustain");
    delBtn.setButtonText("Delete");
    delBtn.onClick = [this] { if (onDelete) onDelete(this); };

    noteEd.setJustification(juce::Justification::centred);
    keyEd.setJustification(juce::Justification::centred);
}

void BindingRow::paint(juce::Graphics& g)
{
    g.setColour(juce::Colours::white.withAlpha(0.06f));
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 10.0f);
}

void BindingRow::resized()
{
    auto r = getLocalBounds().reduced(8);
    auto col = [&](int w) { auto x = r.removeFromLeft(w); r.removeFromLeft(8); return x; };
    noteEd.setBounds(col(140));
    keyEd.setBounds(col(100));
    sustain.setBounds(col(120));
    delBtn.setBounds(col(96));
}

std::optional<NoteBinding> BindingRow::toBinding() const
{
    auto noteTxt = noteEd.getText().trim();
    const int midi = KeyMapper::parseNoteName(noteTxt);
    if (midi < 0) return std::nullopt;

    auto keyTxt = keyEd.getText().trim();
    if (!KeyMapper::isValidKeyName(keyTxt)) return std::nullopt;

    NoteBinding b;
    b.midiNote = midi;
    b.keyName = keyTxt;
    b.sustain = sustain.getToggleState();
    return b;
}

void BindingRow::setFromBinding(const NoteBinding& b)
{
    noteEd.setText(KeyMapper::noteName(b.midiNote));
    keyEd.setText(b.keyName);
    sustain.setToggleState(b.sustain, juce::dontSendNotification);
}

BindingList::BindingList()
{
    addAndMakeVisible(viewport);
    viewport.setViewedComponent(&content, false);
    viewport.setScrollBarsShown(true, false);
}

BindingRow* BindingList::addRow()
{
    auto* row = rows.add(new BindingRow([this](BindingRow* r) { removeRow(r); }));
    content.addAndMakeVisible(row);
    resized();
    return row;
}

void BindingList::clear()
{
    rows.clear(true);
    resized();
}

std::vector<NoteBinding> BindingList::collectBindings() const
{
    std::vector<NoteBinding> out;
    for (auto* r : rows)
        if (auto b = r->toBinding()) out.push_back(*b);
    return out;
}

void BindingList::setBindings(const std::vector<NoteBinding>& v)
{
    clear();
    for (const auto& b : v)
    {
        auto* row = addRow();
        row->setFromBinding(b);
    }
}

void BindingList::resized()
{
    viewport.setBounds(getLocalBounds());
    auto w = viewport.getWidth();
    const int rowH = 36;
    const int padX = 8, padY = 8;
    int y = padY;
    for (auto* row : rows)
    {
        row->setBounds(padX, y, juce::jmax(50, w - padX * 2 - 16), rowH);
        y += rowH + padY;
    }
    content.setSize(w, juce::jmax(y + padY, viewport.getHeight()));
}

void BindingList::removeRow(BindingRow* row)
{
    rows.removeObject(row, true);
    resized();
}

BackgroundVisualizer::BackgroundVisualizer()
{
    setOpaque(true);
    lastMs = juce::Time::getMillisecondCounterHiRes();
    startTimerHz(75);
}

void BackgroundVisualizer::timerCallback()
{
    const double nowMs = juce::Time::getMillisecondCounterHiRes();
    float dt = (float)juce::jlimit(0.0, 0.050, (nowMs - lastMs) / 1000.0);
    lastMs = nowMs;

    const float targetL = level.load();
    const float targetF = freq.load();
    const float a = 1.0f - std::exp(-dt * 12.0f);
    drawLevel += (targetL - drawLevel) * a;
    drawFreq += (targetF - drawFreq) * a;

    const float speed = juce::jlimit(0.15f, 4.0f, (drawFreq > 0.0f ? drawFreq / 440.0f : 0.4f));
    phase += dt * juce::MathConstants<float>::twoPi * speed;
    repaint();
}

void BackgroundVisualizer::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    juce::Colour c1 = juce::Colour::fromRGB(12, 14, 20);
    juce::Colour c2 = juce::Colour::fromRGB(18, 22, 30);
    g.setGradientFill(juce::ColourGradient(c1, 0, 0, c2, 0, b.getHeight(), false));
    g.fillRect(b);

    g.setColour(juce::Colours::white.withAlpha(0.04f));
    for (float x = 0; x < b.getWidth(); x += 24.0f) g.drawVerticalLine((int)x, 0.0f, b.getHeight());
    for (float y = 0; y < b.getHeight(); y += 24.0f) g.drawHorizontalLine((int)y, 0.0f, b.getWidth());

    juce::Path wave;
    const float amp = juce::jmap(drawLevel, 0.0f, 1.0f, 8.0f, 84.0f);
    const float k = juce::jmap(drawFreq, 0.0f, 1600.0f, 1.25f, 9.0f);
    const float midY = b.getCentreY();

    wave.startNewSubPath(0.0f, midY);
    for (float x = 0.0f; x <= b.getWidth(); x += 3.0f)
    {
        float y = midY
            + std::sin((x * 0.010f) * k + phase) * amp * 0.55f
            + std::sin((x * 0.017f) * (k * 0.7f) - phase) * amp * 0.30f
            + std::sin((x * 0.025f) * (k * 1.4f) + phase) * amp * 0.10f;
        wave.lineTo(x, y);
    }

    g.setColour(juce::Colours::skyblue.withAlpha(0.18f));
    g.strokePath(wave, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(juce::Colours::skyblue.withAlpha(0.70f));
    g.strokePath(wave, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour(juce::Colours::white.withAlpha(0.22f));
    for (int i = 0; i < 6; ++i)
    {
        float rr = juce::jmap((float)i, 0.0f, 5.0f, 60.0f, 160.0f);
        float ang = phase * (0.25f + 0.08f * i);
        auto p = juce::Point<float>(b.getCentreX() + rr * std::cos(ang),
            b.getCentreY() + rr * std::sin(ang * 1.2f));
        g.fillEllipse(p.x - 3.0f, p.y - 3.0f, 6.0f, 6.0f);
    }
}

AppLookAndFeel::AppLookAndFeel()
{
    setColour(juce::Label::textColourId, juce::Colours::whitesmoke);
    setColour(juce::TextButton::buttonColourId, juce::Colour::fromRGB(35, 45, 60));
    setColour(juce::TextButton::buttonOnColourId, juce::Colour::fromRGB(60, 90, 120));
    setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    setColour(juce::ComboBox::backgroundColourId, juce::Colour::fromRGB(26, 32, 42));
    setColour(juce::ComboBox::textColourId, juce::Colours::white);
    setColour(juce::ComboBox::outlineColourId, juce::Colours::black);
    setColour(juce::TextEditor::backgroundColourId, juce::Colour::fromRGB(26, 32, 42));
    setColour(juce::TextEditor::textColourId, juce::Colours::white);
}

juce::Typeface::Ptr AppLookAndFeel::getTypefaceForFont(const juce::Font& f)
{
    auto name = juce::Font::getDefaultSansSerifFontName();
#if JUCE_WINDOWS
    juce::String preferred = "Segoe UI";
#elif JUCE_MAC
    juce::String preferred = "SF Pro Display";
#else
    juce::String preferred = "Inter";
#endif
    juce::Font g = f;
    g.setTypefaceName(preferred);
    return juce::Typeface::createSystemTypefaceFor(g);
}

class SettingsPanel : public juce::Component
{
public:
    SettingsPanel(MainComponent& owner, juce::AudioDeviceManager& dm,
        int blockSize, float hopPercent, float gate, float yinThr, float minHz, float maxHz, bool useMidi)
        : mc(owner), deviceManager(dm)
    {
        setOpaque(true);
        card.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(card);

        header.setText("Audio, Pitch, and Input", juce::dontSendNotification);
        header.setJustificationType(juce::Justification::centredLeft);
        header.setColour(juce::Label::textColourId, juce::Colours::white);
        header.setFont(juce::Font(18.0f, juce::Font::bold));
        addAndMakeVisible(header);

        deviceSelector.reset(new juce::AudioDeviceSelectorComponent(
            deviceManager, 1, 2, 0, 0, false, false, true, false));
        addAndMakeVisible(deviceSelector.get());

        addAndMakeVisible(useMidiToggle);
        useMidiToggle.setButtonText("Use MIDI input");
        useMidiToggle.setToggleState(useMidi, juce::dontSendNotification);
        useMidiToggle.onClick = [this] { midiDeviceBox.setEnabled(useMidiToggle.getToggleState()); commitNow(); };

        addAndMakeVisible(midiDeviceBox);
        midiDeviceBox.onChange = [this] { mc.openMidiByIndex(midiDeviceBox.getSelectedItemIndex()); commitNow(); };
        midiDeviceBox.clear(juce::dontSendNotification);
        auto devices = juce::MidiInput::getAvailableDevices();
        for (int i = 0; i < devices.size(); ++i) midiDeviceBox.addItem(devices[i].name, i + 1);
        midiDeviceBox.setEnabled(useMidi);

        addAndMakeVisible(blockBox);
        blockBox.addItem("512", 512);
        blockBox.addItem("1024", 1024);
        blockBox.addItem("2048", 2048);
        blockBox.addItem("4096", 4096);
        blockBox.setSelectedId(blockSize);

        auto setSlider = [&](juce::Slider& s, double min, double max, double init, double step)
            {
                s.setRange(min, max, step);
                s.setSliderStyle(juce::Slider::LinearHorizontal);
                s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 70, 20);
                s.setPopupDisplayEnabled(true, false, this);
                addAndMakeVisible(s);
                s.setValue(init, juce::dontSendNotification);
                s.setColour(juce::Slider::trackColourId, juce::Colour::fromRGB(80, 140, 200));
                s.setColour(juce::Slider::backgroundColourId, juce::Colour::fromRGB(28, 34, 44));
                s.setColour(juce::Slider::thumbColourId, juce::Colour::fromRGB(200, 220, 240));
                s.onValueChange = [this] { updateLatencyLabel(); commitNow(); };
            };

        setSlider(hopSlider, 10.0, 100.0, hopPercent, 1.0);
        setSlider(gateSlider, 0.0, 0.05, gate, 0.001);
        setSlider(yinThrSlider, 0.05, 0.25, yinThr, 0.005);
        setSlider(minHzSlider, 20.0, 1000.0, minHz, 1.0);
        setSlider(maxHzSlider, 200.0, 4000.0, maxHz, 1.0);

        makeLabel(blockLbl, "Block Size");
        makeLabel(hopLbl, "Hop Size (%)");
        makeLabel(gateLbl, "Noise Gate");
        makeLabel(yinLbl, "YIN Threshold");
        makeLabel(minLbl, "Min Hz");
        makeLabel(maxLbl, "Max Hz");
        makeLabel(midiLbl, "MIDI Device");

        addAndMakeVisible(latencyLbl);
        latencyLbl.setJustificationType(juce::Justification::centredLeft);
        latencyLbl.setColour(juce::Label::textColourId, juce::Colours::lightgrey);

        blockBox.onChange = [this] { updateLatencyLabel(); commitNow(); };
        hopSlider.onValueChange = [this] { updateLatencyLabel(); commitNow(); };
        gateSlider.onValueChange = [this] { updateLatencyLabel(); commitNow(); };
        yinThrSlider.onValueChange = [this] { updateLatencyLabel(); commitNow(); };
        minHzSlider.onValueChange = [this] { updateLatencyLabel(); commitNow(); };
        maxHzSlider.onValueChange = [this] { updateLatencyLabel(); commitNow(); };

        updateLatencyLabel();
    }

    ~SettingsPanel() override { commitNow(); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour::fromRGB(15, 18, 24));
        g.setColour(juce::Colours::white.withAlpha(0.05f));
        g.fillRoundedRectangle(card.getBounds().toFloat(), 12.0f);
        g.setColour(juce::Colours::white.withAlpha(0.12f));
        g.drawRoundedRectangle(card.getBounds().toFloat(), 12.0f, 1.0f);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(16);
        card.setBounds(r);
        auto inner = r.reduced(16);
        auto title = inner.removeFromTop(28);
        header.setBounds(title);
        inner.removeFromTop(8);

        const int dsH = juce::jlimit(260, juce::jmax(280, inner.getHeight() / 3), 360);
        deviceSelector->setBounds(inner.removeFromTop(dsH));
        inner.removeFromTop(10);

        useMidiToggle.setBounds(inner.removeFromTop(24));
        inner.removeFromTop(6);
        layoutRow(inner, midiLbl, midiDeviceBox);
        inner.removeFromTop(12);

        layoutRow(inner, blockLbl, blockBox);
        layoutRow(inner, hopLbl, hopSlider);
        layoutRow(inner, gateLbl, gateSlider);
        layoutRow(inner, yinLbl, yinThrSlider);
        layoutRow(inner, minLbl, minHzSlider);
        layoutRow(inner, maxLbl, maxHzSlider);

        inner.removeFromTop(10);
        latencyLbl.setBounds(inner.removeFromTop(24));
    }

private:
    MainComponent& mc;
    juce::AudioDeviceManager& deviceManager;
    std::unique_ptr<juce::AudioDeviceSelectorComponent> deviceSelector;

    juce::ToggleButton useMidiToggle;
    juce::ComboBox     midiDeviceBox;

    juce::ComboBox blockBox;
    juce::Slider   hopSlider, gateSlider, yinThrSlider, minHzSlider, maxHzSlider;

    juce::Label blockLbl, hopLbl, gateLbl, yinLbl, minLbl, maxLbl, midiLbl;
    juce::Label latencyLbl;
    juce::Component card;
    juce::Label header;

    void commitNow()
    {
        mc.applySettingsFromDialog(
            blockBox.getSelectedId(),
            (float)hopSlider.getValue(),
            (float)gateSlider.getValue(),
            (float)yinThrSlider.getValue(),
            (float)minHzSlider.getValue(),
            (float)maxHzSlider.getValue(),
            useMidiToggle.getToggleState());
    }

    void makeLabel(juce::Label& L, const juce::String& text)
    {
        L.setText(text, juce::dontSendNotification);
        L.setJustificationType(juce::Justification::centredLeft);
        L.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
        addAndMakeVisible(L);
    }

    void layoutRow(juce::Rectangle<int>& r, juce::Label& L, juce::Component& C)
    {
        auto row = r.removeFromTop(34);
        r.removeFromTop(6);
        const int labelW = 200;
        auto left = row.removeFromLeft(labelW);
        L.setBounds(left);
        C.setBounds(row);
    }

    void updateLatencyLabel()
    {
        auto* dev = deviceManager.getCurrentAudioDevice();
        if (!dev)
        {
            latencyLbl.setText("Latency: (no device)", juce::dontSendNotification);
            return;
        }
        const double sr = juce::jmax(1.0, dev->getCurrentSampleRate());
        const int devBuf = dev->getCurrentBufferSizeSamples();
        const int blk = blockBox.getSelectedId();
        const double hop = blk * (hopSlider.getValue() / 100.0);
        const double deviceMs = 1000.0 * devBuf / sr;
        const double hopMs = 1000.0 * hop / sr;
        const double total = deviceMs + hopMs;

        juce::String s;
        s << "Estimated latency ~ " << juce::String(total, 1) << " ms"
            << "   [Device " << devBuf << " smp @ " << juce::String(sr, 0)
            << " Hz, Hop " << juce::String(hop, 0) << " smp]";
        latencyLbl.setText(s, juce::dontSendNotification);
    }
};


MainComponent::MainComponent()
{
    juce::LookAndFeel::setDefaultLookAndFeel(&appLnf);

    addAndMakeVisible(background);
    addAndMakeVisible(fileBtn);
    addAndMakeVisible(settingsBtn);
    addAndMakeVisible(addBindingBtn);
    addAndMakeVisible(applyBindingsBtn);
    addAndMakeVisible(bindingList);
    addAndMakeVisible(freqLbl);
    addAndMakeVisible(noteLbl);

    fileBtn.onClick = [this]
        {
            juce::PopupMenu m;
            m.addItem(1, "Save bindings...");
            m.addItem(2, "Load bindings...");
            m.addSeparator();
            m.addItem(3, "Source (GitHub)");
            m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&fileBtn),
                [this](int result)
                {
                    if (result == 1)      launchSaveBindingsDialog();
                    else if (result == 2) launchLoadBindingsDialog();
                    else if (result == 3) juce::URL("https://github.com/cookie-rookie/pitchbind").launchInDefaultBrowser();
                });
        };

    settingsBtn.onClick = [this] { showSettingsDialog(); };
    addBindingBtn.onClick = [this] { bindingList.addRow(); };
    applyBindingsBtn.onClick = [this]
        {
            auto rows = bindingList.collectBindings();
            keyMapper.setBindings(rows);
        };

    if (auto xml = UserSettings::file().getXmlValue("audioDeviceState"))
        deviceManager.initialise(1, 0, xml.get(), true);
    else
        deviceManager.initialise(1, 0, nullptr, true);

    deviceManager.addAudioCallback(this);

    loadUserSettings();

    fifo.assign((size_t)blockSize, 0.0f);
    work.assign((size_t)blockSize, 0.0f);
    yin.prepare(sampleRate, blockSize, (int)minHz, (int)maxHz);
    yin.setThreshold(yinThreshold);

    setOpaque(true);
    startTimerHz(30);

    fileBtn.setSize(1, kTopBarH - 12);
    settingsBtn.setSize(1, kTopBarH - 12);
    addBindingBtn.setSize(1, kTopBarH - 12);
    applyBindingsBtn.setSize(1, kTopBarH - 12);
}

MainComponent::~MainComponent()
{
    if (midiInput) midiInput->stop();
    saveUserSettings();
    deviceManager.removeAudioCallback(this);
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
}

void MainComponent::loadUserSettings()
{
    auto s = UserSettings::load();
    blockSize = s.blockSize;
    hopPercent = (float)s.hopPct;
    gateLevel = (float)s.noiseGate;
    yinThreshold = (float)s.yinThresh;
    minHz = (float)s.minHz;
    maxHz = (float)s.maxHz;
    useMidi = s.useMidi;

    refreshMidiDevices();
    if (s.midiDevice.isNotEmpty())
        for (int i = 0; i < midiDevices.size(); ++i)
            if (midiDevices[i].name == s.midiDevice) { openMidiByIndex(i); break; }

    if (s.lastBindingsJson.isNotEmpty())
    {
        juce::var v = juce::JSON::fromString(s.lastBindingsJson);
        auto vec = varToBindings(v);
        if (!vec.empty())
        {
            bindingList.setBindings(vec);
            keyMapper.setBindings(vec);
        }
    }
}

void MainComponent::saveUserSettings() const
{
    const_cast<MainComponent*>(this)->saveBindingsIntoSettings();

    UserSettingsData s;
    s.blockSize = blockSize;
    s.hopPct = hopPercent;
    s.noiseGate = gateLevel;
    s.yinThresh = yinThreshold;
    s.minHz = minHz;
    s.maxHz = maxHz;
    s.useMidi = useMidi;
    s.midiDevice = (currentMidiIndex >= 0 && currentMidiIndex < midiDevices.size())
        ? midiDevices[currentMidiIndex].name : juce::String();
    s.lastBindingsJson = UserSettings::load().lastBindingsJson;
    UserSettings::save(s);

    if (auto xml = deviceManager.createStateXml())
    {
        UserSettings::file().setValue("audioDeviceState", xml.get());
        UserSettings::file().saveIfNeeded();
    }
}

void MainComponent::refreshMidiDevices()
{
    midiDevices = juce::MidiInput::getAvailableDevices();
}

void MainComponent::openMidiByIndex(int idx)
{
    if (idx < 0 || idx >= midiDevices.size()) return;
    if (midiInput) midiInput->stop();

    auto dev = midiDevices[(int)idx];
    midiInput = juce::MidiInput::openDevice(dev.identifier, this);
    if (midiInput && useMidi)
        midiInput->start();
    currentMidiIndex = idx;
}

void MainComponent::applySettingsFromDialog(int newBlockSize,
    float newHopPercent,
    float newGateLevel,
    float newYinThreshold,
    float newMinHz,
    float newMaxHz,
    bool  newUseMidi)
{
    blockSize = newBlockSize;
    hopPercent = newHopPercent;
    gateLevel = newGateLevel;
    yinThreshold = newYinThreshold;
    minHz = newMinHz;
    maxHz = newMaxHz;
    useMidi = newUseMidi;

    applyAudioPitchSettings();

    if (!useMidi && midiInput)
        midiInput->stop();
    else if (useMidi && midiInput)
        midiInput->start();

    saveUserSettings();
}

void MainComponent::applyAudioPitchSettings()
{
    yin.setThreshold(yinThreshold);
    yin.prepare(sampleRate, blockSize, (int)minHz, (int)maxHz);

    fifo.assign((size_t)blockSize, 0.0f);
    work.assign((size_t)blockSize, 0.0f);
    fifoWrite = 0;
    hopCount = 0;
}

void MainComponent::showSettingsDialog()
{
    if (auto* w = settingsWindow.getComponent())
    {
        w->toFront(true);
        return;
    }

    juce::DialogWindow::LaunchOptions o;
    auto* panel = new SettingsPanel(*this, deviceManager,
        blockSize, hopPercent, gateLevel,
        yinThreshold, minHz, maxHz, useMidi);
    panel->setOpaque(true);
    o.content.setOwned(panel);
    o.content->setSize(740, 820);

    o.dialogTitle = "Settings";
    o.dialogBackgroundColour = juce::Colours::black;
    o.useNativeTitleBar = false;
    o.escapeKeyTriggersCloseButton = true;
    o.resizable = true;
    o.componentToCentreAround = this;

    if (auto* w = o.launchAsync())
        settingsWindow = w;
}

void MainComponent::paint(juce::Graphics& g)
{
    juce::ignoreUnused(g);
}

void MainComponent::paintOverChildren(juce::Graphics& g)
{
    auto bottom = getLocalBounds().removeFromBottom(kBottomH).reduced(kPad);
    auto middle = getLocalBounds().reduced(kPad)
        .withTrimmedTop(kTopBarH + kPad)
        .withTrimmedBottom(kBottomH + kPad);

    g.setColour(juce::Colours::black.withAlpha(0.35f));
    g.fillRoundedRectangle(middle.toFloat(), 12.0f);
    g.fillRoundedRectangle(bottom.toFloat(), 10.0f);

    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.drawRoundedRectangle(middle.toFloat(), 12.0f, 1.0f);
    g.drawRoundedRectangle(bottom.toFloat(), 10.0f, 1.0f);
}

void MainComponent::resized()
{
    background.setBounds(getLocalBounds());

    auto r = getLocalBounds().reduced(kPad);
    auto top = r.removeFromTop(kTopBarH);

    juce::FlexBox fb;
    fb.flexDirection = juce::FlexBox::Direction::row;
    fb.justifyContent = juce::FlexBox::JustifyContent::flexStart;
    fb.alignItems = juce::FlexBox::AlignItems::center;

    fb.items.add(juce::FlexItem(fileBtn).withMinWidth(72).withMaxWidth(110).withHeight(kTopBarH - 12).withMargin({ 0,8,0,0 }));
    fb.items.add(juce::FlexItem(settingsBtn).withMinWidth(90).withMaxWidth(120).withHeight(kTopBarH - 12).withMargin({ 0,8,0,8 }));
    fb.items.add(juce::FlexItem(addBindingBtn).withMinWidth(120).withMaxWidth(150).withHeight(kTopBarH - 12).withMargin({ 0,8,0,0 }));
    fb.items.add(juce::FlexItem(applyBindingsBtn).withMinWidth(130).withMaxWidth(170).withHeight(kTopBarH - 12).withMargin({ 0,8,0,0 }));
    fb.performLayout(top.toFloat());

    r.removeFromTop(kPad);
    auto bottom = r.removeFromBottom(kBottomH);

    bindingList.setBounds(r.reduced(10));

    auto left = bottom.removeFromLeft(juce::jmax(360, getWidth() / 3));
    freqLbl.setBounds(left.removeFromBottom(26));
    noteLbl.setBounds(left.removeFromBottom(26));
}

void MainComponent::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
    if (device)
    {
        sampleRate = device->getCurrentSampleRate();
        applyAudioPitchSettings();
    }
}

void MainComponent::audioDeviceIOCallbackWithContext(const float* const* input, int numIn,
    float* const* output, int numOut,
    int numSamples,
    const juce::AudioIODeviceCallbackContext& ctx)
{
    juce::ignoreUnused(ctx);
    for (int ch = 0; ch < numOut; ++ch)
        if (output[ch]) juce::FloatVectorOperations::clear(output[ch], numSamples);

    if (useMidi) return;
    if (numIn <= 0 || input[0] == nullptr) return;

    const float* in = input[0];
    for (int i = 0; i < numSamples; ++i)
    {
        fifo[(size_t)fifoWrite] = in[i];
        fifoWrite = (fifoWrite + 1) % fifo.size();
    }

    hopCount += numSamples;
    const int hopSamples = std::max(1, (int)std::round(blockSize * (hopPercent / 100.0f)));
    if (hopCount < hopSamples) return;
    hopCount = 0;

    size_t start = fifoWrite;
    for (int i = 0; i < blockSize; ++i)
        work[(size_t)i] = fifo[(start + i) % fifo.size()];

    lastLevel = juce::jlimit(0.0f, 1.0f, rms(work.data(), blockSize) * 10.0f);
    background.setLevel(lastLevel);

    if (lastLevel < gateLevel)
    {
        keyMapper.onSilence();
        lastFreq = -1.0f;
        background.setFrequency(0.0f);
        return;
    }

    const float f = yin.estimate(work.data(), blockSize);
    if (f > 0.0f && f < 4000.0f)
    {
        lastFreq = f;
        background.setFrequency(f);
        const int midi = KeyMapper::midiFromFreq(f);
        handleNote(midi);
    }
    else
    {
        keyMapper.onSilence();
        background.setFrequency(0.0f);
        lastFreq = -1.0f;
    }
}

void MainComponent::handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& msg)
{
    if (!useMidi) return;
    if (msg.isNoteOn())
        handleNote(msg.getNoteNumber());
    else if (msg.isNoteOff())
        releaseIfNeeded();
}

void MainComponent::handleNote(int midiNote)
{
    keyMapper.onDetectedNote(midiNote);
}

void MainComponent::releaseIfNeeded()
{
    keyMapper.onSilence();
}

void MainComponent::timerCallback()
{
    if (useMidi)
    {
        freqLbl.setText("Freq: (MIDI mode)", juce::dontSendNotification);
        noteLbl.setText("Note: -", juce::dontSendNotification);
    }
    else
    {
        if (lastFreq > 0.0f)
        {
            freqLbl.setText("Freq: " + juce::String(lastFreq, 2) + " Hz", juce::dontSendNotification);
            noteLbl.setText("Note: " + KeyMapper::noteName(KeyMapper::midiFromFreq(lastFreq)),
                juce::dontSendNotification);
        }
        else
        {
            freqLbl.setText("Freq: - Hz", juce::dontSendNotification);
            noteLbl.setText("Note: -", juce::dontSendNotification);
        }
    }
    repaint();
}

void MainComponent::saveBindingsIntoSettings() const
{
    auto rows = bindingList.collectBindings();
    auto v = bindingsToVar(rows);
    auto json = juce::JSON::toString(v);
    auto s = UserSettings::load();
    s.lastBindingsJson = json;
    UserSettings::save(s);
}

void MainComponent::loadBindingsFromSettings()
{
    auto s = UserSettings::load();
    if (s.lastBindingsJson.isNotEmpty())
    {
        juce::var v = juce::JSON::fromString(s.lastBindingsJson);
        auto vec = varToBindings(v);
        if (!vec.empty())
        {
            bindingList.setBindings(vec);
            keyMapper.setBindings(vec);
        }
    }
}

void MainComponent::launchSaveBindingsDialog()
{
    auto rows = bindingList.collectBindings();

    fileChooser = std::make_unique<juce::FileChooser>(
        "Save key bindings as JSON...",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
        "*.json");

    auto flags = juce::FileBrowserComponent::saveMode
        | juce::FileBrowserComponent::canSelectFiles
        | juce::FileBrowserComponent::warnAboutOverwriting;

    jassert(juce::MessageManager::getInstance()->isThisTheMessageThread());

    fileChooser->launchAsync(flags, [this, rows](const juce::FileChooser& chooser)
        {
            auto f = chooser.getResult();
            fileChooser.reset();
            if (f == juce::File{}) return;

            juce::File out = f;
            if (out.getFileExtension().isEmpty())
                out = out.withFileExtension(".json");

            auto json = juce::JSON::toString(bindingsToVar(rows), true);
            out.replaceWithText(json);
        });
}

void MainComponent::launchLoadBindingsDialog()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Load key bindings JSON...",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
        "*.json");

    auto flags = juce::FileBrowserComponent::openMode
        | juce::FileBrowserComponent::canSelectFiles;

    jassert(juce::MessageManager::getInstance()->isThisTheMessageThread());

    fileChooser->launchAsync(flags, [this](const juce::FileChooser& chooser)
        {
            auto f = chooser.getResult();
            fileChooser.reset();
            if (f == juce::File{}) return;

            auto text = f.loadFileAsString();
            juce::var v = juce::JSON::fromString(text);
            auto vec = varToBindings(v);
            if (vec.empty()) return;

            bindingList.setBindings(vec);
            keyMapper.setBindings(vec);
            saveBindingsIntoSettings();
        });
}

void MainComponent::saveBindingsToFile(const std::vector<NoteBinding>& v)
{
    auto doc = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    auto out = doc.getChildFile("PitchBind-bindings.json");
    out.replaceWithText(juce::JSON::toString(bindingsToVar(v), true));
}

std::optional<std::vector<NoteBinding>> MainComponent::loadBindingsFromFile()
{
    auto doc = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    auto in = doc.getChildFile("PitchBind-bindings.json");
    if (!in.existsAsFile()) return std::nullopt;

    auto text = in.loadFileAsString();
    auto vec = varToBindings(juce::JSON::fromString(text));
    if (vec.empty()) return std::nullopt;
    return vec;
}
