#include "PluginEditor.h"
using namespace juce;
ArphexEditor::ArphexEditor(ArphexProcessor&p):AudioProcessorEditor(&p),proc(p){
 setSize(1100,680); setResizable(true,true); setResizeLimits(800,500,1600,1000);
 auto styleBtn=[this](TextButton&b,Colour c){b.setColour(TextButton::buttonColourId,c);b.setColour(TextButton::textColourOffId,Colours::white);addAndMakeVisible(b);};
 styleBtn(gen,Colour(0xff7b2ff7)); styleBtn(play,Colour(0xff2a1a4a)); styleBtn(expWav,Colour(0xff2a1a4a)); styleBtn(expMidi,Colour(0xff2a1a4a));
 for(auto*b:{&arp,&synth,&lead}){styleBtn(*b,Colour(0xff3b1d6e));b->setClickingTogglesState(true);}
 for(auto*s:{&bpm,&dark,&chaos,&space}){s->setSliderStyle(Slider::RotaryHorizontalVerticalDrag);s->setTextBoxStyle(Slider::TextBoxBelow,false,70,20);addAndMakeVisible(*s);}
 for(auto*l:{&bpmL,&keyL,&darkL,&chaosL,&spaceL,&status}){l->setColour(Label::textColourId,Colours::white);l->setJustificationType(Justification::centred);addAndMakeVisible(*l);}
 key.addItemList(StringArray{"C min","C# min","D min","D# min","E min","F min","F# min","G min","G# min","A min","A# min","B min"},1); addAndMakeVisible(key);
 aBpm=std::make_unique<SA>(proc.apvts,"bpm",bpm); aDark=std::make_unique<SA>(proc.apvts,"dark",dark);
 aChaos=std::make_unique<SA>(proc.apvts,"chaos",chaos); aSpace=std::make_unique<SA>(proc.apvts,"space",space);
 aArp=std::make_unique<BA>(proc.apvts,"arp",arp); aSynth=std::make_unique<BA>(proc.apvts,"synth",synth); aLead=std::make_unique<BA>(proc.apvts,"lead",lead);
 aKey=std::make_unique<CA>(proc.apvts,"root",key);
 gen.onClick=[this]{proc.generateNew();proc.setPlaying(true);play.setButtonText("STOP");status.setText("Generated - seed "+String(proc.getSeed()),dontSendNotification);repaint();};
 play.onClick=[this]{bool np=!proc.isPlaying();proc.setPlaying(np);play.setButtonText(np?"STOP":"PLAY");};
 expWav.onClick=[this]{chooser=std::make_unique<FileChooser>("Export 8 bars WAV",File::getSpecialLocation(File::userDocumentsDirectory),"*.wav");
  chooser->launchAsync(FileBrowserComponent::saveMode|FileBrowserComponent::canSelectFiles,[this](const FileChooser&fc){auto f=fc.getResult(); if(f!=File{}) status.setText(proc.exportWav(f.withFileExtension("wav"))?"WAV exported":"Export failed",dontSendNotification);});};
 expMidi.onClick=[this]{chooser=std::make_unique<FileChooser>("Export MIDI",File::getSpecialLocation(File::userDocumentsDirectory),"*.mid");
  chooser->launchAsync(FileBrowserComponent::saveMode|FileBrowserComponent::canSelectFiles,[this](const FileChooser&fc){auto f=fc.getResult(); if(f!=File{}) status.setText(proc.exportMidi(f.withFileExtension("mid"))?"MIDI exported":"Export failed",dontSendNotification);});};
 startTimerHz(10);
}
ArphexEditor::~ArphexEditor(){}
void ArphexEditor::timerCallback(){repaint();}
void ArphexEditor::paint(Graphics&g){
 g.fillAll(Colour(0xff0d0618));
 ColourGradient grad(Colour(0xff2a1052),0,0,Colour(0xff05030a),(float)getWidth(),(float)getHeight(),false); g.setGradientFill(grad); g.fillRect(getLocalBounds());
 g.setColour(Colours::white); g.setFont(Font(52,Font::bold)); g.drawText("A R P H E X",30,20,500,60,Justification::left);
 g.setFont(16); g.setColour(Colour(0xffc9a7ff)); g.drawText("ARP + SYNTH + LEAD GENERATOR - 8 BARS",34,82,600,24,Justification::left);
 // piano roll
 auto roll=Rectangle<int>(40,150,getWidth()-80,260); g.setColour(Colour(0xcc160a2e)); g.fillRoundedRectangle(roll.toFloat(),14);
 g.setColour(Colour(0x44ffffff)); for(int i=0;i<=8;i++) g.drawVerticalLine(roll.getX()+i*roll.getWidth()/8,roll.getY(),roll.getBottom());
 for(auto&n:proc.getNotes()){ float x=roll.getX()+n.startStep/128.f*roll.getWidth(); float w=jmax(3.f,n.lengthSteps/128.f*roll.getWidth());
  float y=roll.getBottom()- (n.midi-40)/50.f*roll.getHeight();
  g.setColour(n.layer==0?Colour(0xffb388ff):n.layer==1?Colour(0xff7b2ff7):Colour(0xffff5ca8));
  g.fillRoundedRectangle(x,y-3,w,6,3); }
}
void ArphexEditor::resized(){
 int w=getWidth();
 bpmL.setBounds(60,430,100,20); bpm.setBounds(50,450,120,110);
 keyL.setBounds(200,430,140,20); key.setBounds(200,470,140,36);
 darkL.setBounds(380,430,100,20); dark.setBounds(370,450,120,110);
 chaosL.setBounds(520,430,100,20); chaos.setBounds(510,450,120,110);
 spaceL.setBounds(660,430,100,20); space.setBounds(650,450,120,110);
 gen.setBounds(w-260,440,220,64); play.setBounds(w-260,515,105,44);
 arp.setBounds(60,575,110,40); synth.setBounds(185,575,110,40); lead.setBounds(310,575,110,40);
 expWav.setBounds(450,575,170,44); expMidi.setBounds(635,575,170,44);
 status.setBounds(40,getHeight()-42,w-80,26);
}
