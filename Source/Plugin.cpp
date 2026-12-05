#include "Plugin.h"
Ghost::AP::ParameterLayout Ghost::parameters(){
    AP::ParameterLayout layout;
    const char* labels[]={"Ghost Density","Trail Length","Spectral Spread","Blur","Tone","Pitch Drift","Motion","Mix"};
    for(int i=0;i<8;i++){
        juce::NormalisableRange<float> range(i==1?.2f:i==4?-100.f:0.f,i==1?20.f:100.f,.1f);
        if(i==1)range.setSkewForCentre(2.f);
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ids[i],1},labels[i],range,factory[0].values[i]));
    }
    for(int i=8;i<10;i++)layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{ids[i],1},i==8?"Freeze":"Bypass",false));
    return layout;
}
Ghost::Ghost():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"GhostState",parameters()){
    for(auto& a:source)a.store(0);for(auto& a:residual)a.store(0);
    for(int i=0;i<10;i++)raw[i]=state.getRawParameterValue(ids[i]);
}
void Ghost::prepareToPlay(double rate,int){for(int i=0;i<2;++i)engines[i].prepare(rate,i);setLatencySamples(0);}
bool Ghost::isBusesLayoutSupported(const BusesLayout& l)const{
    auto s=l.getMainOutputChannelSet();return s==l.getMainInputChannelSet()&&(s==juce::AudioChannelSet::mono()||s==juce::AudioChannelSet::stereo());
}
void Ghost::run(juce::AudioBuffer<float>& b,bool forced){
    juce::ScopedNoDenormals guard;
    Controls p{raw[0]->load()*.01f,raw[1]->load(),raw[2]->load()*.01f,raw[3]->load()*.01f,raw[4]->load()*.01f,raw[5]->load(),raw[6]->load()*.01f,raw[7]->load()*.01f,raw[8]->load()>.5f};
    const bool bypass=forced||raw[9]->load()>.5f;
    for(int ch=0;ch<b.getNumChannels();++ch){
        auto* samples=b.getWritePointer(ch);
        for(int i=0;i<b.getNumSamples();++i)samples[i]=engines[ch].tick(samples[i],p,bypass);
    }
    auto& right=engines[b.getNumChannels()>1?1:0];
    for(size_t i=0;i<source.size();i++){
        source[i].store(std::max(engines[0].source[i],right.source[i]),std::memory_order_relaxed);
        residual[i].store(std::max(engines[0].residual[i],right.residual[i]),std::memory_order_relaxed);
    }
}
void Ghost::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&){run(b,false);}
void Ghost::processBlockBypassed(juce::AudioBuffer<float>& b,juce::MidiBuffer&){run(b,true);}
void Ghost::setCurrentProgram(int i){
    if(!juce::isPositiveAndBelow(i,6))return;
    program=i;for(int k=0;k<9;++k){auto* p=state.getParameter(ids[k]);p->setValueNotifyingHost(k==8?0.f:p->convertTo0to1(factory[i].values[k]));}
}
void Ghost::getStateInformation(juce::MemoryBlock& data){auto v=state.copyState();v.setProperty("program",program.load(),nullptr);if(auto x=v.createXml())copyXmlToBinary(*x,data);}
void Ghost::setStateInformation(const void* ptr,int len){if(auto x=getXmlFromBinary(ptr,len)){auto v=juce::ValueTree::fromXml(*x);if(v.hasType(state.state.getType())){program=juce::jlimit(0,5,int(v.getProperty("program",0)));state.replaceState(v);}}}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Ghost;}

