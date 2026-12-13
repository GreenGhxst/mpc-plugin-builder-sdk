#include "../src/SubEra808.cpp"
#include <cassert>
#include <iostream>
int main(){
    SubEra808 s;s.setProgram(0);s.prepare(44100,128);
    std::string text;s.formatValue(Layer,100,text);
    assert(text=="100% WAV");
    s.set(Osc1,0);s.set(Osc2,0);s.set(Osc3,0);s.set(Sub,0);s.set(Click,0);s.set(Layer,100);
    float o[128]{},*outputs[]={o};mpc::ProcessContext c{};c.outputs=outputs;c.numOutputs=1;c.numFrames=128;c.sampleRate=44100;
    auto note=mpc::MidiEvent::noteOn(0,36,100);c.midi=&note;c.numMidiEvents=1;s.process(c);c.numMidiEvents=0;
    float peak=0;for(int i=0;i<10;++i){s.process(c);for(float x:o)peak=std::max(peak,std::abs(x));}
    assert(peak>.01f);std::cout<<"User WAV loaded and rendered\n";
}
