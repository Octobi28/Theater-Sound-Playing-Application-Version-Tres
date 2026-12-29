/*
  ==============================================================================

    MusicList.cpp
    Created: 22 Oct 2026 2:22:01pm
    Author:  Zachary Cross

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MusicList.h"

//==============================================================================
int MusicList::selected {0};
bool MusicList::playing = false;

MusicList::MusicList() : music{}, width{}
{
    setInterceptsMouseClicks(false, true);
}

MusicList::~MusicList()
{
    music.clear();
    xml->writeTo(curShow.getChildFile("config").getChildFile("musicOrder.xml"));
}

void MusicList::setCallback(std::function<void(int)> cback){
    callback = cback;
}

void MusicList::paint (juce::Graphics& g)
{
    g.fillAll(juce::Colours::grey);
}

void MusicList::resized()
{
    //sizes everything into place
    auto area = getLocalBounds();
    for (int i = 0; i < music.size(); i++) {
        music[i].get()->setBounds(area.removeFromTop(rowHeight));
    }
}

void MusicList::setWidth(int w){
    //sets width (and height for rows) of the component
    width = w;
    setSize(width, (int)music.size() * rowHeight);
    resized();
}

void MusicList::makeList(std::vector<std::shared_ptr<Sound>> s, juce::File f){
    if (xml != nullptr && xml->hasAttribute(s[0]->name)){
        xml->writeTo(curShow.getChildFile("config").getChildFile("musicOrder.xml"));
    }
    
    curShow = f;
    xml = juce::parseXML(curShow.getChildFile("config").getChildFile("musicOrder.xml"));
    if (xml == nullptr){
        xml = std::make_shared<juce::XmlElement>("MusicOrder");
    }
    
    //makes all the components for displaying a new table based on given vector
    if (music.size() != 0){
        for (int i = 0; i < music.size(); i++) {
            removeChildComponent(music[i].get());
        }
        music.clear();
        mixer.removeAllInputs();
    }
    for (int i = 0; i < s.size(); i++) {
        int x = xml->getNumAttributes();
        int z;
        if(xml->hasAttribute(s[i]->name)){
            z = xml->getIntAttribute(s[i]->name);
        }
        else {z = x; x++;}
        music.emplace_back(new Line(s[i], z, xml, [this](int x, bool y){modList(x, y);}, z==s.size()-1, [this](int x, bool y){modSelected(x, y);}));
        addAndMakeVisible(music.back().get());
        mixer.addInputSource(music.back().get()->getSound().get(), false);
        music.back().get()->getSound()->sound.addChangeListener(this);
    }
    std::ranges::sort(music, {}, &Line::num);
    setWidth(width);
}

//=======================================================

void MusicList::prepareToPlay (int samplesPerBlockExpected, double sampleRate){
    mixer.prepareToPlay(samplesPerBlockExpected, sampleRate);
}
void MusicList::getNextAudioBlock (const juce::AudioSourceChannelInfo &bufferToFill){
    getSelectedSound()->sound.setGain((float)volume/100);
    
    mixer.getNextAudioBlock(bufferToFill);
    if (!getSelectedSound()->sound.isPlaying()){
        bufferToFill.clearActiveBufferRegion();
    }
    else {
        curPeak0.store(bufferToFill.buffer->getMagnitude(0, bufferToFill.startSample, bufferToFill.numSamples), std::memory_order_relaxed);
    }
}
void MusicList::releaseResources (){
    mixer.removeAllInputs();
    for (int i = 0; i < music.size(); i++){
        music[i]->getSound()->releaseResources();
    }
    mixer.releaseResources();
}

void MusicList::volumeChanged(int v){
    volume = v;
}

float MusicList::getCurrentPeak(int channel){
    if (channel == 0){
        return curPeak0.load(std::memory_order_relaxed);
    }
    return curPeak1.load(std::memory_order_relaxed);
}

//=======================================================

void MusicList::ppButton(bool pop){
    if (!pop){
        getSelectedSound()->sound.start();
    }
    else{
        getSelectedSound()->sound.stop();
    }
    
}

void MusicList::prevButton(){
    modSelected(-1, false);
}

void MusicList::nextButton(){
    modSelected(1, false);
}

void MusicList::changeListenerCallback (juce::ChangeBroadcaster* source){
    for (int i = 0; i < music.size(); i++){
        if (&music[i]->getSound()->sound == source){
            playing = music[i]->getSound()->sound.isPlaying();
            if (!playing && music[i]->getSound()->sound.hasStreamFinished()){
                modSelected(1, false);
                callback(0);
                callback(1);
                curPeak0.store(0);
                curPeak1.store(0);
            }
        }
    }
}

//=======================================================

void MusicList::modSelected(int num, bool absolute){
    getSelectedSound()->sound.stop();
    getSelectedSound()->sound.setPosition(0.0);
    if (absolute && num >= 0 && num < music.size()){
        if (num < 0){
            num = 0;
        }
        if (num >= music.size()){
            num = (int)music.size() - 1;
        }
        selected = num;
    }
    else{
        selected += num;
        if (selected >= (int)music.size()){
            selected = 0;
        }
        if (selected < 0){
            selected = ((int)music.size()) - 1;
        }
    }
    getSelectedSound()->sound.setPosition(0.0);
    callback(1);
    
    repaint();
}

void MusicList::modList(int caller, bool up){
    if ((caller != 0  && up) || (caller != music.size()-1 && !up)){
        int x;
        if (up){
            x = -1;
        }
        else {
            x = 1;
        }
        int num1 {music[caller]->num};
        int num2 {music[caller + x]->num};
        
        music[caller]->num += x;
        music[caller]->calcButtons([this](int x, bool y){modList(x, y);}, music[caller]->num==music.size()-1);
        music[caller + x]->num -= x;
        music[caller + x]->calcButtons([this](int x, bool y){modList(x, y);}, music[caller + x]->num==music.size()-1);
        std::swap(music[caller], music[caller + x]);
        
        if (selected == num1){
            modSelected(x, false);
        }
        else if (selected == num2){
            modSelected(-x, false);
        }
        
        resized();
    }
}

//=======================================================

MusicList::Line::Line(std::shared_ptr<Sound> m, int n, std::shared_ptr<juce::XmlElement> element, std::function<void(int, bool)> func, bool last, std::function<void(int, bool)> select) : num{n}, music{m}, xml{element}, upButton{"u"}, downButton{"d"}, selMod{select}
{
    calcButtons(func, last);
}

MusicList::Line::~Line(){
    xml->setAttribute(music->name, num);
}

void MusicList::Line::paint(juce::Graphics& g){
    //draw each individual track on the table
    g.setColour(juce::Colours::purple);
    if (num % 2 == 0)
        g.setColour(juce::Colours::gold);
    if (num == selected)
        g.setColour(juce::Colours::grey);
    
    g.fillAll();
    
    g.setColour(juce::Colours::white);
    g.setFont(fontSize);
    
    g.drawText((juce::String)(num+1) + ".", getLocalBounds().reduced(xPadding, yPadding), juce::Justification::left);
    g.drawText(music->name, getLocalBounds(), juce::Justification::centred, true);
    
    juce::String sStr {(juce::String)(floor(music->duration))};
    if (sStr.length() == 1)
        sStr = "0" + sStr;
    
    juce::String durstr {(juce::String)floor(music->duration/60) + ":" + sStr};
    g.drawText(durstr, getLocalBounds().reduced(xPadding, yPadding), juce::Justification::right);
}

void MusicList::Line::resized(){
    auto area = getLocalBounds();
    area.reduce(5, 5);
    area.removeFromLeft(24);
    
    upButton.setBounds(area.removeFromLeft(area.getHeight()));
    downButton.setBounds(area.removeFromLeft(area.getHeight()));
}

void MusicList::Line::mouseDown(const juce::MouseEvent &event){
    selMod(num, true);
}

void MusicList::Line::calcButtons(std::function<void(int, bool)> func, bool last){
    removeAllChildren();
    
    if (num != 0){
        addAndMakeVisible(upButton);
        upButton.onClick = [this, func](){func(num, true);};
    }
    
    if (!last){
        addAndMakeVisible(downButton);
        downButton.onClick = [this, func](){func(num, false);};
    }
}

//=======================================================

std::shared_ptr<Sound> MusicList::Line::getSound(){
    return music;
}

std::shared_ptr<Sound> MusicList::getSelectedSound(){
    if (music.size() > selected){
        return music[selected]->getSound();
    }
    return nullptr;
}


