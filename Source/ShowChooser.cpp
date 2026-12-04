/*
  ==============================================================================

    ShowChooser.cpp
    Created: 18 Nov 2026 9:33:40am
    Author:  Zachary Cross

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ShowChooser.h"

//==============================================================================
int ShowChooser::selected {0};

ShowChooser::ShowChooser(std::function<void(juce::File)> cback) : directory{}, tableViewport{""}, table{}, stringEnter{new juce::DialogWindow::LaunchOptions()}, strDia{stringEnter}, zipOpener{new juce::FileChooser("Choose Zip To Open", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.zip")}, rename{"Rename"}, newShow{"New Show"}, importShow{"Import Show"}, cancel{"Cancel"}, confirm{"Confirm"}
{
    showChangeCallback = cback;
    
    addAndMakeVisible(rename);
    rename.onClick = [this](){renameClick();};
    
    addAndMakeVisible(newShow);
    newShow.onClick = [this](){newShowClick();};
    
    addAndMakeVisible(importShow);
    importShow.onClick = [this](){importShowClick();};
    
    addAndMakeVisible(cancel);
    cancel.onClick = [this](){cancelClick();};
    
    addAndMakeVisible(confirm);
    confirm.onClick = [this](){confirmClick();};
    
    addAndMakeVisible(tableViewport);
    tableViewport.setViewedComponent(&table, false);
    tableViewport.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never);
    
    setInterceptsMouseClicks (false, true);
    
    stringEnter->content.setNonOwned(&strDia);
    stringEnter->componentToCentreAround = this;
    stringEnter->dialogBackgroundColour = getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId);
    stringEnter->escapeKeyTriggersCloseButton = true;
    stringEnter->useNativeTitleBar = true;
    stringEnter->resizable = true;
}

ShowChooser::~ShowChooser()
{
}

void ShowChooser::paint (juce::Graphics& g)
{

    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    g.setColour (juce::Colours::grey);
    g.drawRect (getLocalBounds(), 1);
    
    
}

void ShowChooser::resized()
{
    auto area = getLocalBounds().reduced(10);
    auto left = area.removeFromLeft((area.getWidth()/2)-10);
    auto right = area.removeFromRight((area.getWidth())-20);
    
    rename.setBounds(left.removeFromTop(24));
    cancel.setBounds(left.removeFromBottom(24));
    importShow.setBounds(left.removeFromBottom(24));
    newShow.setBounds(left.removeFromBottom(24));
    confirm.setBounds(right.removeFromBottom(24));
    
    auto tableArea = getLocalBounds().reduced(10);
    tableArea.removeFromTop(24);
    tableArea.removeFromBottom(24*3);
    tableArea.reduce(0, 10);
    tableViewport.setBounds(tableArea);
    table.refresh(tableViewport.getMaximumVisibleWidth());
    
}

void ShowChooser::callback(int i){
        
}

void ShowChooser::setDir(juce::File dir){
    directory = dir;
    refresh();
}

void ShowChooser::refresh(){
    table.makeList(directory, [this](int i){callback(i);});
    table.refresh(tableViewport.getMaximumVisibleWidth());
}
    
//==============================================================================

void ShowChooser::renameClick(){
    strDia.start("Enter New Name", [this](juce::String s){renameCallback(s);});
}

void ShowChooser::renameCallback(juce::String name){
    if (name != "" && directory.getChildFile(table.tableLines[selected]->getFile().getFileName()).exists()){
        directory.getChildFile(table.tableLines[selected]->getFile().getFileName()).moveFileTo(directory.getChildFile(name));
        refresh();
    }
}

void ShowChooser::newShowClick(){
    strDia.start("Enter Name", [this](juce::String s){newShowCallback(s);});
}

void ShowChooser::newShowCallback(juce::String name){
    if (name != "" && !directory.getChildFile(name).exists()){
        juce::File showDir = directory.getChildFile(name);
        showDir.createDirectory();
        showDir.getChildFile("music").createDirectory();
        showDir.getChildFile("sounds").createDirectory();
        showDir.getChildFile("config").createDirectory();
        
        refresh();
    }
}

void ShowChooser::importShowClick(){
    zipOpener->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fileChoice){
        auto file = fileChoice.getResult();
        juce::ZipFile zipFile {file};
        juce::File f {"." + juce::File::getSeparatorString() + zipFile.getEntry(0)->filename};
        if (f.getParentDirectory().getFileName() == "music" ||
            f.getParentDirectory().getFileName() == "sounds" ||
            f.getParentDirectory().getFileName() == "config")
            zipFile.uncompressTo(directory);
        refresh();
    });
}

void ShowChooser::cancelClick(){
    findParentComponentOfClass<juce::DialogWindow>()->exitModalState(0);
}

void ShowChooser::confirmClick(){
    showChangeCallback(table.tableLines[selected]->getFile());
    findParentComponentOfClass<juce::DialogWindow>()->exitModalState(0);
}

//==============================================================================

ShowChooser::Table::Table(){
    setInterceptsMouseClicks (false, true);
}

void ShowChooser::Table::refresh(int width){
    setSize(width, lineHeight*(int)tableLines.size());
    resized();
    repaint();
}

void ShowChooser::Table::paint(juce::Graphics &g){
    g.setColour(juce::Colours::black);
    g.fillAll();
}

void ShowChooser::Table::resized(){
    auto area = getLocalBounds();
    for (int i = 0; i < tableLines.size(); i++) {
        tableLines[i]->setBounds(area.removeFromTop(24));
    }
}

void ShowChooser::Table::makeList(juce::File directory, std::function<void(int)> cback){
    numLines = 0;
    if (tableLines.size() != 0){
        for (int i = 0; i < tableLines.size(); i++) {
            removeChildComponent(tableLines[i].get());
        }
        tableLines.clear();
    }
    
    if (directory.exists() && directory.isDirectory()){
        int i = 0;
        auto arr = directory.findChildFiles(juce::File::findDirectories, false);
        arr.sort();
        for (juce::File f : arr){
            tableLines.emplace_back(new Line(f, cback, i));
            addAndMakeVisible(tableLines.back().get());
            i++;
        }
    }
    numLines = (int)tableLines.size();
    refresh(getWidth());
}

//==============================================================================

ShowChooser::Table::Line::Line(juce::File file, std::function<void(int)> call, int n) : num{n}, file{file} {
    callback = call;
}


void ShowChooser::Table::Line::paint (juce::Graphics& g)
{
    g.setColour(juce::Colours::gold);
    if (num % 2 == 0){
        g.setColour(juce::Colours::green);
    }
    if (selected == num){
        g.setColour(juce::Colours::blue);
    }
    g.fillAll ();

    g.setColour (juce::Colours::grey);
    g.drawRect (getLocalBounds(), 1);
    
    g.drawText(file.getFileName(), getLocalBounds(), juce::Justification::centred);
}

void ShowChooser::Table::Line::resized()
{
    
}

juce::File ShowChooser::Table::Line::getFile(){
    return file;
}

void ShowChooser::Table::Line::mouseDown(const juce::MouseEvent& event){
    selected = num;
    getParentComponent()->repaint();
}



//==============================================================================

ShowChooser::StringDialogue::StringDialogue(std::shared_ptr<juce::DialogWindow::LaunchOptions> launch): ok{"Confirm"}, cancel{"Cancel"}, ask{}, editor{"Enter Text"}, window{launch}
{
    addAndMakeVisible(ok);
    ok.onClick = [this](){okClick();};
    addAndMakeVisible(cancel);
    cancel.onClick = [this](){okClick();};
    addAndMakeVisible(editor);
    
    setSize(240, 120);
}

void ShowChooser::StringDialogue::paint(juce::Graphics &g){
    g.fillAll(juce::Colours::grey);
    g.setColour(juce::Colours::black);
    g.drawText(ask, getLocalBounds().reduced(10,10), juce::Justification::topLeft);
}

void ShowChooser::StringDialogue::resized(){
    auto area = getLocalBounds().reduced(10, 10);
    auto bottom = area.removeFromBottom(32);
    ok.setBounds(bottom.removeFromRight(72));
    cancel.setBounds(bottom.removeFromLeft(72));
    area.reduce(0, 10);
    editor.setBounds(area.removeFromBottom(32));
}

void ShowChooser::StringDialogue::start(juce::String str, std::function<void(juce::String)> call){
    ask = str;
    callback = call;
    resized();
    repaint();
    window->content.setNonOwned(this);
    window->launchAsync();
}

void ShowChooser::StringDialogue::okClick(){
    callback(editor.getText());
    findParentComponentOfClass<juce::DialogWindow>()->exitModalState(0);
}

void ShowChooser::StringDialogue::cancelClick(){
    callback("");
    findParentComponentOfClass<juce::DialogWindow>()->exitModalState(0);
}
