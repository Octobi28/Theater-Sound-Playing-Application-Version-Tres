/*
  ==============================================================================

    Header.cpp
    Created: 19 Oct 2026 2:03:38pm
    Author:  Zachary Cross

  ==============================================================================
*/

#include <JuceHeader.h>
#include "Header.h"

//==============================================================================
Header::Header(std::function<void(juce::File)> call) : showChooserButton{"Shows"}, showChooserWindow{}, showChooser{call}, addSoundFilesButton{"Add Sounds"}, addMusicFilesButton{"Add Music"}, exportShowAsZipButton{"Export"}, curShow{}, fileChooser{nullptr}, zipChooser{new juce::FileChooser("Choose Export Location", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.zip")}, flags{juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems}, hijackedCallback{call}
{
    addAndMakeVisible(showChooserButton);
    showChooserButton.onClick = [this](){showChooserOnClick();};
    
    addAndMakeVisible(addSoundFilesButton);
    addSoundFilesButton.onClick = [this](){addSoundFilesButtonClick();};
    
    addAndMakeVisible(addMusicFilesButton);
    addMusicFilesButton.onClick = [this](){addMusicFilesButtonClick();};
    
    addAndMakeVisible(exportShowAsZipButton);
    exportShowAsZipButton.onClick = [this](){exportShowAsZipButtonClick();};
    
    showChooser.setBounds(0, 0, 480, 480);
    showChooser.setWantsKeyboardFocus(true);
    
    
    showChooserWindow.dialogTitle = "Choose Show";
    showChooserWindow.content.setNonOwned (&showChooser);
    showChooserWindow.componentToCentreAround = this;
    showChooserWindow.dialogBackgroundColour = getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId);
    showChooserWindow.escapeKeyTriggersCloseButton = true;
    showChooserWindow.useNativeTitleBar = true;
    showChooserWindow.resizable = true;
    
}

Header::~Header()
{
}

void Header::paint (juce::Graphics& g)
{
    //draw the basic background

    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));   // clear the background

    g.setColour (juce::Colours::grey);
    g.drawRoundedRectangle (getLocalBounds().toFloat(), 8.0f, 4.0f);
    
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (14.0f));
    juce::String txt = "No Show Loaded";
    if (!curShow.getFullPathName().isEmpty()){
        txt = curShow.getFileName();
    }
    g.drawText (txt, getLocalBounds(), juce::Justification::centred, true);
}

void Header::resized()
{
    auto area = getLocalBounds().reduced(10, 5);
    showChooserButton.setBounds(area.removeFromLeft(96));
    area.reduce(10,0);
    addSoundFilesButton.setBounds(area.removeFromLeft(96));
    area.reduce(10,0);
    addMusicFilesButton.setBounds(area.removeFromLeft(96));
    area.reduce(10,0);
    exportShowAsZipButton.setBounds(area.removeFromLeft(96));
}

void Header::showChooserOnClick(){
    showChooserWindow.content.setNonOwned(&showChooser);
    showChooserWindow.launchAsync();
    showChooser.refresh();
}

void Header::setDir(juce::File dir){
    showChooser.setDir(dir);
}

void Header::setShow(juce::File show){
    curShow = show;
}

void Header::setFormats(juce::String formats){
    fileChooser = std::make_unique<juce::FileChooser>("Select An Audio File", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), formats);
    
}

void Header::addMusicFilesButtonClick(){
    if (fileChooser != nullptr){
        fileChooser->launchAsync(flags, [this](const juce::FileChooser& fileChoice){
            auto files = fileChoice.getResults();
            for (juce::File f : files){
                f.copyFileTo(curShow.getChildFile("music").getChildFile(f.getFileName()));
            }
            hijackedCallback(curShow);
        });
    }
}

void Header::addSoundFilesButtonClick(){
    if (fileChooser != nullptr){
        fileChooser->launchAsync(flags, [this](const juce::FileChooser& fileChoice){
            auto files = fileChoice.getResults();
            for (juce::File f : files){
                f.copyFileTo(curShow.getChildFile("sounds").getChildFile(f.getFileName()));
            }
            
            hijackedCallback(curShow);
        });
    }
}

void Header::exportShowAsZipButtonClick(){
    zipChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fileChoice){
        auto file = fileChoice.getResult();
        juce::FileOutputStream stream {file};
        juce::ZipFile::Builder builder {};
        
        for (juce::File f : curShow.findChildFiles(juce::File::findFiles, true)){
            builder.addFile(f, 6, f.getRelativePathFrom(curShow.getParentDirectory()));
        }
        
        builder.writeToStream(stream, nullptr);
    });
}
