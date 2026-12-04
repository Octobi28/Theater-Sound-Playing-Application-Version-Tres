/*
  ==============================================================================

    ShowChooser.h
    Created: 18 Nov 2026 9:33:40am
    Author:  Zachary Cross

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/*
*/
class ShowChooser  : public juce::Component
{
public:
    
    ShowChooser(std::function<void(juce::File)>);
    ~ShowChooser() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
    
    void setDir(juce::File);
    
    void callback(int);
    
    void newShowCallback(juce::String);
    void renameCallback(juce::String);
    
private:
    
    class Table : public juce::Component{
        public:
        Table();
        
        void paint (juce::Graphics&) override;
        void resized() override;
        
        void makeList(juce::File, std::function<void(int)>);
        void refresh(int width);
        
        int numLines;
        
        class Line : public juce::Component
        {
            public:
            Line(juce::File, std::function<void(int)>, int);
            
            void paint (juce::Graphics&) override;
            void resized() override;
            void mouseDown(const juce::MouseEvent& event) override;
            
            juce::File getFile();
            
            private:
            int num;
            juce::File file;
            std::function<void(int)> callback;
            
            JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Line)
        };
        
        std::vector<std::unique_ptr<Line>> tableLines;
        
        private:
        int lineHeight = 24;
    };
    
    class StringDialogue : public juce::Component
    {
        public:
        StringDialogue(std::shared_ptr<juce::DialogWindow::LaunchOptions>);
        
        void paint (juce::Graphics&) override;
        void resized() override;
        
        void start(juce::String, std::function<void(juce::String)>);
        
        void okClick();
        void cancelClick();
        
        private:
        
        juce::TextButton ok;
        juce::TextButton cancel;
        juce::String ask;
        juce::TextEditor editor;
        std::shared_ptr<juce::DialogWindow::LaunchOptions> window;
        std::function<void(juce::String)> callback;
    };
    
    
    
    void renameClick();
    void newShowClick();
    void importShowClick();
    void cancelClick();
    void confirmClick();
    
    

    
    
    juce::File directory;
    juce::Viewport tableViewport;
    Table table;
    static int selected;
    std::shared_ptr<juce::DialogWindow::LaunchOptions> stringEnter;
    StringDialogue strDia;
    std::function<void(juce::File)> showChangeCallback;
    std::unique_ptr<juce::FileChooser> zipOpener;
    
    juce::TextButton rename;
    juce::TextButton newShow;
    juce::TextButton importShow;
    juce::TextButton cancel;
    juce::TextButton confirm;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ShowChooser)
};
