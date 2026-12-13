// Verify each built-in patch makes finite, bounded, audible mono audio, with MIDI offset and panic.
#include "../src/SubEra808.cpp"
#include <cassert>
#include <set>
#include <string>
#include <iostream>

int main() {
    SubEra808 synth;
    assert(synth.numPrograms()==60);
    assert(synth.numParams()==Count+1);
    assert(!synth.param(LampActivity).automatable);
    std::set<std::string> names;
    for(int pr=0;pr<synth.numPrograms();++pr) {
        assert(names.insert(synth.programName(pr)).second);
        for(int j=0;j<Count;++j) {
            assert(presets[pr].v[j]>=synth.param(j).min && presets[pr].v[j]<=synth.param(j).max);
        }
        for(double sr : {44100.,48000.,96000.}) {
            synth.setProgram(pr); synth.prepare(sr,512);
            float l[128]{},r[128]{};float* outputs[]={l,r};
            mpc::ProcessContext ctx;ctx.outputs=outputs;ctx.numOutputs=2;ctx.numFrames=128;ctx.sampleRate=sr;
            auto on=mpc::MidiEvent::noteOn(0,36,100,32);ctx.midi=&on;ctx.numMidiEvents=1;
            synth.process(ctx);
            for(int j=0;j<32;++j)assert(l[j]==0 && r[j]==0);
            ctx.numMidiEvents=0;float peak=0;
            for(int b=0;b<128;++b) {
                synth.process(ctx);
                for(int j=0;j<128;++j) {
                    assert(std::isfinite(l[j])&&std::abs(l[j])<=.981f&&l[j]==r[j]);
                    peak=std::max(peak,std::abs(l[j]));
                }
            }
            assert(peak>.001f);
            assert(synth.getNormalised(LampActivity)>=0 && synth.getNormalised(LampActivity)<=1);
            auto panic=mpc::MidiEvent::cc(0,120,0);ctx.midi=&panic;ctx.numMidiEvents=1;
            synth.process(ctx);for(float x:l)assert(x==0);
            assert(synth.getNormalised(LampActivity)==0);
        }
    }
    std::cout<<"60 programs / 180 render smoke checks passed\n";
}
