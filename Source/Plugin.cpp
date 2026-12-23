#include <JuceHeader.h>
#include "Engine.h"
using namespace arphex;
namespace { const auto bg=juce::Colour(0xff0d0a14), panel=juce::Colour(0xff1a1426), line=juce::Colour(0xff3a2a55), purple=juce::Colour(0xffa78bfa), violet=juce::Colour(0xff7c3aed), white=juce::Colour(0xffeeeaf9), muted=juce::Colour(0xff9a8fb5);
const juce::Colour layerCol[3]={juce::Colour(0xffa78bfa),juce::Colour(0xff6d28d9),juce::Colour(0xfff0abfc)}; }
class Processor final: public juce::AudioProcessor {
public:
 Processor():AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)){regenerate();}
 juce::SpinLock lock; std::array<Pattern,3> patterns; int root=7,bars=8; bool minor=true;
 float bpm=112.f,dark=.92f,chaos=.20f,space=.55f; uint32_t seed=1511;
 std::array<int,3> preset{0,5,17}; std::array<bool,3> enabled{true,true,true};
 std::atomic<bool> playing{false}; std::atomic<int> version{0}; std::atomic<float> position{0},volume{.8f};
 std::array<Renderer,3> renderers; int seen=-1; bool wasPlaying=false;
 void regenerate(){ std::array<Pattern,3> next; for(int m=0;m<3;m++) next[(size_t)m]=generate(root,minor,m,bars,bpm,dark,chaos,seed+(uint32_t)m*7919);
   const juce::SpinLock::ScopedLockType g(lock); patterns=next; ++version; }
 void newMelody(){seed=(uint32_t)juce::Random::getSystemRandom().nextInt();regenerate();}
 void newSound(){ for(int m=0;m<3;m++){int off=1+juce::Random::getSystemRandom().nextInt(5); preset[(size_t)m]=(preset[(size_t)m]+off)%18;} ++version; }
 void generateAll(){newSound();newMelody();}
 std::array<Pattern,3> snapshot(){const juce::SpinLock::ScopedLockType g(lock);return patterns;}
 void prepareToPlay(double sr,int) override {for(auto&r:renderers)r.prepare(sr);seen=-1;wasPlaying=false;}
 void releaseResources() override {}
 bool isBusesLayoutSupported(const BusesLayout& l)const override{return l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();}
 void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& midi) override {juce::ScopedNoDenormals no;b.clear();midi.clear();
  if(!playing.load()){wasPlaying=false;position=0;return;}
  if(!wasPlaying||seen!=version.load()){const juce::SpinLock::ScopedTryLockType g(lock);if(!g.isLocked())return;
   for(int m=0;m<3;m++)renderers[(size_t)m].reset(patterns[(size_t)m],patches[(size_t)preset[(size_t)m]],space,true);
   seen=version.load();wasPlaying=true;}
  float gain=volume.load();
  for(int i=0;i<b.getNumSamples();++i){float L=0,R=0;for(int m=0;m<3;m++){float l,r;renderers[(size_t)m].sample(l,r);if(enabled[(size_t)m]){L+=l;R+=r;}}
   b.setSample(0,i,std::tanh(L)*gain); if(b.getNumChannels()>1)b.setSample(1,i,std::tanh(R)*gain);}
  position=float(renderers[0].frame/renderers[0].sr*renderers[0].p.bpm/60.0/(renderers[0].p.bars*4));}
 const juce::String getName()const override{return "ARPHEX";} bool acceptsMidi()const override{return false;}bool producesMidi()const override{return false;}bool isMidiEffect()const override{return false;}double getTailLengthSeconds()const override{return 2;}int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}void setCurrentProgram(int)override{} const juce::String getProgramName(int)override{return "Dark Default";}void changeProgramName(int,const juce::String&)override{} bool hasEditor()const override{return true;} juce::AudioProcessorEditor* createEditor()override;
 void getStateInformation(juce::MemoryBlock& b)override{juce::ValueTree t("ARPHEX");t.setProperty("root",root,nullptr);t.setProperty("bars",bars,nullptr);t.setProperty("minor",minor,nullptr);t.setProperty("bpm",bpm,nullptr);t.setProperty("dark",dark,nullptr);t.setProperty("chaos",chaos,nullptr);t.setProperty("space",space,nullptr);t.setProperty("seed",(juce::int64)seed,nullptr);
  for(int m=0;m<3;m++){t.setProperty("preset"+juce::String(m),preset[(size_t)m],nullptr);t.setProperty("on"+juce::String(m),enabled[(size_t)m],nullptr);}
  juce::MemoryOutputStream s(b,false);t.writeToStream(s);}
 void setStateInformation(const void* data,int bytes)override{auto t=juce::ValueTree::readFromData(data,(size_t)bytes);if(!t.hasType("ARPHEX"))return;
  root=juce::jlimit(0,11,(int)t.getProperty("root",7));bars=(int)t.getProperty("bars",8)==4?4:8;minor=(bool)t.getProperty("minor",true);
  bpm=juce::jlimit(60.f,200.f,(float)t.getProperty("bpm",112.f));dark=juce::jlimit(0.f,1.f,(float)t.getProperty("dark",.92f));
  chaos=juce::jlimit(0.f,1.f,(float)t.getProperty("chaos",.2f));space=juce::jlimit(0.f,1.f,(float)t.getProperty("space",.55f));
  seed=(uint32_t)(juce::int64)t.getProperty("seed",1511);
  for(int m=0;m<3;m++){preset[(size_t)m]=juce::jlimit(0,17,(int)t.getProperty("preset"+juce::String(m),preset[(size_t)m]));enabled[(size_t)m]=(bool)t.getProperty("on"+juce::String(m),true);}
  regenerate();}
};
class Editor final:public juce::AudioProcessorEditor,private juce::Timer{
 Processor& p; juce::LookAndFeel_V4 lf;
 juce::TextButton all{"GENERATE ALL"},melody{"NEW MELODY"},sound{"NEW SOUND"},play{"PLAY LOOP"},wav{"WAV"},midi{"MIDI"},mp3{"MP3"};
 std::array<juce::TextButton,3> layerBtn; std::array<juce::ComboBox,3> presetBox;
 juce::ComboBox keys,scales,lengths; juce::Slider tempo,darkness,chaos,space,volume;
 std::unique_ptr<juce::FileChooser> chooser; juce::Label status; std::array<juce::Label,12> labels;
 void label(int i,juce::String s){auto&l=labels[(size_t)i];l.setText(s,juce::dontSendNotification);l.setColour(juce::Label::textColourId,muted);l.setFont(juce::Font(11.f,juce::Font::bold));addAndMakeVisible(l);}
 void button(juce::TextButton&b,bool primary=false){addAndMakeVisible(b);b.setColour(juce::TextButton::buttonColourId,primary?violet:juce::Colour(0xff2a1f3f));b.setColour(juce::TextButton::textColourOffId,white);}
 void combo(juce::ComboBox&b){addAndMakeVisible(b);b.setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff241a38));b.setColour(juce::ComboBox::outlineColourId,line);b.setColour(juce::ComboBox::textColourId,white);}
 void slider(juce::Slider&s,double lo,double hi,double val){addAndMakeVisible(s);s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,64,20);s.setRange(lo,hi,1);s.setValue(val,juce::dontSendNotification);s.setColour(juce::Slider::rotarySliderFillColourId,purple);s.setColour(juce::Slider::rotarySliderOutlineColourId,line);s.setColour(juce::Slider::thumbColourId,white);s.setColour(juce::Slider::textBoxTextColourId,white);s.setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);}
 void syncPresets(){for(int m=0;m<3;m++)presetBox[(size_t)m].setSelectedId(p.preset[(size_t)m]+1,juce::dontSendNotification);}
 void syncLayers(){const char* n[3]={"ARP","SYNTH","LEAD"};for(int m=0;m<3;m++){layerBtn[(size_t)m].setButtonText(juce::String(n[m])+(p.enabled[(size_t)m]?"  ON":"  OFF"));layerBtn[(size_t)m].setColour(juce::TextButton::buttonColourId,p.enabled[(size_t)m]?violet:juce::Colour(0xff241a38));}}
 void msg(juce::String s){status.setText(s,juce::dontSendNotification);}
 void exportFile(int format){if(chooser)return;auto ext=format==0?".wav":format==1?".mid":".mp3";
  chooser=std::make_unique<juce::FileChooser>("Export ARPHEX",juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(juce::String("ARPHEX-8bars")+ext),juce::String("*")+ext);
  juce::Component::SafePointer<Editor> safe(this);
  chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,
   [safe,format,ext](const juce::FileChooser&f){if(safe==nullptr)return;auto path=f.getResult();if(path!=juce::File())safe->writeExport(path.withFileExtension(ext),format);
    juce::MessageManager::callAsync([safe]{if(safe!=nullptr)safe->chooser.reset();});});}
 void writeExport(juce::File target,int format){auto pats=p.snapshot();auto presets=p.preset;auto on=p.enabled;float fx=p.space,gain=p.volume.load();msg("Exporting...");
  juce::Component::SafePointer<Editor> safe(this);
  juce::Thread::launch([safe,target,format,pats,presets,on,fx,gain]{bool ok=false;juce::String result;
   if(format==1){juce::MidiFile mf;mf.setTicksPerQuarterNote(960);
    for(int m=0;m<3;m++){if(!on[(size_t)m])continue;juce::MidiMessageSequence seq;auto tm=juce::MidiMessage::tempoMetaEvent((int)(60000000/pats[(size_t)m].bpm));tm.setTimeStamp(0);seq.addEvent(tm);
     for(int i=0;i<pats[(size_t)m].count;i++){auto n=pats[(size_t)m].notes[(size_t)i];auto onm=juce::MidiMessage::noteOn(m+1,n.pitch,n.velocity);onm.setTimeStamp(n.start*960);seq.addEvent(onm);auto off=juce::MidiMessage::noteOff(m+1,n.pitch);off.setTimeStamp((n.start+n.length)*960);seq.addEvent(off);}
     seq.updateMatchedPairs();mf.addTrack(seq);}
    target.deleteFile();juce::FileOutputStream stream(target);ok=stream.openedOk()&&mf.writeTo(stream);}
   else{auto dest=format==0?target:juce::File::createTempFile(".wav");dest.deleteFile();
    auto stream=std::unique_ptr<juce::OutputStream>(dest.createOutputStream());
    if(stream){juce::WavAudioFormat wf;auto writer=std::unique_ptr<juce::AudioFormatWriter>(wf.createWriterFor(stream.get(),44100,2,24,{},0));
     if(writer){stream.release();std::array<Renderer,3> eng;for(int m=0;m<3;m++){eng[(size_t)m].prepare(44100);eng[(size_t)m].reset(pats[(size_t)m],patches[(size_t)presets[(size_t)m]],fx,false);}
      int frames=(int)(44100*(pats[0].bars*4*60.0/pats[0].bpm+2));juce::AudioBuffer<float> buffer(2,512);ok=true;
      for(int done=0;done<frames;){int count=std::min(512,frames-done);
       for(int i=0;i<count;i++){float L=0,R=0;for(int m=0;m<3;m++){float l,r;eng[(size_t)m].sample(l,r);if(on[(size_t)m]){L+=l;R+=r;}}buffer.setSample(0,i,std::tanh(L)*gain);buffer.setSample(1,i,std::tanh(R)*gain);}
       if(!writer->writeFromAudioSampleBuffer(buffer,0,count)){ok=false;break;}done+=count;}writer.reset();}}
    if(format==2){if(ok){juce::ChildProcess proc;juce::StringArray args{"ffmpeg","-nostdin","-y","-i",dest.getFullPathName(),"-codec:a","libmp3lame","-b:a","320k",target.getFullPathName()};
      ok=proc.start(args);if(ok){proc.readAllProcessOutput();ok=proc.waitForProcessToFinish(30000)&&proc.getExitCode()==0;}
      if(!ok)result="MP3 needs FFmpeg in PATH - use WAV.";}dest.deleteFile();}}
   if(result.isEmpty())result=ok?"Exported: "+target.getFileName():"Export failed.";
   juce::MessageManager::callAsync([safe,result]{if(safe!=nullptr)safe->msg(result);});});}
public:
 Editor(Processor&proc):AudioProcessorEditor(proc),p(proc){setLookAndFeel(&lf);
  lf.setColour(juce::PopupMenu::backgroundColourId,panel);lf.setColour(juce::PopupMenu::textColourId,white);lf.setColour(juce::PopupMenu::highlightedBackgroundColourId,violet);
  setSize(1080,700);setResizable(true,true);setResizeLimits(900,620,1600,1050);
  for(auto*b:{&all,&melody,&sound,&play,&wav,&midi,&mp3})button(*b,b==&all);
  for(int m=0;m<3;m++){button(layerBtn[(size_t)m]);combo(presetBox[(size_t)m]);for(int i=0;i<(int)patches.size();i++)presetBox[(size_t)m].addItem(patches[(size_t)i].name,i+1);}
  for(auto*c:{&keys,&scales,&lengths})combo(*c);
  keys.addItemList({"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"},1);scales.addItemList({"MINOR","MAJOR"},1);lengths.addItemList({"4 BARS","8 BARS"},1);
  keys.setSelectedId(p.root+1);scales.setSelectedId(p.minor?1:2);lengths.setSelectedId(p.bars==4?1:2);syncPresets();syncLayers();
  slider(tempo,60,200,p.bpm);slider(darkness,0,100,p.dark*100);slider(chaos,0,100,p.chaos*100);slider(space,0,100,p.space*100);slider(volume,0,100,p.volume.load()*100);
  const char* names[]={"ROOT","SCALE","LENGTH","ARP SOUND","SYNTH SOUND","LEAD SOUND","TEMPO / BPM","DARKNESS","CHAOS","SPACE","OUTPUT","LAYERS"};
  for(int i=0;i<12;i++)label(i,names[i]);
  status.setColour(juce::Label::textColourId,muted);status.setFont(juce::Font(12.f));addAndMakeVisible(status);msg("READY  /  DARK ALGORITHMIC ENGINE  /  NO AI");
  all.onClick=[this]{p.generateAll();syncPresets();repaint();};melody.onClick=[this]{p.newMelody();repaint();};sound.onClick=[this]{p.newSound();syncPresets();};
  play.onClick=[this]{p.playing=!p.playing.load();play.setButtonText(p.playing?"STOP":"PLAY LOOP");};
  for(int m=0;m<3;m++){layerBtn[(size_t)m].onClick=[this,m]{p.enabled[(size_t)m]=!p.enabled[(size_t)m];syncLayers();repaint();};
   presetBox[(size_t)m].onChange=[this,m]{p.preset[(size_t)m]=presetBox[(size_t)m].getSelectedId()-1;++p.version;};}
  keys.onChange=[this]{p.root=keys.getSelectedId()-1;p.regenerate();};scales.onChange=[this]{p.minor=scales.getSelectedId()==1;p.regenerate();};
  lengths.onChange=[this]{p.bars=lengths.getSelectedId()==1?4:8;p.regenerate();};
  tempo.onValueChange=[this]{p.bpm=(float)tempo.getValue();p.regenerate();};
  darkness.onValueChange=[this]{p.dark=(float)darkness.getValue()/100;p.regenerate();};
  chaos.onValueChange=[this]{p.chaos=(float)chaos.getValue()/100;p.regenerate();};
  space.onValueChange=[this]{p.space=(float)space.getValue()/100;++p.version;};
  volume.onValueChange=[this]{p.volume=(float)volume.getValue()/100;};
  wav.onClick=[this]{exportFile(0);};midi.onClick=[this]{exportFile(1);};mp3.onClick=[this]{exportFile(2);};startTimerHz(30);}
 ~Editor()override{stopTimer();setLookAndFeel(nullptr);}
 void timerCallback()override{repaint();}
 void paint(juce::Graphics&g)override{float w=(float)getWidth(),h=(float)getHeight();
  g.setGradientFill(juce::ColourGradient(juce::Colour(0xff241040),0,0,bg,w,h,false));g.fillAll();
  g.setColour(white);g.setFont(juce::Font(34.f,juce::Font::bold));g.drawText("ARPHEX",24,14,260,44,juce::Justification::centredLeft);
  g.setColour(purple);g.setFont(juce::Font(11.f,juce::Font::bold));g.drawText("HEX AUDIO   /   DARK ARP + SYNTH + LEAD GENERATOR",26,56,420,17,juce::Justification::centredLeft);
  g.setColour(muted);g.drawText("V2   /   OWN ALGORITHM   /   OFFLINE",getWidth()-325,23,300,20,juce::Justification::centredRight);
  auto section=[&](juce::Rectangle<float>r){g.setColour(panel.withAlpha(.92f));g.fillRoundedRectangle(r,14);g.setColour(line);g.drawRoundedRectangle(r,14,1);};
  section({20,84,w-40,92});section({20,188,w-40,h-425});section({20,h-225,w-40,150});
  auto roll=juce::Rectangle<float>(62,222,w-88,h-460);
  g.setColour(muted);g.setFont(juce::Font(12.f,juce::Font::bold));g.drawText("PIANO ROLL  /  ARP + SYNTH + LEAD",34,194,340,23,juce::Justification::centredLeft);
  auto pats=p.snapshot();int lo=127,hi=0;
  for(int m=0;m<3;m++)for(int i=0;i<pats[(size_t)m].count;i++){lo=std::min(lo,pats[(size_t)m].notes[(size_t)i].pitch);hi=std::max(hi,pats[(size_t)m].notes[(size_t)i].pitch);}
  if(hi<lo){lo=36;hi=72;}lo-=2;hi+=2;float dy=roll.getHeight()/std::max(1,hi-lo+1);
  for(int j=lo;j<=hi;j++){float y=roll.getY()+(hi-j)*dy;bool black=(j%12==1||j%12==3||j%12==6||j%12==8||j%12==10);
   g.setColour(black?juce::Colour(0xff140f20):juce::Colour(0xff1f1830));g.fillRect(roll.getX(),y,roll.getWidth(),dy);
   if(j%12==0){g.setColour(muted);g.setFont(9.f);g.drawText("C"+juce::String(j/12-1),28,(int)y,26,(int)std::max(10.f,dy),juce::Justification::centredRight);}}
  for(int i=0;i<=pats[0].bars*4;i++){float x=roll.getX()+roll.getWidth()*i/(pats[0].bars*4);g.setColour(i%4==0?juce::Colour(0xff6d4fa1):line);g.drawVerticalLine((int)x,roll.getY(),roll.getBottom());}
  for(int m=0;m<3;m++){if(!p.enabled[(size_t)m])continue;for(int i=0;i<pats[(size_t)m].count;i++){auto n=pats[(size_t)m].notes[(size_t)i];
   float x=roll.getX()+roll.getWidth()*n.start/(pats[0].bars*4),y=roll.getY()+(hi-n.pitch)*dy;
   g.setColour(layerCol[m].withAlpha(.45f+n.velocity*.5f));
   g.fillRoundedRectangle(x+1,y+1,std::max(2.f,roll.getWidth()*n.length/(pats[0].bars*4)-2),std::max(2.f,dy-2),2);}}
  if(p.playing){g.setColour(white);g.drawVerticalLine((int)(roll.getX()+roll.getWidth()*std::clamp(p.position.load(),0.f,1.f)),roll.getY(),roll.getBottom());}}
 void resized()override{int w=getWidth(),h=getHeight();int cw=(w-76)/6;
  for(int i=0;i<6;i++)labels[(size_t)i].setBounds(32+i*cw,93,cw-8,20);
  keys.setBounds(32,116,cw-10,34);scales.setBounds(32+cw,116,cw-10,34);lengths.setBounds(32+2*cw,116,cw-10,34);
  for(int m=0;m<3;m++)presetBox[(size_t)m].setBounds(32+(3+m)*cw,116,cw-10,34);
  int zone=(w-64)/6;juce::Slider* knobs[]={&tempo,&darkness,&chaos,&space,&volume};
  for(int i=0;i<5;i++){int x=32+i*zone;labels[(size_t)(i+6)].setBounds(x,h-216,zone,20);labels[(size_t)(i+6)].setJustificationType(juce::Justification::centred);knobs[i]->setBounds(x+zone/2-50,h-194,100,100);}
  labels[11].setBounds(32+5*zone,h-216,zone,20);labels[11].setJustificationType(juce::Justification::centred);
  for(int m=0;m<3;m++)layerBtn[(size_t)m].setBounds(32+5*zone+10,h-190+m*36,zone-20,30);
  int y=h-62;all.setBounds(20,y,190,42);melody.setBounds(219,y,130,42);sound.setBounds(358,y,125,42);play.setBounds(492,y,115,42);
  wav.setBounds(w-215,y,60,42);midi.setBounds(w-148,y,65,42);mp3.setBounds(w-76,y,56,42);status.setBounds(20,h-20,w-40,18);}
};
juce::AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor();}
