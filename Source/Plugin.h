#pragma once
#include <array>
#include <limits>
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"

struct Preset {
    const char* name;
    const char* category;
    std::array<float, 12> values;
};

struct Category {
    const char* name;
    int first;
    int count;
};

inline constexpr std::array<Category, 8> categories = {{
    {"SPACE", 0, 6}, {"VOICE", 6, 9}, {"KEYS", 15, 8}, {"PADS", 23, 7},
    {"FX", 30, 7}, {"MOTION", 37, 5}, {"LOFI", 42, 5}, {"EXPERIMENTAL", 47, 3}
}};

inline constexpr std::array<Preset, 50> factory = {{
    // SPACE — vast ambience and floating rooms
    {"PHANTOM MEMORY",   "SPACE", {63.f, 6.4f, 48.f, 72.f, -25.f, 18.f, 31.f, 78.f, 55.f, 20.f, 80.f, 30.f}},
    {"ABSENCE",          "SPACE", {40.f, 4.f, 35.f, 55.f, -25.f, 12.f, 25.f, 30.f, 45.f, 12.f, 70.f, 22.f}},
    {"STILL AIR",        "SPACE", {32.f, 14.f, 18.f, 83.f, -48.f, 3.f, 7.f, 36.f, 80.f, 8.f, 40.f, 10.f}},
    {"DEEP HAZE",        "SPACE", {55.f, 9.5f, 62.f, 66.f, -32.f, 9.f, 18.f, 45.f, 62.f, 15.f, 65.f, 28.f}},
    {"CATHEDRAL GHOST",  "SPACE", {58.f, 12.f, 70.f, 60.f, -18.f, 14.f, 22.f, 52.f, 58.f, 30.f, 90.f, 35.f}},
    {"NIGHT AIR",        "SPACE", {36.f, 8.f, 30.f, 76.f, -40.f, 6.f, 35.f, 40.f, 70.f, 18.f, 85.f, 26.f}},
    // VOICE — shadows and halos behind vocals
    {"VOCAL SHADOW",     "VOICE", {28.f, 2.4f, 24.f, 72.f, -35.f, 7.f, 18.f, 23.f, 50.f, 6.f, 60.f, 14.f}},
    {"CHOIR HALO",       "VOICE", {52.f, 5.5f, 44.f, 70.f, -12.f, 10.f, 28.f, 44.f, 55.f, 35.f, 88.f, 24.f}},
    {"WHISPER VOID",     "VOICE", {22.f, 3.2f, 52.f, 84.f, -55.f, 5.f, 12.f, 26.f, 75.f, 10.f, 55.f, 12.f}},
    {"GHOST DOUBLER",    "VOICE", {45.f, .8f, 20.f, 45.f, -6.f, 9.f, 30.f, 38.f, 15.f, 8.f, 100.f, 18.f}},
    {"LEAD SILHOUETTE",  "VOICE", {38.f, 3.f, 28.f, 62.f, -20.f, 11.f, 24.f, 35.f, 48.f, 14.f, 75.f, 20.f}},
    {"CHOIR OF ONE",     "VOICE", {60.f, 7.f, 58.f, 74.f, -10.f, 13.f, 20.f, 48.f, 58.f, 42.f, 92.f, 30.f}},
    {"RADIO SEANCE",     "VOICE", {42.f, 2.f, 75.f, 68.f, 28.f, 22.f, 15.f, 30.f, 35.f, 25.f, 50.f, 40.f}},
    {"AIR BEHIND WORDS", "VOICE", {30.f, 6.5f, 36.f, 80.f, -30.f, 8.f, 26.f, 28.f, 66.f, 16.f, 78.f, 18.f}},
    {"PHANTOM CHORUS",   "VOICE", {55.f, 9.f, 50.f, 72.f, -15.f, 16.f, 32.f, 50.f, 52.f, 38.f, 95.f, 34.f}},
    // KEYS — pianos, electric keys and mallets
    {"PIANO GLASS",      "KEYS",  {50.f, 5.6f, 31.f, 55.f, 12.f, 9.f, 24.f, 42.f, 45.f, 18.f, 72.f, 25.f}},
    {"FELT VEIL",        "KEYS",  {44.f, 4.2f, 38.f, 78.f, -35.f, 7.f, 14.f, 40.f, 72.f, 10.f, 60.f, 20.f}},
    {"ELECTRIC REVERB",  "KEYS",  {48.f, 2.8f, 26.f, 58.f, 6.f, 8.f, 22.f, 45.f, 35.f, 12.f, 82.f, 24.f}},
    {"CELESTA DUST",     "KEYS",  {46.f, 6.8f, 42.f, 64.f, 18.f, 12.f, 26.f, 38.f, 52.f, 45.f, 78.f, 38.f}},
    {"MUSIC BOX GHOST",  "KEYS",  {40.f, 7.5f, 48.f, 68.f, 8.f, 15.f, 30.f, 36.f, 58.f, 50.f, 84.f, 44.f}},
    {"ORGAN VAPOUR",     "KEYS",  {58.f, 8.5f, 34.f, 60.f, -8.f, 10.f, 12.f, 52.f, 62.f, 14.f, 45.f, 22.f}},
    {"RHODES RAIN",      "KEYS",  {42.f, 3.6f, 30.f, 70.f, -14.f, 11.f, 38.f, 34.f, 48.f, 22.f, 88.f, 32.f}},
    {"HARP AFTERGLOW",   "KEYS",  {36.f, 9.f, 40.f, 74.f, -22.f, 12.f, 20.f, 44.f, 68.f, 26.f, 70.f, 30.f}},
    // PADS — infinite sustained beds
    {"INFINITE PAD",     "PADS",  {70.f, 16.f, 40.f, 65.f, -12.f, 12.f, 18.f, 55.f, 85.f, 22.f, 76.f, 26.f}},
    {"FROZEN CHOIR",     "PADS",  {62.f, 18.f, 55.f, 70.f, -16.f, 14.f, 10.f, 58.f, 90.f, 48.f, 82.f, 30.f}},
    {"CLOUD CHAMBER",    "PADS",  {66.f, 13.f, 68.f, 76.f, -28.f, 10.f, 22.f, 60.f, 78.f, 20.f, 86.f, 34.f}},
    {"DREAM FIELD",      "PADS",  {58.f, 15.f, 46.f, 82.f, -38.f, 9.f, 28.f, 62.f, 82.f, 24.f, 92.f, 28.f}},
    {"SLOW AURORA",      "PADS",  {54.f, 17.f, 52.f, 72.f, -20.f, 18.f, 45.f, 56.f, 88.f, 35.f, 95.f, 36.f}},
    {"VELVET STATIC",    "PADS",  {48.f, 11.f, 44.f, 88.f, -42.f, 6.f, 16.f, 50.f, 86.f, 18.f, 64.f, 42.f}},
    {"HALLOWED GROUND",  "PADS",  {72.f, 19.f, 60.f, 68.f, -30.f, 11.f, 14.f, 64.f, 92.f, 26.f, 78.f, 24.f}},
    // FX — creative and dramatic transformations
    {"BELL DUST",        "FX",    {64.f, 8.f, 66.f, 74.f, -12.f, 16.f, 45.f, 46.f, 40.f, 55.f, 80.f, 46.f}},
    {"METALLIC GHOST",   "FX",    {52.f, 5.f, 80.f, 62.f, 22.f, 24.f, 35.f, 44.f, 30.f, 40.f, 70.f, 50.f}},
    {"SHIMMER VOID",     "FX",    {58.f, 10.f, 36.f, 66.f, 30.f, 20.f, 25.f, 48.f, 55.f, 85.f, 76.f, 30.f}},
    {"REVERSE GHOST",    "FX",    {60.f, 6.f, 45.f, 92.f, -10.f, 15.f, 20.f, 42.f, 96.f, 30.f, 68.f, 22.f}},
    {"SPECTRAL RAIN",    "FX",    {50.f, 7.2f, 54.f, 58.f, -18.f, 17.f, 50.f, 40.f, 44.f, 35.f, 90.f, 68.f}},
    {"DATA GHOST",       "FX",    {44.f, 1.6f, 85.f, 50.f, 35.f, 45.f, 40.f, 32.f, 25.f, 30.f, 55.f, 60.f}},
    {"GLASS SHARDS",     "FX",    {46.f, 3.4f, 72.f, 56.f, 15.f, 28.f, 42.f, 38.f, 32.f, 48.f, 84.f, 55.f}},
    // MOTION — moving, rotating and drifting images
    {"DRIFTING SOUL",    "MOTION", {48.f, 8.f, 38.f, 70.f, -22.f, 14.f, 60.f, 42.f, 62.f, 20.f, 85.f, 30.f}},
    {"ORBIT ECHO",       "MOTION", {52.f, 6.5f, 42.f, 62.f, -14.f, 18.f, 75.f, 44.f, 50.f, 24.f, 100.f, 34.f}},
    {"PENDULUM",         "MOTION", {45.f, 5.f, 34.f, 66.f, -18.f, 12.f, 85.f, 40.f, 55.f, 18.f, 95.f, 28.f}},
    {"TIDE MEMORY",      "MOTION", {56.f, 12.f, 44.f, 74.f, -26.f, 10.f, 55.f, 50.f, 76.f, 22.f, 88.f, 26.f}},
    {"WINDBORNE",        "MOTION", {42.f, 9.5f, 58.f, 80.f, -34.f, 13.f, 65.f, 38.f, 70.f, 28.f, 92.f, 40.f}},
    // LOFI — degraded, aged and underwater memories
    {"CASSETTE WRAITH",  "LOFI",  {46.f, 4.5f, 62.f, 60.f, -45.f, 30.f, 20.f, 42.f, 45.f, 12.f, 48.f, 55.f}},
    {"BROKEN MEMORY",    "LOFI",  {38.f, 2.2f, 70.f, 52.f, -30.f, 35.f, 45.f, 36.f, 55.f, 15.f, 60.f, 70.f}},
    {"UNDERWATER GHOST", "LOFI",  {54.f, 6.f, 78.f, 82.f, -55.f, 18.f, 30.f, 48.f, 70.f, 14.f, 65.f, 45.f}},
    {"MISTED TAPE",      "LOFI",  {44.f, 5.5f, 48.f, 76.f, -50.f, 22.f, 25.f, 40.f, 60.f, 16.f, 42.f, 48.f}},
    {"FADED PHOTOGRAPH", "LOFI",  {34.f, 10.f, 36.f, 86.f, -58.f, 8.f, 12.f, 44.f, 84.f, 10.f, 36.f, 20.f}},
    // EXPERIMENTAL — extreme spectral event horizons
    {"EVENT HORIZON",    "EXPERIMENTAL", {76.f, 20.f, 75.f, 90.f, -35.f, 25.f, 20.f, 66.f, 95.f, 45.f, 80.f, 50.f}},
    {"QUANTUM FOG",      "EXPERIMENTAL", {68.f, 14.f, 90.f, 78.f, -25.f, 40.f, 50.f, 58.f, 75.f, 60.f, 90.f, 65.f}},
    {"LAST BREATH",      "EXPERIMENTAL", {30.f, 19.f, 30.f, 94.f, -60.f, 4.f, 8.f, 55.f, 98.f, 6.f, 30.f, 8.f}}
}};

class Ghost final : public juce::AudioProcessor {
public:
    using AP = juce::AudioProcessorValueTreeState;
    inline static constexpr std::array<const char*, 14> ids = {
        "ghost_density", "trail_length", "spectral_spread", "blur",
        "tone", "pitch_drift", "motion", "mix",
        "attack", "shimmer", "width", "grain", "freeze", "bypass"
    };

    AP state;
    std::array<std::atomic<float>*, 14> raw{};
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
