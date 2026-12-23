#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

namespace arphex {
constexpr double pi = 3.14159265358979323846;
struct Note { int pitch=60; float start=0, length=0.25f, velocity=0.8f; };
struct Pattern { std::array<Note, 192> notes{}; int count=0; int bars=8; float bpm=140; int root=5; bool minor=true; };
enum class Wave { sine, triangle, saw, square, pulse };
struct Patch { const char* name; Wave a,b; float mix, detune, cutoff, attack, decay, sustain, release, drive, space; int octave; };
inline constexpr std::array<Patch, 18> patches {{
 {"Obsidian Pulse",Wave::pulse,Wave::saw,.30f,9,2600,.008f,.17f,.38f,.17f,1.3f,.23f,0},
 {"Glass Venom",Wave::triangle,Wave::sine,.48f,5,5400,.003f,.13f,.20f,.30f,1.0f,.45f,1},
 {"Night Relay",Wave::square,Wave::triangle,.35f,13,1700,.012f,.28f,.42f,.20f,1.8f,.28f,0},
 {"Phantom Keys",Wave::sine,Wave::triangle,.45f,3,6400,.004f,.39f,.08f,.42f,1.0f,.48f,1},
 {"Acid Circuit",Wave::saw,Wave::pulse,.52f,15,3800,.002f,.11f,.30f,.11f,2.2f,.15f,0},
 {"Violet Atmosphere",Wave::saw,Wave::triangle,.42f,18,1500,.32f,.58f,.78f,.75f,1.0f,.48f,0},
 {"Frozen Choir",Wave::triangle,Wave::sine,.5f,11,2200,.24f,.45f,.80f,.9f,1.0f,.60f,1},
 {"Atlanta Haze",Wave::pulse,Wave::triangle,.3f,21,1300,.10f,.35f,.65f,.58f,1.2f,.4f,0},
 {"Chrome Pad",Wave::saw,Wave::saw,.48f,26,3100,.18f,.62f,.72f,.55f,1.1f,.36f,0},
 {"Low Orbit",Wave::sine,Wave::saw,.25f,7,850,.12f,.4f,.70f,.68f,1.4f,.35f,-1},
 {"Rage Signal",Wave::saw,Wave::square,.48f,22,6500,.005f,.22f,.75f,.15f,2.0f,.18f,0},
 {"Chrome Fang",Wave::square,Wave::pulse,.50f,7,4100,.003f,.15f,.60f,.18f,2.5f,.22f,0},
 {"Laser Bloom",Wave::triangle,Wave::saw,.38f,19,8000,.016f,.19f,.55f,.29f,1.3f,.32f,1},
 {"Nocturne",Wave::sine,Wave::pulse,.35f,6,2900,.025f,.24f,.55f,.45f,1.4f,.48f,0},
 {"Distorted Halo",Wave::pulse,Wave::saw,.62f,31,4700,.009f,.35f,.65f,.22f,3.0f,.24f,0},
 {"Sub Cathedral",Wave::sine,Wave::triangle,.35f,4,700,.40f,.70f,.85f,.90f,1.2f,.55f,-1},
 {"Grave Bell",Wave::triangle,Wave::sine,.55f,2,3600,.003f,.55f,.05f,.60f,1.0f,.50f,0},
 {"Void Lead",Wave::saw,Wave::triangle,.30f,8,1800,.04f,.30f,.60f,.35f,1.5f,.42f,0}
}};
inline Pattern generate(int root,bool minor,int mode,int bars,float bpm,float dark,float chaos,uint32_t seed) {
 Pattern p; p.root=root;p.minor=minor;p.bars=bars;p.bpm=bpm;
 std::mt19937 rng(seed); std::uniform_real_distribution<float> u(0,1);
 const int* scale; static constexpr int mi[]={0,2,3,5,7,8,10}, ma[]={0,2,4,5,7,9,11}; scale=minor?mi:ma;
 auto pitch=[&](int degree,int base){while(degree<0){degree+=7;base-=12;} return base+scale[degree%7]+12*(degree/7);};
 auto add=[&](int n,float t,float l,float v){if(p.count<(int)p.notes.size())p.notes[p.count++]={std::clamp(n,36,96),t,l,v};};
 const int base= (dark>.55f?43:55)+root; const int progression[4]={0,5,3,4};
 const int alternate[4]={0,3,5,4}; const int* prog = u(rng)<.5f?progression:alternate;
 std::array<int,8> motif{}; for(int i=0;i<8;i++) motif[i]= (i%4==0)?0:(int)(rng()%3)*2 + ((u(rng)<chaos*.5f)?1:0);
 for(int bar=0;bar<bars;bar++){
   int d=prog[(bar/2)%4]; if(mode==1){ add(pitch(d,base-24),bar*4.f,3.9f,.60f); for(int k: {0,2,4})add(pitch(d+k,base-12),bar*4.f,3.8f,.50f); if(u(rng)>.3f)add(pitch(d+7,base),bar*4.f+2,1.7f,.33f); }
   else if(mode==0){int steps=8; float step=4.f/steps; for(int i=0;i<steps;i++){if(u(rng)<dark*.45f && i%2==1)continue; if(i%4!=0 && u(rng)<chaos*.24f)continue;int m=motif[i%8]; if(u(rng)<chaos*.32f)m=int(rng()%9);add(pitch(d+m,base),bar*4.f+i*step,step*(.55f+u(rng)*.35f),.58f+u(rng)*.30f);}}
   else {for(int i=0;i<4;i++){if(u(rng)<.35f+dark*.35f)continue;int m=motif[(i+(bar%2)*4)%8];if(u(rng)<chaos*.4f)m=int(rng()%8);add(pitch(d+m,base+12-(dark>.7f?12:0)),bar*4.f+i+(i%2?.0f:0),.48f+u(rng)*.46f,.65f+u(rng)*.26f);}}
 }
 std::sort(p.notes.begin(),p.notes.begin()+p.count,[](auto a,auto b){return a.start<b.start;}); return p;
}
inline float polyblep(float t,float dt){ if(t<dt){t/=dt;return t+t-t*t-1;}if(t>1-dt){t=(t-1)/dt;return t*t+t+t+1;}return 0; }
inline float osc(Wave w,float p,float dt){ switch(w){case Wave::sine:return std::sin(float(2*pi)*p);case Wave::triangle:return 1-4*std::abs(p-.5f);case Wave::saw:return 2*p-1-polyblep(p,dt);case Wave::square:case Wave::pulse:{float duty=w==Wave::square?.5f:.27f;float q=p-duty;if(q<0)q+=1;return (p<duty?1.f:-1.f)+polyblep(p,dt)-polyblep(q,dt);}}return 0; }
struct Renderer {
 struct Voice { bool active=false; float phaseA=0,phaseB=0,filter=0; double age=0,duration=0; float f=0,v=0,pan=0; };
 std::array<Voice,32> voices{}; Pattern p{}; Patch patch=patches[0]; double sr=44100; int next=0; int64_t frame=0; std::vector<float> dl,dr; size_t di=0; float wet=.3f; bool loop=true;
 void prepare(double rate){sr=rate;dl.assign(size_t(rate*2)+1,0);dr=dl;}
 void reset(const Pattern& pattern,const Patch& sound,float space,bool repeat){p=pattern;patch=sound;wet=std::clamp(space*sound.space*1.6f,0.f,.65f);loop=repeat;next=0;frame=0;voices={};di=0;std::fill(dl.begin(),dl.end(),0);std::fill(dr.begin(),dr.end(),0);}
 void trigger(Note n){auto it=std::find_if(voices.begin(),voices.end(),[](auto& v){return !v.active;}); if(it==voices.end())it=std::max_element(voices.begin(),voices.end(),[](auto&a,auto&b){return a.age<b.age;}); *it={};it->active=true;it->duration=n.length*60.0/p.bpm;it->f=440*std::pow(2.f,(n.pitch-69.f)/12);it->v=n.velocity;it->pan=((n.pitch%7)-3)*.10f;}
 float envAt(double a){if(a<patch.attack)return float(a/std::max(.001f,patch.attack));a-=patch.attack;return patch.sustain+(1-patch.sustain)*std::max(0.f,1.f-float(a)/std::max(.001f,patch.decay));}
 void sample(float& l,float& r){l=r=0;double beat=frame/sr*p.bpm/60.0;if(loop&&beat>=p.bars*4){frame=0;next=0;beat=0;}while(next<p.count&&p.notes[next].start<=beat+1e-8)trigger(p.notes[next++]);
 float cut=1-std::exp(-float(2*pi)*std::min(patch.cutoff,float(sr*.40))/float(sr));
 for(auto&v:voices){if(!v.active)continue;float e=envAt(v.age);if(v.age>=v.duration){e=envAt(v.duration)*std::max(0.f,1.f-float((v.age-v.duration)/std::max(.001f,patch.release)));if(e<=0){v.active=false;continue;}}
 float da=std::min(.45f,v.f/float(sr)),db=std::min(.45f,da*std::pow(2.f,patch.detune/1200.f+patch.octave));float raw=osc(patch.a,v.phaseA,da)*(1-patch.mix)+osc(patch.b,v.phaseB,db)*patch.mix;v.phaseA+=da;v.phaseA-=std::floor(v.phaseA);v.phaseB+=db;v.phaseB-=std::floor(v.phaseB);v.filter+=cut*(raw-v.filter);float x=std::tanh(v.filter*patch.drive)*e*v.v*.21f;l+=x*(1-v.pan);r+=x*(1+v.pan);v.age+=1/sr;}
 if(!dl.empty()){size_t d=std::min(dl.size()-1,size_t(sr*60/p.bpm*.75));size_t ix=(di+dl.size()-d)%dl.size();float a=dl[ix],b=dr[ix];dl[di]=l+b*.30f;dr[di]=r+a*.30f;di=(di+1)%dl.size();l+=a*wet;r+=b*wet;}l=std::tanh(l);r=std::tanh(r);++frame;
 }
};
}
