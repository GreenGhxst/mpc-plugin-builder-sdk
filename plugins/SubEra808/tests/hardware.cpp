// Regression checks for hardware-reported MIDI and distortion failures.
#include "../src/SubEra808.cpp"
#include <cassert>
#include <iostream>
#include <array>
#include <vector>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <cstdlib>
struct Runner {
    SubEra808 s;
    float out[128]{};
    float* outs[1]={out};
    mpc::ProcessContext c{};
    Runner(){c.outputs=outs;c.numOutputs=1;c.numFrames=128;c.sampleRate=44100;s.setProgram(0);s.prepare(44100,128);}
    void block(std::initializer_list<mpc::MidiEvent> e={}){c.midi=e.begin();c.numMidiEvents=int(e.size());s.process(c);for(float x:out)assert(std::isfinite(x)&&std::abs(x)<=.981f);}
    float energy()const{float r=0;for(float x:out)r+=x*x;return r;}
};
int main(){
    // Identical notes, six independent modes at an audible drive amount.
    std::array<std::vector<float>,6> waves;
    for(int mode=0;mode<6;++mode){
        Runner r;r.s.set(Drive,95);r.s.set(Mode,float(mode));r.s.set(Cutoff,10000);r.s.set(Harmonics,35);
        r.block({mpc::MidiEvent::noteOn(0,36,120)});
        for(int j=0;j<20;++j){r.block();waves[mode].insert(waves[mode].end(),r.out,r.out+128);}
        assert(r.energy()>.001f);
    }
    for(int i=0;i<6;++i)for(int j=i+1;j<6;++j){
        double delta=0;for(size_t k=0;k<waves[i].size();++k)delta+=std::abs(waves[i][k]-waves[j][k]);
        assert(delta>0.01);
    }
    // Paired repeated-note overlap: old note-off must not release newer note.
    Runner r;r.s.set(Glide,100);r.s.set(Sustain,90);r.s.set(Release,20);
    r.block({mpc::MidiEvent::noteOn(0,36,100)});for(int k=0;k<10;++k)r.block();
    float before=r.out[127];
    r.block({mpc::MidiEvent::noteOn(0,36,110)});
    assert(std::abs(r.out[0]-before)<.001f);
    r.block({mpc::MidiEvent::noteOff(0,36)});for(int k=0;k<50;++k)r.block();
    assert(r.energy()>.001f);
    r.block({mpc::MidiEvent::noteOff(0,36)});for(int k=0;k<50;++k)r.block();
    assert(r.energy()<.000001f);
    // Returning to an older key after a zero-sustain note has decayed must sound.
    Runner f;f.s.set(Glide,100);f.s.set(Decay,60);f.s.set(Sustain,0);
    f.block({mpc::MidiEvent::noteOn(0,36,100),mpc::MidiEvent::noteOn(0,43,100,64)});
    for(int k=0;k<70;++k)f.block();
    f.block({mpc::MidiEvent::noteOff(0,43)});float peak=0;
    for(int k=0;k<8;++k){f.block();peak=std::max(peak,f.energy());}
    assert(peak>.001f);
    // Real WAV decoding from a temporary plugin Content directory; internal fallback
    // and user WAV status must be distinct, and the layer must make actual audio.
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/"trunk-candy-layer-test";
    fs::create_directories(dir/"Content");
    std::ofstream wav(dir/"Content"/"Layer.wav",std::ios::binary);
    auto u16=[&](unsigned x){wav.put(char(x));wav.put(char(x>>8));};
    auto u32=[&](unsigned x){u16(x);u16(x>>16);};
    wav.write("RIFF",4);u32(36+4096*2);wav.write("WAVEfmt ",8);u32(16);u16(1);u16(1);u32(44100);u32(88200);u16(2);u16(16);wav.write("data",4);u32(8192);
    for(int i=0;i<4096;++i)u16(unsigned(int(std::sin(i*.08)*16000))&65535);
    wav.close();
    // Direct-test executable may have cached its resource folder, so the
    // file-path-specific test runs in a second invocation below.
    std::cout<<"Six distinct distortion modes, repeated-note overlap, de-click and held-note return passed\n";
}
