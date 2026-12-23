#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
using namespace juce;
ArphexProcessor::ArphexProcessor():AudioProcessor(BusesProperties().withOutput("Output",AudioChannelSet::stereo(),true)),apvts(*this,nullptr,"PARAMS",createLayout()){
 for(auto id:{"bpm","root","dark","chaos","space","arp","synth","lead"}) apvts.addParameterListener(id,this);
 buildNotes();
}
ArphexProcessor::~ArphexProcessor(){}
AudioProcessorValueTreeState::ParameterLayout ArphexProcessor::createLayout(){
 std::vector<std::unique_ptr<RangedAudioParameter>> p;
 p.push_back(std::make_unique<AudioParameterFloat>("bpm","BPM",70.f,160.f,112.f));
 p.push_back(std::make_unique<AudioParameterChoice>("root","Key",StringArray{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"},7));
 p.push_back(std::make_unique<AudioParameterFloat>("dark","DARK",0.f,1.f,0.92f));
 p.push_back(std::make_unique<AudioParameterFloat>("chaos","CHAOS",0.f,1.f,0.20f));
 p.push_back(std::make_unique<AudioParameterFloat>("space","SPACE",0.f,1.f,0.65f));
 p.push_back(std::make_unique<AudioParameterBool>("arp","ARP",true));
 p.push_back(std::make_unique<AudioParameterBool>("synth","SYNTH",true));
 p.push_back(std::make_unique<AudioParameterBool>("lead","LEAD",true));
 return {p.begin(),p.end()};
}
void ArphexProcessor::parameterChanged(const String& id,float){ if(id=="bpm")return; buildNotes(); }
void ArphexProcessor::generateNew(){ seed=(int)(Time::currentTimeMillis()%1000000)+1; buildNotes(); samplePos=0; }
void ArphexProcessor::buildNotes(){
 notes.clear(); Random r(seed);
 int root=(int)apvts.getRawParameterValue("root")->load(); // default G
 int base=36+root; // low register, default G2
 float chaos=apvts.getRawParameterValue("chaos")->load();
 float dark=apvts.getRawParameterValue("dark")->load();
 // dark minor progression i - VI - iv - V (like dark demo Gm-Eb-Cm-D), 2 bars each
 int prog[4]={0,8,5,7}; int third[4]={3,4,3,4};
 int scale[7]={0,2,3,5,7,8,10};
 for(int bar=0;bar<8;bar++){
  int ci=(bar/2)%4; int chordRoot=base+prog[ci];
  // heavy low pad + sub, whole bar
  notes.push_back({bar*16,16,chordRoot-12,1,0.65f});
  for(int t:{0,7,12}) notes.push_back({bar*16,16,chordRoot+t,1,0.42f});
  notes.push_back({bar*16,16,chordRoot+third[ci],1,0.34f});
  // sparse arp: 8ths only, low-mid register, many rests, darker = sparser
  int pat[8]={0,2,1,2,0,2,1,0};
  for(int s=0;s<8;s++){
   float skip=0.25f+dark*0.35f-chaos*0.15f;
   if(s%2==1 && r.nextFloat()<skip) continue;
   if(r.nextFloat()<chaos*0.10f) continue;
   int deg=pat[s]; int tones[3]={0,third[ci],7};
   int midi=chordRoot+12+tones[deg%3];
   if(r.nextFloat()<chaos*0.15f) midi=chordRoot+12+scale[r.nextInt(7)];
   notes.push_back({bar*16+s*2,2,midi,0,0.38f+0.18f*r.nextFloat()});
  }
  // lead: very sparse, low, soft, 1-2 notes every other bar
  if(bar%2==0){
   notes.push_back({bar*16+4,6,chordRoot+12+7,2,0.42f});
   if(r.nextFloat()>dark*0.5f) notes.push_back({bar*16+10,4,chordRoot+12+third[ci],2,0.36f});
  }
 }
}
void ArphexProcessor::prepareToPlay(double sr,int){sampleRate=sr; delayL.assign((size_t)(sr*0.75),0); delayR.assign((size_t)(sr*0.75),0); delayPos=0;}
void ArphexProcessor::releaseResources(){}
bool ArphexProcessor::isBusesLayoutSupported(const BusesLayout& l) const {return l.getMainOutputChannelSet()==AudioChannelSet::stereo();}
void ArphexProcessor::processBlock(AudioBuffer<float>& buf,MidiBuffer& midi){
 ScopedNoDenormals no; buf.clear();
 float bpm=apvts.getRawParameterValue("bpm")->load();
 float dark=apvts.getRawParameterValue("dark")->load();
 float space=apvts.getRawParameterValue("space")->load();
 bool on[3]={apvts.getRawParameterValue("arp")->load()>0.5f,apvts.getRawParameterValue("synth")->load()>0.5f,apvts.getRawParameterValue("lead")->load()>0.5f};
 double stepSamples=sampleRate*60.0/bpm/4.0; long long total=(long long)(stepSamples*128);
 if(!playing) return;
 for(int i=0;i<buf.getNumSamples();i++){
  long long pos=samplePos%total; int step=(int)(pos/stepSamples);
  if(pos%(long long)stepSamples==0 || (samplePos>0 && (int)((samplePos-1)%total/stepSamples)!=step)){
   for(auto&n:notes) if(n.startStep==step && on[n.layer]){
    for(auto&v:voices) if(!v.active){v.active=true;v.phase=0;v.freq=440*std::pow(2.0,(n.midi-69)/12.0);v.amp=n.vel;v.layer=n.layer;v.age=0;
      double len=stepSamples*n.lengthSteps; v.decay=std::exp(-3.0/jmax(1.0,len)); break;}
    midi.addEvent(MidiMessage::noteOn(1,n.midi,n.vel),i);
   }
  }
  float s=0;
  for(auto&v:voices) if(v.active){
   v.phase+=v.freq/sampleRate; double ph=v.phase-std::floor(v.phase);
   double w=0;
   if(v.layer==0) w=std::sin(2*MathConstants<double>::pi*ph)*0.8+std::sin(4*MathConstants<double>::pi*ph)*0.08; // dark arp, little brightness
   else if(v.layer==1) w=std::sin(2*MathConstants<double>::pi*ph)*0.5+std::sin(4*MathConstants<double>::pi*ph)*0.15; // pad
   else w=std::sin(2*MathConstants<double>::pi*ph)*0.55+std::sin(4*MathConstants<double>::pi*ph)*0.05; // soft dark lead
   double env=v.amp*std::pow(v.decay,(double)v.age);
   double att=jmin(1.0,v.age/(sampleRate*0.005)); if(v.layer==1) att=jmin(1.0,v.age/(sampleRate*0.4));
   s+=(float)(w*env*att*(v.layer==1?0.30f:(v.layer==0?0.22f:0.20f)));
   v.age++; if(env<0.001) v.active=false;
  }
  float cutoff=0.05f+(1-dark)*0.38f; lpL+=cutoff*(s-lpL); lpR=lpL;
  float d=0; if(!delayL.empty()){int idx=(delayPos-(int)(sampleRate*60/bpm*0.75)+ (int)delayL.size())%(int)delayL.size(); d=delayL[idx]; delayL[delayPos]=lpL+d*0.35f*space; delayR[delayPos]=lpR+d*0.35f*space; delayPos=(delayPos+1)%(int)delayL.size();}
  float out=std::tanh(lpL+d*0.35f*space);
  buf.setSample(0,i,out*0.8f); if(buf.getNumChannels()>1) buf.setSample(1,i,out*0.8f);
  samplePos++;
 }
}
bool ArphexProcessor::exportWav(const File& f){
 float bpm=apvts.getRawParameterValue("bpm")->load();
 int sr=44100; int total=(int)(sr*60/bpm*32); // 8 bars =32 beats
 AudioBuffer<float> buf(2,total);
 // offline render by temporarily playing through processBlock in chunks
 bool was=playing; playing=true; samplePos=0; prepareToPlay(sr,512);
 for(int off=0;off<total;off+=512){int n=jmin(512,total-off); AudioBuffer<float> chunk(2,n); MidiBuffer m; processBlock(chunk,m);
  for(int c=0;c<2;c++) buf.copyFrom(c,off,chunk,c,0,n);}
 playing=was;
 f.deleteFile(); auto os=f.createOutputStream(); if(!os) return false;
 WavAudioFormat wav; std::unique_ptr<AudioFormatWriter> w(wav.createWriterFor(os.release(),sr,2,24,{},0));
 if(!w) return false; return w->writeFromAudioSampleBuffer(buf,0,total);
}
bool ArphexProcessor::exportMidi(const File& f){
 float bpm=apvts.getRawParameterValue("bpm")->load();
 MidiFile mf; mf.setTicksPerQuarterNote(480);
 MidiMessageSequence seq;
 seq.addEvent(MidiMessage::tempoMetaEvent((int)(60000000/bpm)),0);
 bool on[3]={apvts.getRawParameterValue("arp")->load()>0.5f,apvts.getRawParameterValue("synth")->load()>0.5f,apvts.getRawParameterValue("lead")->load()>0.5f};
 for(auto&n:notes) if(on[n.layer]){double t=n.startStep*120.0; seq.addEvent(MidiMessage::noteOn(n.layer+1,n.midi,n.vel),t); seq.addEvent(MidiMessage::noteOff(n.layer+1,n.midi),t+n.lengthSteps*120.0);}
 seq.updateMatchedPairs(); mf.addTrack(seq);
 f.deleteFile(); auto os=f.createOutputStream(); if(!os) return false; return mf.writeTo(*os);
}
AudioProcessorEditor* ArphexProcessor::createEditor(){return new ArphexEditor(*this);}
void ArphexProcessor::getStateInformation(MemoryBlock& d){auto s=apvts.copyState(); std::unique_ptr<XmlElement> x(s.createXml()); x->setAttribute("seed",seed); copyXmlToBinary(*x,d);}
void ArphexProcessor::setStateInformation(const void* data,int size){auto x=getXmlFromBinary(data,size); if(x){seed=x->getIntAttribute("seed",1511); apvts.replaceState(ValueTree::fromXml(*x)); buildNotes();}}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new ArphexProcessor();}
