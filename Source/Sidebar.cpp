/*
  ==============================================================================

    Sidebar.cpp
    Created: 21 Oct 2026 9:30:30am
    Author:  Zachary Cross

  ==============================================================================
*/

#include <JuceHeader.h>
#include "Sidebar.h"


//==============================================================================
Sidebar::Sidebar(std::function<float(int)> getP, bool right, std::function<void(int)> volCal) : meter(getP, right), volumeSlider(), right{right}
{
    addAndMakeVisible(meter);
    
    addAndMakeVisible(volumeSlider);
    volumeSlider.setRange(0, 100, 1);
    volumeSlider.setTextBoxStyle(juce::Slider::TextBoxAbove, false, 40, volumeSlider.getTextBoxHeight());
    volumeSlider.setTextValueSuffix("%");
    volumeSlider.setSliderStyle(juce::Slider::LinearVertical);
    volumeSlider.onValueChange = [this, volCal](){volCal(volumeSlider.getValue());};
}

Sidebar::~Sidebar()
{
    juce::String st = "L";
    if (right)
        st = "R";
    if (curShow.exists()){
        juce::XmlElement xml {"sidebar" + st + "Settings"};
        xml.setAttribute("volume", volumeSlider.getValue());
        xml.writeTo(curShow.getChildFile("config").getChildFile("sidebar" + st + ".xml"));
    }
}

void Sidebar::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));   // clear the background

    g.setColour (juce::Colours::grey);
    g.drawRect (getLocalBounds(), 1);
    
}

void Sidebar::resized()
{
    auto area = getLocalBounds();
    area.reduce(5, 5);
    
    if (right){
        meter.setBounds(area.removeFromRight(45));
        area.removeFromRight(5);
    }
    else {
        meter.setBounds(area.removeFromLeft(45));
        area.removeFromLeft(5);
    }
    
    area.reduce(0,40);
    volumeSlider.setBounds(area);
}

void Sidebar::showChange(juce::File s){
    curShow = s;
    juce::String st = "L";
    if (right)
        st = "R";
    if (curShow.getChildFile("config").getChildFile("sidebar" + st + ".xml").exists()){
        std::unique_ptr<juce::XmlElement> xml = juce::parseXML(curShow.getChildFile("config").getChildFile("sidebar" + st + ".xml"));
        volumeSlider.setValue(xml->getIntAttribute("volume"));
    }
    else{
        volumeSlider.setValue(100);
    }
}

//==============================================================================

Sidebar::AudioMeter::AudioMeter(std::function<float(int)> getP, bool right) : getPeaks{getP}, right{right}{
    startTimerHz(60);
}

void Sidebar::AudioMeter::paint(juce::Graphics &g){
    g.setColour(juce::Colours::black);
    g.fillRect(getLocalBounds());
    
    auto db {juce::Decibels::gainToDecibels(getPeaks(0))};
    
    drawChannel(g, getLocalBounds(), db);
    
    auto area = getLocalBounds();
    g.setColour(juce::Colours::white);
    for (int i = -60; i < 10; i += 10){
        auto box = area.removeFromBottom(getHeight()/7);
        g.drawText((juce::String)i + " ", box, juce::Justification::bottomRight);
        if (i == 0){
            g.drawText((juce::String)5 + " ", box, juce::Justification::centredRight);
            g.drawText((juce::String)10 + " ", box, juce::Justification::topRight);
        }
        if (i == -10){
            g.drawText((juce::String)-5 + " ", box, juce::Justification::centredRight);
        }
    }
}

void Sidebar::AudioMeter::drawChannel(juce::Graphics &g, juce::Rectangle<int> rect, float db){
    auto redRect {rect};
    auto yellowRect{rect};
    
    g.setColour(juce::Colours::red);
    g.fillRect(redRect.removeFromBottom(juce::jmap(db, -60.0f, 10.0f, 0.0f, (float)rect.getHeight())));
    if (db > 5)
        db = 5;
    g.setColour(juce::Colours::yellow);
    g.fillRect(yellowRect.removeFromBottom(juce::jmap(db, -60.0f, 10.0f, 0.0f, (float)rect.getHeight())));
    if (db > -5)
        db = -5;
    g.setColour(juce::Colours::green);
    g.fillRect(rect.removeFromBottom(juce::jmap(db, -60.0f, 10.0f, 0.0f, (float)rect.getHeight())));
}

void Sidebar::AudioMeter::timerCallback(){
    repaint();
}
