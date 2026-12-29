/*
  ==============================================================================

    Sidebar.h
    Created: 21 Oct 2026 9:30:30am
    Author:  Zachary Cross

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "SoundGridItem.h"
#include "MusicList.h"

//==============================================================================
/*
*/
class Sidebar  : public juce::Component
{
public:
    Sidebar(std::function<float(int)>, bool, std::function<void(int)>);
    ~Sidebar() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    
    void showChange(juce::File);
    
    
    class AudioMeter : public juce::Component, public juce::Timer
    {
    public:
        AudioMeter(std::function<float(int)>, bool);
        
        void paint (juce::Graphics&) override;
        void drawChannel (juce::Graphics&, juce::Rectangle<int>, float);
        
        void timerCallback() override;
        
    private:
        std::function<float(int)> getPeaks;
        bool right;
        
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioMeter)
    };

private:
    AudioMeter meter;
    juce::Slider volumeSlider;
    bool right;
    juce::File curShow;
    
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Sidebar)
};
