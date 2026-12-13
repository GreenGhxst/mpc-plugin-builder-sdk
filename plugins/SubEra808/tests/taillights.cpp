// Dedicated test: telemetry follows MIDI, stays out of the sound path,
// clears on release/panic, and is not a sound-editing/automatable parameter.
#include "../src/SubEra808.cpp"
#include <cassert>
#include <iostream>
int main(){
    SubEra808 s,control;
    for(auto* p:{&s,&control}){p->setProgram(0);p->prepare(44100,128);}
    float a[128]{},b[128]{};float* ao[]={a};float* bo[]={b};
    mpc::ProcessContext c;c.outputs=ao;c.numOutputs=1;c.numFrames=128;c.sampleRate=44100;
    auto play=[&](mpc::MidiEvent* ev){
        c.midi=ev;c.numMidiEvents=ev?1:0;c.outputs=ao;s.process(c);
        // The SDK may accept host writes to non-automatable parameters.
        // They must not affect any audio and are overwritten by the visual engine.
        control.setNormalised(LampActivity,.9375f);c.outputs=bo;control.process(c);
        for(int j=0;j<128;++j)assert(a[j]==b[j]);
        return s.getNormalised(LampActivity);
    };
    assert(play(nullptr)==0);
    auto soft=mpc::MidiEvent::noteOn(0,36,30);float low=play(&soft);assert(low>0);
    auto off=mpc::MidiEvent::noteOff(0,36);play(&off);
    for(int i=0;i<20;++i)play(nullptr);
    assert(s.getNormalised(LampActivity)==0);
    auto hard=mpc::MidiEvent::noteOn(0,36,127);float high=play(&hard);assert(high>low);
    float last=play(&off);
    for(int i=0;i<20;++i){float now=play(nullptr);assert(now<=last);last=now;}
    assert(last==0);
    play(&hard);auto panic=mpc::MidiEvent::cc(0,120,0);assert(play(&panic)==0);
    assert(!s.param(LampActivity).automatable);
    std::cout<<"Reactive taillight onset, velocity, fade, panic and audio invariance passed\n";
}
