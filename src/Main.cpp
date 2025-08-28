#include <juce_gui_extra/juce_gui_extra.h>
#include "MainComponent.h"

class App : public juce::JUCEApplication

{
public:
    const juce::String getApplicationName() override { return "PitchBind"; }
    const juce::String getApplicationVersion() override { return "0.1"; }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise(const juce::String&) override
    {
        mainWindow = std::make_unique<MainWindow>(getApplicationName());
    }
    void shutdown() override { mainWindow.reset(); }
    void systemRequestedQuit() override { quit(); }

    class MainWindow : public juce::DocumentWindow
    {
    public:
        explicit MainWindow(juce::String name)
            : juce::DocumentWindow(name,
                juce::Desktop::getInstance().getDefaultLookAndFeel()
                .findColour(juce::ResizableWindow::backgroundColourId),
                juce::DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar(false);
            auto exeDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
            juce::File iconFile = exeDir.getChildFile("assets/icon.png");
            if (!iconFile.existsAsFile())
                iconFile = exeDir.getParentDirectory().getChildFile("assets/icon.png");
            if (iconFile.existsAsFile())
            {
                juce::Image img = juce::ImageFileFormat::loadFrom(iconFile);
                if (img.isValid())
                    setIcon(img);
            }
            setContentOwned(new MainComponent(), true);
            centreWithSize(1100, 700);
            setResizable(true, true);
            setVisible(true);
        }

        void closeButtonPressed() override
        {
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
        }
    };

private:
    std::unique_ptr<MainWindow> mainWindow;
};

START_JUCE_APPLICATION(App)
