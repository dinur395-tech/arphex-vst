#pragma once
#include <JuceHeader.h>
struct NoteEvent{int startStep=0; int lengthSteps=1; int midi=60; int layer=0; float vel=0.8f;};
class ArphexProcessor : public juce::AudioProcessor, public juce::AudioProcessorValueTreeState::Listener {
public:
 ArphexProcessor(); ~ArphexProcessor() override;
 void prepareToPlay(double,int) override; void releaseResources() override;
 bool isBusesLayoutSupported(const BusesLayout&) const override;
 void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
 juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override {return true;}
 const juce::String getName() const override {return "ARPHEX";}
 bool acceptsMidi() const override {return true;} bool producesMidi() const override {return true;}
 bool isMidiEffect() const override {return false;} double getTailLengthSeconds() const override {return 2.0;}
 int getNumPrograms() override {return 1;} int getCurrentProgram() override {return 0;}
 void setCurrentProgram(int) override {} const juce::String getProgramName(int) override {return "Default";}
 void changeProgramName(int,const juce::String&) override {}
 void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*,int) override;
 void parameterChanged(const juce::String&,float) override;
 void generateNew(); void setPlaying(bool p){playing=p; if(p) samplePos=0;}
 bool isPlaying() const {return playing;}
 std::vector<NoteEvent> getNotes() const {return notes;}
 int getSeed() const {return seed;}
 bool exportWav(const juce::File&); bool exportMidi(const juce::File&);
 juce::AudioProcessorValueTreeState apvts;
private:
 juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
 void buildNotes();
 std::vector<NoteEvent> notes; int seed=1511; bool playing=false;
 double sampleRate=44100; long long samplePos=0;
 struct Voice{bool active=false; double phase=0,freq=440,amp=0,decay=0.999; int layer=0; long long age=0;};
 Voice voices[64];
 float lpL=0,lpR=0; std::vector<float> delayL,delayR; int delayPos=0;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ArphexProcessor)
};
