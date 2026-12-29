/*
  ==============================================================================

    SoundGridItem.h
    Created: 26 Oct 2026 11:26:07am
    Author:  Zachary Cross

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Sounds.h"

//==============================================================================
/*
*/
class SoundGrid  : public juce::Component, public juce::ChangeListener, public juce::AudioSource
{
public:
    SoundGrid();
    ~SoundGrid() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void setWidth(int w);
    void makeList(std::vector<std::shared_ptr<Sound>>, juce::File);
    void calcGrid();
    void changeListenerCallback (juce::ChangeBroadcaster* source) override;
    
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo &bufferToFill) override;
    void releaseResources () override;
    void volChange(int);
    float getCurrentPeak(int);
    
    struct SoundGridItem : public juce::Component
    {
        class SoundAudioVisualizer : public juce::Component, public juce::Timer
        {
            public:
            SoundAudioVisualizer(std::shared_ptr<Sound>);
            
            void paint(juce::Graphics&) override;
            void resized () override;
            void timerCallback() override;
            void start();
            
            double startPos;
            private:
            std::shared_ptr<Sound> sound;
            
            
            
            JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SoundAudioVisualizer)
        };
        
        
            SoundGridItem(std::shared_ptr<Sound>, juce::File);
            ~SoundGridItem() override;

            void paint (juce::Graphics&) override;
            void resized() override;
            std::shared_ptr<Sound> getSound();
            
        void ppClick();
        void swapPP();
        void stopClick();
        void loopClick();
        void volumeUpdate();
        void startPosUpdate();
        
        double startPos;
        std::shared_ptr<Sound> sound;
        juce::File curShow;
        
        juce::TextButton ppButton;
        juce::TextButton stopButton;
        juce::ToggleButton loopButton;
        juce::Label soundNameLabel;
        juce::Label volumeSliderLabel;
        juce::Label startPosSliderLabel;
        juce::Slider volumeSlider;
        juce::Slider startPosSlider;
        SoundAudioVisualizer vis;
        
        bool pop;
            
        
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SoundGridItem)
    };
private:
    std::vector<std::unique_ptr<SoundGridItem>> sounds;
    juce::MixerAudioSource mixer;
    static bool playing;
    int width;
    int cols;
    int rows;
    int itemWidth;
    juce::File curShow;
    std::atomic<float> curPeak0;
    std::atomic<float> curPeak1;
    static int volume;
    const static int minWidth = 196;
    const static int itemHeight = 196;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SoundGrid)
};
