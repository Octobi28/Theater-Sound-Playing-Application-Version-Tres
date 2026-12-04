/*
  ==============================================================================

    Header.h
    Created: 19 Oct 2026 2:03:38pm
    Author:  Zachary Cross

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "ShowChooser.h"

//==============================================================================
/*
*/
class Header  : public juce::Component
{
public:
    Header(std::function<void(juce::File)>);
    ~Header() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    
    void showChooserOnClick();
    void addSoundFilesButtonClick();
    void addMusicFilesButtonClick();
    void exportShowAsZipButtonClick();
    
    void setDir(juce::File);
    void setShow(juce::File);
    void setFormats(juce::String);

private:
    juce::TextButton showChooserButton;
    juce::DialogWindow::LaunchOptions showChooserWindow;
    ShowChooser showChooser;
    
    juce::TextButton addSoundFilesButton;
    juce::TextButton addMusicFilesButton;
    juce::TextButton exportShowAsZipButton;
    
    juce::File curShow;
    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<juce::FileChooser> zipChooser;
    int flags;
    std::function<void(juce::File)> hijackedCallback;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Header)
};
