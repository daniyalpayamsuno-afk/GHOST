#include "Plugin.h"

Ghost::AP::ParameterLayout Ghost::parameters() {
    AP::ParameterLayout layout;
    constexpr std::array<const char*, 12> labels = {
        "Ghost Density", "Trail Length", "Spectral Spread", "Blur",
        "Tone", "Pitch Drift", "Motion", "Mix",
        "Attack", "Shimmer", "Width", "Grain"
    };
    for (size_t i = 0; i < 12; ++i) {
        juce::NormalisableRange<float> range(i == 1 ? .2f : i == 4 ? -100.f : 0.f, i == 1 ? 20.f : 100.f, .1f);
        if (i == 1)
            range.setSkewForCentre(2.f);
        auto attrs = juce::AudioParameterFloatAttributes().withLabel(i == 1 ? "s" : i == 5 ? "cents" : "%");
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ids[i], 1}, labels[i], range, factory[0].values[i], attrs));
    }
    for (size_t i = 12; i < 14; ++i) {
        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ids[i], 1}, i == 12 ? "Freeze" : "Bypass", false));
    }
    return layout;
}

Ghost::Ghost()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "GhostState", parameters()) {
    for (auto& a : source)
        a.store(0.f, std::memory_order_relaxed);
    for (auto& a : residual)
        a.store(0.f, std::memory_order_relaxed);
    for (size_t i = 0; i < ids.size(); ++i)
        raw[i] = state.getRawParameterValue(ids[i]);
    for (int i = 0; i < 2; ++i)
        engines[static_cast<size_t>(i)].prepare(48000.0, i);
}

void Ghost::prepareToPlay(double rate, int) {
    for (int i = 0; i < 2; ++i)
        engines[static_cast<size_t>(i)].prepare(rate, i);
    for (auto& a : source)
        a.store(0.f, std::memory_order_relaxed);
    for (auto& a : residual)
        a.store(0.f, std::memory_order_relaxed);
    setLatencySamples(0);
}

void Ghost::releaseResources() {
    reset();
}

void Ghost::reset() {
    for (auto& e : engines)
        e.reset();
    for (auto& a : source)
        a.store(0.f, std::memory_order_relaxed);
    for (auto& a : residual)
        a.store(0.f, std::memory_order_relaxed);
}

bool Ghost::isBusesLayoutSupported(const BusesLayout& l) const {
    auto s = l.getMainOutputChannelSet();
    return s == l.getMainInputChannelSet()
           && (s == juce::AudioChannelSet::mono() || s == juce::AudioChannelSet::stereo());
}

double Ghost::getTailLengthSeconds() const {
    if (raw[13]->load(std::memory_order_relaxed) > .5f)
        return 0.0;
    const bool frozen = raw[12]->load(std::memory_order_relaxed) > .5f;
#if JucePlugin_Build_VST3
    if (frozen)
        return std::numeric_limits<double>::infinity();
#endif
    if (frozen)
        return 20.0;
    return static_cast<double>(raw[1]->load(std::memory_order_relaxed)) + 0.1;
}

void Ghost::run(juce::AudioBuffer<float>& b, bool forced) {
    juce::ScopedNoDenormals guard;
    const int totalChannels = b.getNumChannels();
    const int numSamples = b.getNumSamples();
    if (totalChannels <= 0 || numSamples <= 0)
        return;

    Controls p{
        raw[0]->load(std::memory_order_relaxed) * .01f,
        raw[1]->load(std::memory_order_relaxed),
        raw[2]->load(std::memory_order_relaxed) * .01f,
        raw[3]->load(std::memory_order_relaxed) * .01f,
        raw[4]->load(std::memory_order_relaxed) * .01f,
        raw[5]->load(std::memory_order_relaxed),
        raw[6]->load(std::memory_order_relaxed) * .01f,
        raw[7]->load(std::memory_order_relaxed) * .01f,
        raw[8]->load(std::memory_order_relaxed) * .01f,
        raw[9]->load(std::memory_order_relaxed) * .01f,
        raw[10]->load(std::memory_order_relaxed) * .01f,
        raw[11]->load(std::memory_order_relaxed) * .01f,
        raw[12]->load(std::memory_order_relaxed) > .5f
    };
    const bool bypass = forced || raw[13]->load(std::memory_order_relaxed) > .5f;
    const int activeChannels = std::min(totalChannels, static_cast<int>(engines.size()));

    for (int ch = 0; ch < activeChannels; ++ch) {
        auto* samples = b.getWritePointer(ch);
        auto& eng = engines[static_cast<size_t>(ch)];
        for (int i = 0; i < numSamples; ++i)
            samples[i] = eng.tick(samples[i], p, bypass);
    }
    for (int ch = activeChannels; ch < totalChannels; ++ch) {
        if (!bypass)
            b.clear(ch, 0, numSamples);
    }

    auto& right = engines[activeChannels > 1 ? 1 : 0];
    for (size_t i = 0; i < source.size(); ++i) {
        source[i].store(std::max(engines[0].source[i], right.source[i]), std::memory_order_relaxed);
        residual[i].store(std::max(engines[0].residual[i], right.residual[i]), std::memory_order_relaxed);
    }
}

void Ghost::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer&) {
    run(b, false);
}

void Ghost::processBlockBypassed(juce::AudioBuffer<float>& b, juce::MidiBuffer&) {
    run(b, true);
}

void Ghost::setCurrentProgram(int i) {
    if (!juce::isPositiveAndBelow(i, static_cast<int>(factory.size())))
        return;
    program.store(i, std::memory_order_relaxed);
    const auto& preset = factory[static_cast<size_t>(i)];
    for (size_t k = 0; k < 12; ++k) {
        if (auto* p = state.getParameter(ids[k])) {
            const float norm = p->convertTo0to1(preset.values[k]);
            p->setValueNotifyingHost(norm);
        }
    }
}

void Ghost::getStateInformation(juce::MemoryBlock& data) {
    auto v = state.copyState();
    v.setProperty("program", program.load(std::memory_order_relaxed), nullptr);
    if (auto x = v.createXml())
        copyXmlToBinary(*x, data);
}

void Ghost::setStateInformation(const void* ptr, int len) {
    if (auto x = getXmlFromBinary(ptr, len)) {
        auto v = juce::ValueTree::fromXml(*x);
        if (v.isValid() && v.hasType(state.state.getType())) {
            program.store(juce::jlimit(0, static_cast<int>(factory.size()) - 1, int(v.getProperty("program", 0))),
                          std::memory_order_relaxed);
            state.replaceState(v);
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new Ghost();
}
