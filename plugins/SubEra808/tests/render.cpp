// Render all actual factory programs; no alternate synthesis path.
#include "../src/SubEra808.cpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <cstdint>
namespace fs=std::filesystem;
constexpr int RateHz=44100,Seconds=6,Frames=RateHz*Seconds;
void u16(std::ostream& o,uint16_t v){o.put(char(v&255));o.put(char(v>>8));}
void u32(std::ostream& o,uint32_t v){u16(o,uint16_t(v));u16(o,uint16_t(v>>16));}
void header(std::ostream& o,uint32_t n){o.write("RIFF",4);u32(o,36+2*n);o.write("WAVEfmt ",8);u32(o,16);u16(o,1);u16(o,1);u32(o,RateHz);u32(o,2*RateHz);u16(o,2);u16(o,16);o.write("data",4);u32(o,2*n);}
void pcm(std::ostream& o,const std::vector<int16_t>& a){for(auto v:a)u16(o,uint16_t(v));}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    fs::path dir=argv[1];fs::create_directories(dir);
    std::ofstream mix(dir/"Trunk-Candy-all-60.wav",std::ios::binary),idx(dir/"TRACKLIST.csv");
    if(!mix||!idx)return 3;
    header(mix,60*Frames);idx<<"Preset,Start seconds,Name,Peak dBFS,Filename\n";
    SubEra808 synth;
    if(synth.numPrograms()!=60)return 4;
    for(int pr=0;pr<60;++pr){
        synth.setProgram(pr);synth.prepare(RateHz,128);
        const std::array<std::pair<int,mpc::MidiEvent>,6> events={{
            {4410,mpc::MidiEvent::noteOn(0,36,100)},
            {66150,mpc::MidiEvent::noteOff(0,36)},
            {88200,mpc::MidiEvent::noteOn(0,43,100)},
            {110250,mpc::MidiEvent::noteOn(0,48,100)},
            {114660,mpc::MidiEvent::noteOff(0,43)},
            {158760,mpc::MidiEvent::noteOff(0,48)}}};
        std::vector<int16_t> audio;audio.reserve(Frames);size_t e=0;float peak=0;
        for(int pos=0;pos<Frames;pos+=128){
            float l[128]{},r[128]{};float* out[]={l,r};
            int n=std::min(128,Frames-pos);
            std::array<mpc::MidiEvent,6> m{};int ne=0;
            while(e<events.size()&&events[e].first<pos+n){m[ne]=events[e].second;m[ne++].sampleOffset=events[e++].first-pos;}
            mpc::ProcessContext c;c.outputs=out;c.numOutputs=2;c.numFrames=n;c.sampleRate=RateHz;c.midi=m.data();c.numMidiEvents=ne;synth.process(c);
            for(int j=0;j<n;++j){
                float x=l[j];if(!std::isfinite(x)||std::abs(x)>1)return 5;
                peak=std::max(peak,std::abs(x));
                x*=std::min(1.f,float(Frames-1-pos-j)/441.f);
                audio.push_back(int16_t(std::lround(x*32767)));
            }
        }
        if(peak<.001f)return 6;
        std::ostringstream name;name<<std::setw(2)<<std::setfill('0')<<pr+1<<" - "<<synth.programName(pr)<<".wav";
        std::ofstream file(dir/name.str(),std::ios::binary);if(!file)return 7;header(file,Frames);pcm(file,audio);pcm(mix,audio);
        idx<<pr+1<<","<<pr*Seconds<<","<<synth.programName(pr)<<","<<20*std::log10(peak)<<","<<name.str()<<"\n";
        if(!file||!mix||!idx)return 8;
    }
    std::cout<<"Rendered 60 previews, 6 seconds each\n";
}
