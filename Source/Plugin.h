#pragma once
#include <array>
#include <limits>
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

struct Preset {
    const char* name;
    std::array<float, 8> values;
};

inline constexpr std::array<Preset, 6> factory = {{
    {"PHANTOM MEMORY", {63.f, 6.4f, 48.f, 72.f, -25.f, 18.f, 31.f, 78.f}},
    {"ABSENCE",        {40.f, 4.0f, 35.f, 55.f, -25.f, 12.f, 25.f, 30.f}},
    {"VOCAL SHADOW",   {28.f, 2.4f, 24.f, 72.f, -35.f,  7.f, 18.f, 23.f}},
    {"PIANO GLASS",    {50.f, 5.6f, 31.f, 55.f,  12.f,  9.f, 24.f, 42.f}},
    {"BELL DUST",      {64.f, 8.0f, 66.f, 74.f, -12.f, 16.f, 45.f, 46.f}},
    {"STILL AIR",      {32.f, 14.f, 18.f, 83.f, -48.f,  3.f,  7.f, 36.f}}
}};

class Ghost final : public juce::AudioProcessor {
public:
    using AP = juce::AudioProcessorValueTreeState;
    inline static constexpr std::array<const char*, 10> ids = {
        "ghost_density", "trail_length", "spectral_spread", "blur",
        "tone", "pitch_drift", "motion", "mix", "freeze", "bypass"
    };

    AP state;
    std::array<std::atomic<float>*, 10> raw{};
    std::array<std::atomic<float>, 96> source{}, residual{};
    std::atomic<int> program{0};

    Ghost();
    void prepareToPlay(double, int) override;
    void releaseResources() override;
    void reset() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("bypass"); }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    const juce::String getName() const override { return "GHOST"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;
    int getNumPrograms() override { return static_cast<int>(factory.size()); }
    int getCurrentProgram() override { return program.load(); }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override {
        return juce::isPositiveAndBelow(i, static_cast<int>(factory.size())) ? factory[static_cast<size_t>(i)].name : "";
    }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

private:
    static AP::ParameterLayout parameters();
    void run(juce::AudioBuffer<float>&, bool);
    std::array<Engine, 2> engines;
};
