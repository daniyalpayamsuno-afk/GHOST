#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
struct Preset { const char* name;std::array<float,8> values; };
inline constexpr Preset factory[]={
 {"PHANTOM MEMORY",{63,6.4f,48,72,-25,18,31,78}},{"ABSENCE",{40,4,35,55,-25,12,25,30}},
 {"VOCAL SHADOW",{28,2.4f,24,72,-35,7,18,23}},{"PIANO GLASS",{50,5.6f,31,55,12,9,24,42}},
 {"BELL DUST",{64,8,66,74,-12,16,45,46}},{"STILL AIR",{32,14,18,83,-48,3,7,36}}};
class Ghost final : public juce::AudioProcessor {
public:
    using AP=juce::AudioProcessorValueTreeState;
    inline static constexpr const char* ids[]={"ghost_density","trail_length","spectral_spread","blur","tone","pitch_drift","motion","mix","freeze","bypass"};
    AP state;
    std::array<std::atomic<float>*,10> raw{};
    std::array<std::atomic<float>,96> source{},residual{};
    std::atomic<int> program{0};
    Ghost();
    void prepareToPlay(double,int) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    juce::AudioProcessorParameter* getBypassParameter()const override{return state.getParameter("bypass");}
    bool hasEditor()const override{return true;}
    juce::AudioProcessorEditor* createEditor()override;
    const juce::String getName()const override{return "GHOST";}
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    bool isMidiEffect()const override{return false;}
    double getTailLengthSeconds()const override{return raw[8]->load()>.5f?3600.:raw[1]->load()+0.1;}
    int getNumPrograms()override{return 6;}
    int getCurrentProgram()override{return program.load();}
    void setCurrentProgram(int)override;
    const juce::String getProgramName(int i)override{return juce::isPositiveAndBelow(i,6)?factory[i].name:"";}
    void changeProgramName(int,const juce::String&)override{}
    void getStateInformation(juce::MemoryBlock&)override;
    void setStateInformation(const void*,int)override;
private:
    static AP::ParameterLayout parameters();
    void run(juce::AudioBuffer<float>&,bool);
    std::array<Engine,2> engines;
};

