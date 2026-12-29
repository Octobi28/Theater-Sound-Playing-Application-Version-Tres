/*
  ==============================================================================

    MusicList.h
    Created: 22 Oct 2026 2:22:01pm
    Author:  Zachary Cross

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Sounds.h"

//==============================================================================
/*
*/
class MusicList  : public juce::Component, public juce::AudioSource, public juce::ChangeListener
{
public:
    
    MusicList();
    ~MusicList() override;
    void setCallback(std::function<void(int)> cback);

    void paint (juce::Graphics&) override;
    void resized() override;
    void setWidth(int w);
    void makeList(std::vector<std::shared_ptr<Sound>>, juce::File);
    
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo &bufferToFill) override;
    void releaseResources () override;
    void volumeChanged(int);
    
    void ppButton(bool);
    void prevButton();
    void nextButton();
    
    void changeListenerCallback (juce::ChangeBroadcaster* source) override;
    
    void modSelected(int, bool);
    void modList(int caller, bool updown);
    std::shared_ptr<Sound> getSelectedSound();
    float getCurrentPeak(int);

    static int selected;
private:
    
    class Line : public juce::Component
    {
        public:
        Line(std::shared_ptr<Sound> m, int n, std::shared_ptr<juce::XmlElement>, std::function<void(int, bool)> updown, bool last, std::function<void(int, bool)> select);
        ~Line();

        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown(const juce::MouseEvent& event) override;
        std::shared_ptr<Sound> getSound();
        void calcButtons(std::function<void(int, bool)> func, bool);
        
        int num;
        private:
        std::shared_ptr<Sound> music;
        std::shared_ptr<juce::XmlElement> xml;
        juce::TextButton upButton;
        juce::TextButton downButton;
        std::function<void(int, bool)> selMod;
        
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Line)
    };
    
    
    
    std::vector<std::unique_ptr<MusicList::Line>> music;
    int width;
    juce::AudioFormatManager audioFormatManager;
    juce::MixerAudioSource mixer;
    std::function<void(int)> callback;
    juce::File curShow;
    std::shared_ptr<juce::XmlElement> xml;
    std::atomic<float> curPeak0;
    std::atomic<float> curPeak1;
    int volume;
    static bool playing;
    
    static const int rowHeight = 32;
    static const int fontSize = 14;
    static const int xPadding = 5;
    static const int yPadding = 0;

    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MusicList)
};
