// SPDX-License-Identifier: MIT
// Three oscillators + sub + original one-shot -> drive -> filter -> 3-band EQ -> ADSR.
#include "mpc_plugin.h"
#include "dsp/oscillator.h"
#include "dsp/adsr.h"
#include "dsp/wav.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace mpc::dsp;
enum P { Level, Attack, Decay, Sustain, Release, Drop, DropTime, Drive, Harmonics, Cutoff, Click, Glide, Tune,
    Wave1, Osc1, Wave2, Osc2, Oct2, Wave3, Osc3, Oct3, Sub, Layer, LayerTune, Mode, Rate, Mod, ModPitch, Low, Mid, High, Count };
using Values=std::array<float,Count>;
// Appended VST display-only parameter: existing sound indexes and factory values stay fixed.
static constexpr int LampActivity=Count;
static constexpr int LampFrames=17;
struct Preset { const char* name; Values v; };
static constexpr Preset presets[]={
    {"Miami Trunk", {83,2,2200,0,180,14,32,4,2,1600,5,0,0,0,100,0,0,0,0,0,0,0,0,0,0,2,0,0,0,0,0}},
    {"Electro Knock", {78,1,340,0,65,24,20,12,8,5000,35,0,0,0,100,1,22,0,0,0,0,0,10,0,1,2,0,0,0,0,2}},
    {"New Jack Bounce", {78,2,480,0,90,18,20,8,6,3800,22,0,0,0,100,1,16,0,0,0,0,0,8,0,0,2,0,0,1,0,1}},
    {"Golden Crate", {82,4,640,0,140,12,35,12,8,850,10,0,0,0,100,0,12,0,0,0,0,0,6,0,1,2,0,0,1,0,-2}},
    {"Memphis Tape", {75,3,1500,0,160,10,42,40,22,1400,16,0,0,0,100,2,15,0,1,10,0,8,12,0,1,2,0,0,2,0,-1}},
    {"West Coast Low", {80,8,1600,60,190,3,20,2,8,1000,0,55,0,0,100,1,20,0,0,0,0,12,0,0,0,2,0,0,1,0,0}},
    {"Quiet Storm", {78,20,1100,60,280,1,12,0,3,600,0,40,0,0,100,0,8,0,0,0,0,14,0,0,0,2,0,0,0,0,-3}},
    {"Bass Planet", {82,2,3400,0,240,20,60,8,4,2100,12,0,0,0,100,1,12,0,0,0,0,20,4,0,0,2,0,0,2,0,0}},
    {"Dirty South", {78,2,2500,0,250,14,45,30,15,1800,12,0,0,0,100,1,18,0,0,0,0,12,6,0,2,2,0,0,2,0,0}},
    {"Crunk Impact", {72,1,550,0,80,29,20,53,15,6500,40,0,0,0,100,3,28,0,2,12,0,0,22,0,3,2,0,0,0,0,3}},
    {"Houston Crawl", {78,7,3500,38,420,8,45,18,10,1100,3,130,0,0,100,1,15,0,0,0,0,15,0,0,1,2,0,0,2,0,-1}},
    {"Bounce Floor", {77,1,390,0,70,22,18,21,12,4500,30,0,0,0,100,1,22,0,0,0,0,0,18,0,2,2,0,0,0,0,2}},
    {"Future RnB", {77,5,1300,50,160,7,24,5,25,1600,4,65,0,0,100,3,15,0,1,14,12,5,0,0,0,2,8,0,0,0,1}},
    {"Club Chrome", {74,2,720,0,110,20,27,28,32,5800,20,0,0,0,100,2,25,0,3,10,12,0,12,0,2,2,0,0,0,0,3}},
    {"Slow Jam", {80,18,2000,75,350,2,20,0,5,800,0,70,0,0,100,1,12,0,0,0,0,16,0,0,0,2,5,0,1,0,-2}},
    {"Radio Low", {78,6,900,35,150,8,24,12,18,2200,5,25,0,0,100,1,18,0,0,8,12,4,3,0,2,2,0,0,0,0,1}},
    {"Trap Foundation", {80,2,3000,0,240,12,32,26,8,2400,10,0,0,0,100,1,12,0,0,0,0,8,8,0,2,2,0,0,1,0,1}},
    {"Brick Bass", {70,1,2100,12,150,17,26,72,20,4200,22,0,0,0,100,2,30,0,3,15,12,0,12,0,3,2,0,0,0,0,3}},
    {"Cloud Sub", {82,9,4100,25,450,4,40,3,5,950,0,95,0,0,100,1,12,0,0,0,0,20,0,0,0,2,5,0,2,0,-2}},
    {"808 Heart", {80,12,2800,65,300,3,20,8,12,1600,2,95,0,0,100,1,20,0,0,8,12,10,0,0,0,2,10,0,0,0,0}},
    {"Festival Drop", {72,1,900,0,120,36,55,48,28,7500,35,0,0,0,100,2,30,0,3,20,12,0,22,0,3,2,0,0,0,0,4}},
    {"Ratchet Snap", {76,2,390,0,75,22,16,38,22,4000,30,0,0,0,100,1,24,0,0,0,0,0,18,0,2,2,0,0,0,0,2}},
    {"Late Night", {82,25,2600,65,500,2,20,4,6,650,0,110,0,0,100,1,10,0,0,0,0,20,0,0,0,2,5,0,1,0,-3}},
    {"Arena Trap", {72,3,4500,18,320,15,35,58,35,3300,9,45,0,0,100,2,24,0,1,15,12,10,8,0,3,2,0,0,2,0,3}},
    {"Drill Slide", {76,4,3400,65,180,8,24,38,18,2400,7,180,0,0,100,1,18,0,0,10,12,5,4,0,2,2,0,0,1,0,1}},
    {"Rage Core", {65,2,2300,40,120,12,18,90,70,8500,12,55,0,0,100,2,38,0,3,32,12,5,5,0,5,2,15,0,0,0,5}},
    {"Memphis Revival", {68,2,1800,0,180,16,50,80,45,3500,25,0,0,0,100,3,26,0,2,14,12,0,16,0,4,2,0,0,1,0,3}},
    {"Jersey Thump", {77,1,220,0,45,24,14,30,16,7000,35,0,0,0,100,1,20,0,0,0,0,0,25,0,3,2,0,0,0,0,3}},
    {"Alt Soul", {80,30,3500,80,600,0,15,2,4,700,0,90,0,0,100,0,10,0,1,8,12,15,0,0,0,2,10,0,1,0,-2}},
    {"Pop Precision", {79,5,650,30,100,5,15,12,16,2700,4,35,0,0,100,1,18,0,0,8,12,5,2,0,2,2,0,0,0,0,1}},
    {"Phone Pressure", {70,3,2000,35,140,7,20,57,82,5700,10,50,0,0,100,2,35,0,3,20,12,0,5,0,3,2,0,0,-1,0,5}},
    {"Midnight Glide", {80,10,4800,70,400,3,32,18,12,1250,1,240,0,0,100,1,15,0,0,8,12,14,0,0,1,2,8,0,1,0,-1}},
    {"808 Boulevard", {83,2,1350,0,180,17,26,10,2,1600,17,0,0,0,100,0,0,0,0,0,0,0,9,0,0,2,0,0,2,0,0}},
    {"Boom Box 86", {78,1,800,0,65,20,20,32,20,2100,35,0,0,0,100,1,22,0,0,0,0,0,18,0,1,2,0,0,0,0,2}},
    {"Freestyle Kick", {78,2,240,0,90,32,20,20,6,7400,45,0,0,0,100,1,16,0,0,0,0,0,24,0,2,2,0,0,1,0,1}},
    {"Cassette Low", {75,3,980,0,160,10,42,53,30,1050,16,0,0,0,100,2,15,0,1,10,0,8,12,0,4,2,0,0,2,0,-4}},
    {"Silk Swing", {78,12,720,46,280,1,12,0,3,600,0,18,0,0,100,1,18,0,0,0,0,14,0,0,0,2,0,0,0,1,-3}},
    {"Chrome Funk", {80,8,850,55,190,3,20,13,8,2400,0,55,0,0,100,3,37,12,0,0,0,20,0,0,0,2,0,0,1,0,0}},
    {"Subwoofer 94", {82,2,5100,0,240,9,82,8,4,2100,12,0,0,0,100,1,0,0,0,0,0,10,4,0,0,2,0,0,3,0,-3}},
    {"Dungeon Knock", {78,2,1200,0,250,22,45,47,15,1050,12,0,0,0,100,1,18,0,0,0,0,12,15,0,1,2,0,0,2,2,0}},
    {"Snap Circuit", {72,1,260,0,80,33,20,61,15,6500,55,0,0,0,100,3,28,0,2,12,0,0,36,0,3,2,0,0,0,0,4}},
    {"Swang Sub", {78,7,5100,65,550,2,45,18,10,1100,3,290,0,0,100,1,15,0,0,0,0,25,0,0,1,2,0,0,2,0,-1}},
    {"Bounce Speaker", {77,1,190,0,70,30,12,21,12,8200,48,0,0,0,100,1,22,0,0,0,0,0,42,0,2,2,0,0,0,0,2}},
    {"Digital Satin", {77,5,1300,50,160,7,24,5,25,1600,4,65,0,1,85,0,60,0,1,10,12,5,0,0,0,3.5,18,0.12,0,0,1}},
    {"Two Step Low", {74,2,450,15,110,20,27,18,32,3300,20,0,0,0,100,2,25,0,3,10,12,0,5,0,0,2,0,0,0,3,3}},
    {"Velvet Radio", {80,34,2900,85,350,2,20,9,5,1250,0,45,0,0,100,1,12,0,0,0,0,16,0,0,0,2,5,0,1,0,-1}},
    {"Trap Hammer", {80,2,1800,0,240,26,18,64,8,2400,10,0,0,0,100,1,12,0,0,0,0,8,18,0,3,2,0,0,1,2,1}},
    {"Redline 808", {64,1,3600,12,150,17,26,88,45,4200,22,0,0,0,100,2,42,0,3,15,12,0,12,0,5,2,0,0,0,0,4}},
    {"Purple Haze Sub", {82,9,5200,50,450,4,40,3,5,950,0,180,0,0,100,1,12,0,0,0,0,20,0,0,0,0.7,25,0.16,2,0,-5}},
    {"Heartbreak Low", {80,28,2800,85,300,3,20,8,12,1600,2,140,0,0,100,1,20,0,0,0,12,30,0,0,0,1.2,12,0,0,0,0}},
    {"Mainstage Bass", {65,1,1500,0,120,36,55,65,28,7500,35,0,0,0,100,2,45,0,3,28,12,0,22,0,5,2,0,0,0,3,5}},
    {"Pocket Knock", {76,2,160,0,75,30,16,45,22,4000,48,0,0,0,100,1,24,0,0,0,0,0,40,0,2,2,0,0,0,0,3}},
    {"After Hours 14", {82,42,3800,90,720,2,20,4,6,650,0,160,0,0,100,1,10,0,0,0,0,20,0,0,0,0.45,20,0.09,1,0,-3}},
    {"UK Slide 808", {76,4,4500,80,180,4,24,50,18,2400,7,320,0,0,100,1,18,0,0,10,12,5,4,0,2,2,0,0,1,2,1}},
    {"Opium Edge", {60,2,2300,40,120,12,18,97,70,9700,12,55,0,2,65,3,55,0,3,25,12,5,5,0,5,2,15,0,0,0,5}},
    {"Phonk Blower", {64,2,1100,0,180,16,50,95,45,3500,25,0,0,0,100,3,40,0,2,14,12,0,30,0,4,2,0,0,1,0,6}},
    {"Club Stomp 23", {77,1,140,0,45,32,10,45,16,7000,50,0,0,0,100,1,20,0,0,0,0,0,50,0,3,2,0,0,0,0,3}},
    {"Neo Soul Weight", {80,45,4100,90,600,0,15,2,4,700,0,150,0,0,100,0,10,0,1,8,12,24,0,0,0,0.8,14,0.08,1,0,-2}},
    {"Glass Pop Sub", {79,7,1050,50,100,5,15,5,16,1600,4,35,0,0,100,0,10,0,0,8,12,20,2,0,2,2,0,0,0,-2,1}},
    {"Mobile Monster", {62,3,2500,35,140,7,20,78,100,5700,10,50,0,0,100,2,46,0,3,20,12,0,5,0,3,2,0,0,-1,4,7}}
};
static_assert(sizeof(presets)/sizeof(*presets)==60,"60 factory presets");

class SubEra808 : public mpc::Plugin {
    Values p=presets[0].v;
    PolyBlepOsc osc[3];
    WavetableSine sub, click;
    ADSR amp;
    std::vector<float> sample;
    float sampleRate=44100, sr=44100, samplePos=0, sampleStep=1;
    float pitch=36,target=36,bend=0,sweep=0,clickEnv=0,vel=1,velTarget=1,gain=.83f;
    float dropCoef=0,clickCoef=0,glideCoef=1,smooth=1,filterCoef=1,lowCoef=1,highCoef=1,dcCoef=1;
    float lp=0,lo=0,hi=0,dc=0,lfo=0,lfoStep=0,eqLow=1,eqMid=1,eqHigh=1,modGain=1;
    int control=0, current=-1, count=0;
    std::array<int,128> held{}, velocity{}, presses{};
    float lastOut=0, transitionFrom=0;
    int transitionLeft=0, transitionLength=1;
    bool samplePlaying=false;
    bool userLayerLoaded=false;
    float lampBrightness=0, lampPulse=0;
    int lampHold=0;
    static mpc::PluginInfo info() {
        mpc::PluginInfo i; i.name="Trunk Candy";i.vendor="FlppaWave";i.uniqueId=MPC_FOURCC('T','k','8','S');
        i.version=2500;i.isInstrument=true;i.numInputs=0;i.numOutputs=2;return i;
    }
    float pole(float hz) const {return 1-std::exp(-kTwoPi*std::min(hz,sr*.45f)/sr);}
    void loadLayer() {
        // ponytail: one bounded WAV slot, replace Content/Layer.wav and reopen the instrument.
        // No file access or allocation on the audio thread.
        std::FILE* f=std::fopen(mpc::contentPath("Layer.wav").c_str(),"rb");
        if(f) {
            std::vector<uint8_t> bytes(4*1024*1024+1);
            size_t n=std::fread(bytes.data(),1,bytes.size(),f);std::fclose(f);
            if(n<bytes.size()) {
                bytes.resize(n);::dsp::WavData wav;
                if(::dsp::parseWav(bytes,wav)&&wav.numFrames()>=2&&wav.numChannels()>=1&&wav.sampleRate>=8000&&wav.sampleRate<=192000&&wav.numFrames()<=wav.sampleRate*4&&wav.numChannels()<=2) {
                    sampleRate=static_cast<float>(wav.sampleRate); sample.resize(wav.numFrames());
                    for(size_t j=0;j<sample.size();++j) {
                        float x=wav.channels[0][j];if(wav.numChannels()==2)x=.5f*x+.5f*wav.channels[1][j];
                        sample[j]=std::isfinite(x)?std::clamp(x,-1.f,1.f):0.f;
                    }
                    userLayerLoaded=true;return;
                }
            }
        }
        // Original generated kick transient, stored and played back as a one-shot sample.
        sample.resize(4096);sampleRate=44100;float phase=0;
        for(size_t i=0;i<sample.size();++i){float t=i/sampleRate;phase+=kTwoPi*(65+260*std::exp(-t*95))/sampleRate;
            sample[i]=std::sin(phase)*std::exp(-t*55)*std::min(1.f,t*1000);}
    }
    void settings() {
        for(int j=0;j<Count;++j){float v=get(j);p[j]=std::isfinite(v)?std::clamp(v,param(j).min,param(j).max):param(j).def;}
        amp.set(p[Attack],p[Decay],p[Sustain]*.01f,p[Release]);
        dropCoef=std::exp(-3.f/(p[DropTime]*.001f*sr));clickCoef=std::exp(-500.f/sr);
        glideCoef=p[Glide]>0?1-std::exp(-3.f/(p[Glide]*.001f*sr)):1;
        lfoStep=p[Rate]/sr;filterCoef=pole(p[Cutoff]);lowCoef=pole(120);highCoef=pole(1200);dcCoef=pole(5);
        eqLow=dbToGain(p[Low]);eqMid=dbToGain(p[Mid]);eqHigh=dbToGain(p[High]);
        osc[0].setWave(int(std::lround(p[Wave1])));osc[1].setWave(int(std::lround(p[Wave2])));osc[2].setWave(int(std::lround(p[Wave3])));
    }
    void forget(int note){for(int j=0;j<count;++j)if(held[j]==note){for(int k=j+1;k<count;++k)held[k-1]=held[k];--count;break;}}
    void transition() {
        transitionFrom=lastOut;transitionLeft=transitionLength;
    }
    void noteOn(int n,int v) {
        if(n<0||n>127||v<=0)return;
        // Same-pitch overlaps retrigger, even when glide is enabled. Track paired
        // note-offs so an earlier overlapping note cannot silence a newer one.
        bool repeat=presses[n]>0;
        bool legato=count>0&&!repeat&&p[Glide]>0&&amp.isActive()&&amp.level()>.0005f;
        if(amp.isActive()&&!legato)transition();
        presses[n]=std::min(presses[n]+1,1024);
        forget(n);held[count++]=n;velocity[n]=std::min(v,127);current=n;target=float(n);velTarget=.35f+.65f*velocity[n]/127.f;
        if(!amp.isActive()){for(auto& o:osc)o.resetPhase();sub.resetPhase();click.resetPhase();lp=lo=hi=dc=0;vel=velTarget;}
        if(!legato){pitch=target;amp.noteOn();sweep=p[Drop];clickEnv=1;click.resetPhase();samplePos=0;samplePlaying=true;}
        control=0;
        // Short, velocity-sensitive onset pulse; legato notes also light the car.
        lampPulse=std::max(lampPulse,(.35f+.65f*std::min(v,127)/127.f)*p[Level]*.01f);
        lampHold=std::max(1,int(sr*.075f));
    }
    void noteOff(int n){
        if(n<0||n>127||presses[n]==0)return;
        if(--presses[n]>0)return;
        forget(n);if(n!=current)return;
        if(count){
            current=held[count-1];target=float(current);velTarget=.35f+.65f*velocity[current]/127.f;
            if(p[Glide]<=0||!amp.isActive()||amp.level()<=.0005f){
                if(amp.isActive())transition();
                pitch=target;amp.noteOn();sweep=p[Drop];clickEnv=1;click.resetPhase();
                samplePos=0;samplePlaying=true;
            }
            control=0;
        }else{current=-1;amp.noteOff();}
    }
    float distort(float x) const {
        float d=p[Drive]*.01f,z=x*(1+7*d),y=x;
        switch(int(p[Mode]+.5f)){
        case 0:y=fastTanh(z+.15f)-fastTanh(.15f);break;
        case 1:y=fastTanh(z);break;
        case 2:y=softClip(z);break;
        case 3:y=std::clamp(z,-1.f,1.f);break;
        case 4:{float steps=std::max(4.f,64-60*d);y=std::round(std::clamp(z,-1.f,1.f)*steps)/steps;break;}
        case 5:y=fastTanh(2.f*softClip(z)+.25f*softClip(z)*softClip(z));break;
        }
        return x+(y-x)*d;
    }
    float tick() {
        if(!amp.isActive())return 0;
        pitch+=(target-pitch)*glideCoef;sweep*=dropCoef;clickEnv*=clickCoef;vel+=(velTarget-vel)*smooth;gain+=(p[Level]*.01f-gain)*smooth;
        lfo+=lfoStep;if(lfo>=1)lfo-=1;
        if(control==0){
            float l=WavetableSine::lookup(lfo),hz=std::min(sr*.44f,midiToHz(pitch+p[Tune]+sweep+bend+l*p[ModPitch]));
            osc[0].setFrequency(hz);osc[1].setFrequency(std::min(sr*.44f,hz*semitonesToRatio(p[Oct2])));osc[2].setFrequency(std::min(sr*.44f,hz*semitonesToRatio(p[Oct3])));
            sub.setFrequency(hz*.5f);click.setFrequency(1600);
            sampleStep=sampleRate/sr*semitonesToRatio(pitch+p[Tune]+p[LayerTune]+bend-36);
            modGain=1-p[Mod]*.005f*(1-l); // tremolo, depth 0..100%
        }
        control=(control+1)&15;
        float main=osc[0].process(),h=p[Harmonics]*.01f;
        // Polynomial harmonic shaper avoids a second oscillator bank.
        main=(main+h*(2*main*main-1)*.35f+h*(3*main-4*main*main*main)*.25f)/(1+.6f*h);
        float a=p[Osc1]*.01f,b=p[Osc2]*.01f,c=p[Osc3]*.01f,d=p[Sub]*.01f;
        float x=(a*main+b*osc[1].process()+c*osc[2].process()+d*sub.process())/std::max(1.f,a+b+c+d);
        x+=.24f*p[Click]*.01f*clickEnv*click.process();
        if(samplePlaying&&samplePos<float(sample.size()-1)){
            size_t i=size_t(samplePos);float frac=samplePos-float(i);
            float fade=std::min(1.f,(float(sample.size()-1)-samplePos)/32.f);
            x+=p[Layer]*.006f*fade*(sample[i]+frac*(sample[i+1]-sample[i]));samplePos+=sampleStep;
        }else samplePlaying=false;
        x=distort(x);lp+=(x-lp)*filterCoef;
        lo+=(lp-lo)*lowCoef;hi+=(lp-hi)*highCoef;
        x=lo*eqLow+(hi-lo)*eqMid+(lp-hi)*eqHigh;
        x*=amp.process()*vel*gain*modGain*.76f;dc+=(x-dc)*dcCoef;
        return std::clamp(sanitize(x-dc),-.98f,.98f);
    }
    // Visual envelope follows held-note amplitude and velocity, with a short onset
    // hold and a 35 ms fade after the last note-off. It is NOT an audio peak meter.
    // No host callbacks, allocations, locks, or I/O here.
    void advanceLamp(int frames) {
        if(frames<=0)return;
        float targetLight=0;
        if(count>0) {
            targetLight=amp.level()*vel*p[Level]*.01f;
            if(lampHold>0) {
                targetLight=std::max(targetLight,lampPulse);
                lampHold=std::max(0,lampHold-frames);
            }
        } else {lampHold=0;lampPulse=0;}
        const float fall=float(frames)/(sr*(count>0?.08f:.035f));
        lampBrightness=std::clamp(std::max(targetLight,lampBrightness-fall),0.f,1.f);
        if(lampHold==0)lampPulse=0;
    }
    void publishLamp() {
        float v=std::round(lampBrightness*(LampFrames-1))/(LampFrames-1);
        if(getNormalised(LampActivity)!=v)setNormalised(LampActivity,v);
    }
    void render(mpc::ProcessContext& c,int a,int b){
        for(int j=a;j<b;++j){
            float x=tick();
            if(transitionLeft>0){
                const float t=1.f-float(transitionLeft)/transitionLength;
                x=transitionFrom*(1-t)+x*t;--transitionLeft;
            }
            lastOut=x;
            for(int ch=0;ch<c.numOutputs;++ch)if(c.outputs[ch])c.outputs[ch][j]=x;
        }
        advanceLamp(b-a);
    }
public:
    // The MPC queries parameter display text through its ordinary VST callback.
    bool formatValue(int index,float plain,std::string& out) override {
        if(index!=Layer)return false;
        char buf[32];std::snprintf(buf,sizeof(buf),"%d%% %s",int(std::lround(plain)),userLayerLoaded?"WAV":"INT");
        out=buf;return true;
    }
    SubEra808():mpc::Plugin(info()){
        using namespace mpc;
        addParam(floatParam("level","Level",0,100,83,"%",0));
        addParam(logParam("atk","Attack",1,100,2,"ms",0));addParam(logParam("dec","Decay",60,6000,2200,"ms",0));
        addParam(floatParam("sus","Sustain",0,100,0,"%",0));addParam(logParam("rel","Release",10,2000,180,"ms",0));
        addParam(floatParam("drop","Pitch Drop",0,36,14,"st",1));addParam(logParam("dropms","Drop Time",2,200,32,"ms",0));
        addParam(floatParam("drive","Drive",0,100,4,"%",0));addParam(floatParam("harm","Harmonics",0,100,2,"%",0));
        addParam(logParam("cut","Cutoff",100,10000,1600,"Hz",0));addParam(floatParam("click","Click",0,100,5,"%",0));
        addParam(floatParam("glide","Glide",0,500,0,"ms",0));addParam(floatParam("tune","Tune",-12,12,0,"st",1));
        const std::vector<std::string> waves={"Sine","Triangle","Saw","Square"};
        addParam(choiceParam("w1","Osc1 Wave",waves,0));addParam(floatParam("o1","Osc1 Level",0,100,100,"%",0));
        addParam(choiceParam("w2","Osc2 Wave",waves,0));addParam(floatParam("o2","Osc2 Level",0,100,0,"%",0));addParam(intParam("oct2","Osc2 Tune",-24,24,0,"st"));
        addParam(choiceParam("w3","Osc3 Wave",waves,0));addParam(floatParam("o3","Osc3 Level",0,100,0,"%",0));addParam(intParam("oct3","Osc3 Tune",-24,24,0,"st"));
        addParam(floatParam("sub","Sub Level",0,100,0,"%",0));addParam(floatParam("layer","Layer Level",0,100,0,"%",0));addParam(intParam("layertune","Layer Tune",-24,24,0,"st"));
        addParam(choiceParam("mode","Drive Mode",{"Warm Tube","Tape","Soft Clip","Hard Clip","Bitcrush","Rage"},0));
        addParam(logParam("rate","LFO Rate",.05f,20,2,"Hz",2));addParam(floatParam("mod","LFO Amp",0,100,0,"%",0));addParam(floatParam("modpitch","LFO Pitch",0,12,0,"st",1));
        addParam(floatParam("low","Low EQ",-12,12,0,"dB",1));addParam(floatParam("mid","Mid EQ",-12,12,0,"dB",1));addParam(floatParam("high","High EQ",-12,12,0,"dB",1));
        auto activity=floatParam("lamp_activity","Bass Activity",0,1,0,"",3);
        activity.automatable=false;addParam(activity);
        for(const auto& pr:presets) {
            std::vector<float> values(pr.v.begin(),pr.v.end());
            values.push_back(0);addProgram(pr.name,std::move(values));
        }
        loadLayer();
    }
    void prepare(double rate,int) override {sr=std::isfinite(rate)?float(std::clamp(rate,8000.,192000.)):44100.f;for(auto& o:osc)o.setSampleRate(sr);sub.setSampleRate(sr);click.setSampleRate(sr);amp.setSampleRate(sr);smooth=onePoleCoeff(5,sr);transitionLength=std::max(1,int(sr*.002f));settings();reset();}
    void reset() override {amp.reset();count=0;presses.fill(0);current=-1;control=0;lastOut=transitionFrom=0;transitionLeft=0;lp=lo=hi=dc=lfo=sweep=bend=clickEnv=0;gain=p[Level]*.01f;samplePlaying=false;lampBrightness=lampPulse=0;lampHold=0;publishLamp();}
    void process(mpc::ProcessContext& c) override {
        settings();int pos=0;
        for(int j=0;j<c.numMidiEvents;++j){const auto& e=c.midi[j];int at=std::clamp(e.sampleOffset,pos,c.numFrames);render(c,pos,at);pos=at;
            if(e.size<3)continue;
            if(e.isNoteOn())noteOn(e.note(),e.velocity());else if(e.isNoteOff())noteOff(e.note());
            else if(e.isController()&&e.controller()==120)reset();
            else if(e.isAllNotesOff()){count=0;presses.fill(0);current=-1;amp.noteOff();}
            else if(e.isPitchBend()){bend=std::clamp(e.pitchBend()/8192.f,-1.f,1.f)*2;control=0;}
        }render(c,pos,c.numFrames);publishLamp();
    }
};
MPC_PLUGIN_ENTRY(SubEra808)
