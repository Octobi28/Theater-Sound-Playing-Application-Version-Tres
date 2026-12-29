/*
  ==============================================================================

    SoundGridItem.cpp
    Created: 26 Oct 2026 11:26:07am
    Author:  Zachary Cross

  ==============================================================================
*/

#include <JuceHeader.h>
#include "SoundGridItem.h"

//==============================================================================

bool SoundGrid::playing = false;
int SoundGrid::volume = 100;

SoundGrid::SoundGrid()
{
}

SoundGrid::~SoundGrid()
{
}

void SoundGrid::paint (juce::Graphics& g)
{

    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));   // draw some placeholder text
}

void SoundGrid::resized()
{
    //on size change, draw everything at the right size
    calcGrid();
    auto area = getLocalBounds();
    int soundIndex = 0;
    for (int i = 0; i < rows; i++) {
        auto rowArea = area.removeFromTop(itemHeight);
        for (int x = 0; x < cols; x++) {
            if (soundIndex >= sounds.size()){
                break;
            }
            sounds[soundIndex]->setBounds(rowArea.removeFromLeft(itemWidth));
            soundIndex++;
        }
    }
}

void SoundGrid::setWidth(int w){
    //sets width (and hieght of rows) of component
    width = w;
    setSize(w, rows*itemHeight);
    resized();
}

void SoundGrid::makeList(std::vector<std::shared_ptr<Sound>> s, juce::File f){
    //turns a vector of sounds in a vector of components
    curShow = f;
    if (sounds.size() != 0){
        for (int i = 0; i < sounds.size(); i++) {
            removeChildComponent(sounds[i].get());
        }
        sounds.clear();
        mixer.removeAllInputs();
    }
    
    for (int i = 0; i < s.size(); i++) {
        sounds.emplace_back(new SoundGridItem(s[i], curShow));
        addAndMakeVisible(sounds.back().get());
        mixer.addInputSource(sounds.back().get()->getSound().get(), false);
        sounds.back().get()->getSound()->sound.addChangeListener(this);
    }
    calcGrid();
    setWidth(width);
}

void SoundGrid::calcGrid(){
    //helper function to calculate the size of each button component
    cols = floor(getWidth()/minWidth);
    itemWidth = getWidth()/(float)cols;
    if (!sounds.empty())
        rows = ceil(sounds.size()/(float)cols);
    else
        rows = 0;
}

void SoundGrid::changeListenerCallback (juce::ChangeBroadcaster* source){
    for (int i = 0; i < sounds.size(); i++){
        if (&sounds[i]->getSound()->sound == source){
            playing = sounds[i]->getSound()->sound.isPlaying();
            if (!playing){
                sounds[i]->swapPP();
                if (sounds[i]->getSound()->sound.hasStreamFinished()){
                    sounds[i]->getSound()->sound.setPosition(sounds[i]->startPos);
                    curPeak0.store(0);
                    curPeak1.store(0);
                }
            }
        }
    }
}

//=============================================================================================

void SoundGrid::prepareToPlay (int samplesPerBlockExpected, double sampleRate){
    mixer.prepareToPlay(samplesPerBlockExpected, sampleRate);
}
void SoundGrid::getNextAudioBlock (const juce::AudioSourceChannelInfo &bufferToFill){
    mixer.getNextAudioBlock(bufferToFill);
    bool play = false;
    for (int i = 0; i < sounds.size(); i++){
        if (sounds[i]->getSound()->sound.isPlaying())
            play = true;
    }
    if (!play){
        bufferToFill.clearActiveBufferRegion();
    }
    else {
        curPeak0.store(bufferToFill.buffer->getMagnitude(0, bufferToFill.startSample, bufferToFill.numSamples), std::memory_order_relaxed);
    }
    
    
    //curPeak1.store(bufferToFill.buffer->getMagnitude(1, bufferToFill.startSample, bufferToFill.numSamples), std::memory_order_relaxed);
    
}
void SoundGrid::releaseResources (){
    mixer.removeAllInputs();
    for (int i = 0; i < sounds.size(); i++){
        sounds[i]->getSound()->releaseResources();
    }
    mixer.releaseResources();
}

void SoundGrid::volChange(int v){
    volume = v;
    for (int i = 0; i < sounds.size(); i++){
        sounds[i]->getSound()->sound.setGain(((float)volume/100)*((float)sounds[i]->volumeSlider.getValue()/100));
    }
}

float SoundGrid::getCurrentPeak(int channel){
    if (channel == 0){
        return curPeak0.load(std::memory_order_relaxed);
    }
    return curPeak1.load(std::memory_order_relaxed);
}

//=============================================================================================

SoundGrid::SoundGridItem::SoundGridItem(std::shared_ptr<Sound> s, juce::File f) : sound{s}, curShow{f}, ppButton{"Play"}, stopButton{"||"}, loopButton{"<-"}, soundNameLabel{"", sound->name}, volumeSliderLabel{"","Vol: "}, startPosSliderLabel{"","Str: "}, volumeSlider{}, startPosSlider{}, vis{s}
{
    addAndMakeVisible(ppButton);
    ppButton.onClick = [this](){ppClick();};

    addAndMakeVisible(stopButton);
    stopButton.onClick = [this](){stopClick();};
    
    addAndMakeVisible(loopButton);
    loopButton.onClick = [this](){loopClick();};
    
    addAndMakeVisible(soundNameLabel);
    addAndMakeVisible(volumeSliderLabel);
    addAndMakeVisible(startPosSliderLabel);
    
    addAndMakeVisible(volumeSlider);
    volumeSlider.setRange(0, 200, 1);
    volumeSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 36, volumeSlider.getTextBoxHeight());
    volumeSlider.setTextValueSuffix("%");
    volumeSlider.onValueChange = [this](){volumeUpdate();};
    
    addAndMakeVisible(startPosSlider);
    startPosSlider.setRange(0, sound->sound.getLengthInSeconds(), 0.25);
    startPosSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 32+(volumeSliderLabel.getWidth()-startPosSliderLabel.getWidth()), startPosSlider.getTextBoxHeight());
    startPosSlider.setTextValueSuffix("s");
    startPosSlider.onValueChange = [this](){startPosUpdate();};
    
    addAndMakeVisible(vis);
    
    pop = false;
    //==========
    if (curShow.getChildFile("config").getChildFile(sound->name + "_effect.xml").exists()){
        std::unique_ptr<juce::XmlElement> xml = juce::parseXML(curShow.getChildFile("config").getChildFile(sound->name + "_effect.xml"));
        volumeSlider.setValue(xml->getIntAttribute("volume"));
        startPosSlider.setValue(xml->getDoubleAttribute("startPos"));
        loopButton.setToggleState(xml->getBoolAttribute("looping"), juce::sendNotificationSync);
    }
    else{
        
        volumeSlider.setValue(100);
        startPosSlider.setValue(0);
        loopButton.setToggleState(false, juce::sendNotificationSync);
    }
    //==========
    startPos = startPosSlider.getValue();
    vis.startPos = startPos;
}

SoundGrid::SoundGridItem::~SoundGridItem(){
    juce::XmlElement xml {sound->name + "_effectSettings"};
    xml.setAttribute("volume", volumeSlider.getValue());
    xml.setAttribute("startPos", startPosSlider.getValue());
    xml.setAttribute("looping", loopButton.getToggleState());
    xml.writeTo(curShow.getChildFile("config").getChildFile(sound->name + "_effect.xml"));
}

void SoundGrid::SoundGridItem::paint(juce::Graphics &g){
    //draw the buttons
    g.fillAll(getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
    g.setColour(juce::Colours::black);
    g.drawRect(getLocalBounds());
    g.setColour(juce::Colours::white);
    g.drawText(sound->name, getLocalBounds(), juce::Justification::centred);
    
    auto area = getLocalBounds();
    area.reduce(5,5);
    
    g.setColour(juce::Colours::grey);
    g.fillRect(area);
    
    auto subArea = area.removeFromTop(24);
    g.setColour(juce::Colours::blue);
    g.fillRect(subArea.removeFromRight(24));
    
    subArea.removeFromRight(5);
    g.setColour(juce::Colours::brown);
    g.fillRect(subArea);
    
    
    g.setColour(juce::Colours::red);
    area.removeFromTop(5);
    g.fillRect(area.removeFromTop(40));
    
    area.removeFromTop(5);
    g.setColour(juce::Colours::green);
    g.fillRect(area.removeFromTop(32));
    
    area.removeFromTop(5);
    g.fillRect(area.removeFromTop(32));
    
    g.setColour(juce::Colours::purple);
    area.removeFromTop(5);
    g.fillRect(area.removeFromRight(area.getHeight()));
    
    area.removeFromRight(5);
    g.setColour(juce::Colours::pink);
    g.fillRect(area);
}

void SoundGrid::SoundGridItem::resized(){
    auto area = getLocalBounds();
    area.reduce(5,5);
    
    auto subArea = area.removeFromTop(24);
    loopButton.setBounds(subArea.removeFromRight(24));
    soundNameLabel.setBounds(subArea);
    
    
    area.removeFromTop(5);
    vis.setBounds(area.removeFromTop(40));
    
    area.removeFromTop(5);
    auto sub2 = area.removeFromTop(32);
    volumeSliderLabel.setBounds(sub2.removeFromLeft(juce::GlyphArrangement::getStringWidth(volumeSliderLabel.getFont(), volumeSliderLabel.getText())+5));
    volumeSlider.setBounds(sub2);
    
    area.removeFromTop(5);
    auto sub3 = area.removeFromTop(32);
    startPosSliderLabel.setBounds(sub3.removeFromLeft(juce::GlyphArrangement::getStringWidth(startPosSliderLabel.getFont(), startPosSliderLabel.getText())+5));
    startPosSlider.setBounds(sub3);
    startPosSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 36+(volumeSliderLabel.getWidth()-startPosSliderLabel.getWidth()), startPosSlider.getTextBoxHeight());
    
    
    area.removeFromTop(5);
    stopButton.setBounds(area.removeFromRight(area.getHeight()));
    
    area.removeFromRight(5);
    ppButton.setBounds(area);
}

std::shared_ptr<Sound> SoundGrid::SoundGridItem::getSound(){
    return sound;
}

//=============================================================================================

void SoundGrid::SoundGridItem::ppClick(){
    if (!pop){
        sound->sound.start();
        swapPP();
        vis.start();
    }
    else {
        sound->sound.stop();
    }
    
}

void SoundGrid::SoundGridItem::swapPP(){
    if(!pop){
        ppButton.setButtonText("Pause");
        pop = true;
    }
    else {
        ppButton.setButtonText("Play");
        pop = false;
    }
}

void SoundGrid::SoundGridItem::stopClick(){
    sound->sound.setPosition(startPos);
    sound->sound.stop();
}

void SoundGrid::SoundGridItem::loopClick(){
    sound->newSource->setLooping(loopButton.getToggleState());
}

void SoundGrid::SoundGridItem::volumeUpdate(){
    sound->sound.setGain((volumeSlider.getValue()/100)*(volume/100));
}

void SoundGrid::SoundGridItem::startPosUpdate(){
    startPos = startPosSlider.getValue();
    sound->sound.setPosition(startPos);
    vis.startPos = startPos;
    vis.repaint();
}

//=============================================================================================

SoundGrid::SoundGridItem::SoundAudioVisualizer::SoundAudioVisualizer(std::shared_ptr<Sound> s) : sound{s}{}

void SoundGrid::SoundGridItem::SoundAudioVisualizer::paint(juce::Graphics &g){
    g.setColour(juce::Colours::black);
    g.fillRect((sound->sound.getCurrentPosition() / sound->sound.getLengthInSeconds()) * getWidth(), 0, 2, getHeight());
    g.drawRect(getLocalBounds());
}

void SoundGrid::SoundGridItem::SoundAudioVisualizer::resized(){
    
}

void SoundGrid::SoundGridItem::SoundAudioVisualizer::timerCallback(){
    repaint();
    if (sound->sound.hasStreamFinished()){
        stopTimer();
    }
    if (sound->sound.isLooping() && sound->sound.getCurrentPosition() < startPos){
        sound->sound.setPosition(startPos);
    }
}

void SoundGrid::SoundGridItem::SoundAudioVisualizer::start(){
    startTimerHz(60);
}
