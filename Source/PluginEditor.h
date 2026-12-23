#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class ArphexEditor:public juce::AudioProcessorEditor,public juce::Timer{
public: explicit ArphexEditor(ArphexProcessor&); ~ArphexEditor() override;
 void paint(juce::Graphics&) override; void resized() override; void timerCallback() override;
private: ArphexProcessor& proc;
 juce::TextButton gen{"GENERATE"}, play{"PLAY"}, expWav{"EXPORT WAV"}, expMidi{"EXPORT MIDI"};
 juce::TextButton arp{"ARP"}, synth{"SYNTH"}, lead{"LEAD"};
 juce::Slider bpm,dark,chaos,space; juce::ComboBox key;
 juce::Label bpmL{"","BPM"},keyL{"","KEY"},darkL{"","DARK"},chaosL{"","CHAOS"},spaceL{"","SPACE"},status{"","8 BARS - ARP + SYNTH + LEAD"};
 using SA=juce::AudioProcessorValueTreeState::SliderAttachment; using BA=juce::AudioProcessorValueTreeState::ButtonAttachment; using CA=juce::AudioProcessorValueTreeState::ComboBoxAttachment;
 std::unique_ptr<SA> aBpm,aDark,aChaos,aSpace; std::unique_ptr<BA> aArp,aSynth,aLead; std::unique_ptr<CA> aKey;
 std::unique_ptr<juce::FileChooser> chooser;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ArphexEditor)
};
