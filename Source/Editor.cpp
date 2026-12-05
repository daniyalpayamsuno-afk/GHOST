#include "Plugin.h"
#include <BinaryData.h>

namespace {
using namespace juce;
using R = Rectangle<float>;

Image art(const char* key) {
    int n = 0;
    auto data = BinaryData::getNamedResource(key, n);
    return data ? ImageCache::getFromMemory(data, n) : Image();
}

void put(Graphics& g, const Image& img, R r) {
    if (img.isValid()) {
        g.setColour(Colours::white);
        g.drawImage(img, r, RectanglePlacement::stretchToFit);
    }
}

void label(Graphics& g, const String& text, R box, float height, float tracking = .05f) {
    Font f(FontOptions{height});
    f.setExtraKerningFactor(tracking);
    g.setFont(f);
    g.setColour(Colour(0xffdadcde));
    g.drawText(text, box, Justification::centred, false);
}

struct Dial final : Slider {
    Image cap, socket, pointer;

    void prepare(bool big) {
        setRepaintsOnMouseActivity(true);
        cap = art(big ? "primarycap_png" : "secondarycap_png");
        socket = art(big ? "primarysocket_png" : "secondarysocket_png");
        pointer = art(big ? "primarypointer_png" : "secondarypointer_png");
    }

    void paint(Graphics& g) override {
        auto bounds = getLocalBounds().toFloat();
        auto centre = bounds.getCentre();
        float size = bounds.getWidth() / (bounds.getWidth() > 200.f ? 1.20f : 1.26f);
        auto face = R(size, size).withCentre(centre);
        float radius = bounds.getWidth() * .48f;
        const float pi = MathConstants<float>::pi, start = -140.f * pi / 180.f, end = 140.f * pi / 180.f;
        float angle = start + (end - start) * float(valueToProportionOfLength(getValue()));
        auto arc = [&](float a, Colour c) {
            Path path;
            path.addCentredArc(centre.x, centre.y, radius, radius, 0.f, start, a, true);
            g.setColour(c);
            g.strokePath(path, PathStrokeType(size > 200.f ? 9.f : 4.f));
        };
        arc(end, Colour(0xff3a3b3d));
        arc(angle, isMouseOverOrDragging() ? Colours::white : Colour(0xffd5d6d8));
        put(g, socket, face.expanded(size * .02f));
        put(g, cap, face);
        if (isMouseButtonDown()) {
            g.setColour(Colours::black.withAlpha(.12f));
            g.fillEllipse(face.reduced(size * .04f));
        } else if (isMouseOver()) {
            g.setColour(Colours::white.withAlpha(.06f));
            g.drawEllipse(face.reduced(size * .02f), 1.5f);
        }
        {
            Graphics::ScopedSaveState keep(g);
            g.addTransform(AffineTransform::rotation(angle, centre.x, centre.y));
            put(g, pointer, face);
        }
        if (hasKeyboardFocus(false)) {
            g.setColour(Colour(0xffdfe0e2));
            g.drawRoundedRectangle(bounds.reduced(2.f), 9.f, 2.f);
        }
    }
};

class Key final : public Button {
public:
    Key() : Button("key") { setRepaintsOnMouseActivity(true); }
    Image off, on;
    bool glowWhenActive = false;

    void paintButton(Graphics& g, bool hover, bool pressed) override {
        auto bounds = getLocalBounds().toFloat();
        if (glowWhenActive && getToggleState()) {
            g.setColour(Colours::white.withAlpha(.10f));
            g.fillRoundedRectangle(bounds.expanded(2.f), 24.f);
        }
        put(g, getToggleState() && on.isValid() ? on : off, bounds);
        if (hover || pressed) {
            g.setColour(Colours::white.withAlpha(pressed ? .20f : .10f));
            g.fillRoundedRectangle(bounds.reduced(2.f), glowWhenActive ? 22.f : 8.f);
        }
        if (hasKeyboardFocus(false)) {
            g.setColour(Colour(0xffdfe0e2));
            g.drawRoundedRectangle(bounds.reduced(2.f), glowWhenActive ? 22.f : 9.f, 2.f);
        }
    }
};

class Panel final : public Component, private Timer {
    Ghost& p;
    Image background = art("panelclean_png"), mist = art("mist_png");
    std::array<Dial, 12> knob;
    std::array<std::unique_ptr<Ghost::AP::SliderAttachment>, 12> link;
    Key freeze, bypass, previous, next, preset, save;
    std::unique_ptr<Ghost::AP::ButtonAttachment> freezeLink, bypassLink;
    static constexpr std::array<int, 12> xs = {291, 703, 945, 1180, 1414, 703, 945, 1414, 704, 945, 1180, 1414};
    static constexpr std::array<int, 12> ys = {490, 549, 549, 549, 549, 789, 789, 789, 1028, 1028, 1028, 1028};
    static constexpr std::array<const char*, 12> names = {
        "Ghost Density", "Trail Length", "Spectral Spread", "Blur",
        "Tone", "Pitch Drift", "Motion", "Mix",
        "Attack", "Shimmer", "Width", "Grain"
    };
    std::array<std::array<float, 96>, 4> trails{};
    int frames = 0;

    static File userFile() {
        return File::getSpecialLocation(File::userApplicationDataDirectory)
            .getChildFile("D.A Production/Ghost/Absence.preset");
    }

    void timerCallback() override {
        if (++frames % 3 == 0 && !freeze.getToggleState()) {
            for (size_t j = 3; j > 0; --j)
                trails[j] = trails[j - 1];
            for (size_t i = 0; i < 96; ++i)
                trails[0][i] = p.residual[i].load(std::memory_order_relaxed);
        }
        repaint();
    }

    static std::array<float, 96> smoothTrace(const std::array<float, 96>& values, float blurAmount) {
        const float w = std::clamp(blurAmount, 0.f, 1.f) * .32f;
        if (w <= .001f)
            return values;
        std::array<float, 96> out{};
        out[0] = values[0] * (1.f - w) + values[1] * w;
        for (size_t i = 1; i < 95; ++i)
            out[i] = values[i] * (1.f - 2.f * w) + (values[i - 1] + values[i + 1]) * w;
        out[95] = values[95] * (1.f - w) + values[94] * w;
        return out;
    }

    void trace(Graphics& g, const std::array<float, 96>& values, int age, Colour colour, float blurAmount) {
        const auto pts = age > 0 ? smoothTrace(values, blurAmount) : values;
        Path path;
        for (size_t i = 0; i < 96; ++i) {
            float db = Decibels::gainToDecibels(pts[i] / 160.f, -80.f);
            float x = 593.f + 923.f * float(i) / 95.f;
            float y = 393.f - 207.f * jlimit(0.f, 1.f, (db + 80.f) / 80.f) * std::pow(.87f, float(age));
            if (i == 0)
                path.startNewSubPath(x, y);
            else
                path.lineTo(x, y);
        }
        g.setColour(colour);
        g.strokePath(path, PathStrokeType(age == 0 ? 1.6f : 1.1f));
    }

    void key(Key& b, const String& title, const char* image, Rectangle<int> r) {
        b.setName(title);
        b.setTitle(title);
        b.off = art(image);
        addAndMakeVisible(b);
        b.setBounds(r);
    }

    void showPresetMenu() {
        const int numPresets = static_cast<int>(factory.size());
        const int current = jlimit(0, numPresets - 1, p.getCurrentProgram());
        PopupMenu menu;
        int id = 1;
        for (const auto& cat : categories) {
            PopupMenu sub;
            for (int j = 0; j < cat.count; ++j) {
                const int idx = cat.first + j;
                sub.addItem(id++, factory[static_cast<size_t>(idx)].name, true, idx == current);
            }
            menu.addSubMenu(cat.name, sub, true, nullptr,
                            current >= cat.first && current < cat.first + cat.count);
        }
        menu.addSeparator();
        menu.addItem(1000, "Recall saved settings", Panel::userFile().existsAsFile());
        Component::SafePointer<Panel> safe(this);
        menu.showMenuAsync(
            PopupMenu::Options().withTargetComponent(&preset),
            [safe, numPresets](int chosen) {
                if (safe == nullptr)
                    return;
                if (chosen >= 1 && chosen <= numPresets) {
                    safe->p.setCurrentProgram(chosen - 1);
                    safe->repaint();
                } else if (chosen == 1000) {
                    MemoryBlock b;
                    if (Panel::userFile().loadFileAsData(b)) {
                        safe->p.setStateInformation(b.getData(), static_cast<int>(b.getSize()));
                        safe->repaint();
                    }
                }
            });
    }

public:
    explicit Panel(Ghost& g) : p(g) {
        setSize(1536, 1200);
        for (size_t i = 0; i < 12; ++i) {
            auto& k = knob[i];
            k.setName(names[i]);
            k.setTitle(names[i]);
            k.prepare(i == 0);
            k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            k.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
            k.setWantsKeyboardFocus(true);
            addAndMakeVisible(k);
            int w = i == 0 ? 470 : 130;
            k.setBounds(xs[i] - w / 2, ys[i] - w / 2, w, w);
            link[i] = std::make_unique<Ghost::AP::SliderAttachment>(p.state, Ghost::ids[i], k);
            k.setDoubleClickReturnValue(true, factory[1].values[i]);
        }

        key(freeze, "Freeze", "freezeoff_png", {1115, 765, 129, 46});
        freeze.on = art("freezeon_png");
        freeze.glowWhenActive = true;
        freeze.setClickingTogglesState(true);

        key(bypass, "Bypass", "bypassoff_png", {1358, 32, 147, 46});
        bypass.on = art("bypasson_png");
        bypass.setClickingTogglesState(true);

        freezeLink = std::make_unique<Ghost::AP::ButtonAttachment>(p.state, "freeze", freeze);
        bypassLink = std::make_unique<Ghost::AP::ButtonAttachment>(p.state, "bypass", bypass);

        key(previous, "Previous preset", "previous_png", {748, 32, 59, 45});
        key(next, "Next preset", "next_png", {1145, 32, 59, 45});
        key(preset, "Preset menu", "preset_png", {824, 32, 306, 45});
        key(save, "Save user settings", "save_png", {1222, 32, 115, 45});

        const int numPresets = static_cast<int>(factory.size());
        previous.onClick = [this, numPresets] {
            p.setCurrentProgram((p.getCurrentProgram() + numPresets - 1) % numPresets);
            repaint();
        };
        next.onClick = [this, numPresets] {
            p.setCurrentProgram((p.getCurrentProgram() + 1) % numPresets);
            repaint();
        };
        preset.onClick = [this] { showPresetMenu(); };
        save.onClick = [this] {
            MemoryBlock b;
            p.getStateInformation(b);
            auto f = Panel::userFile();
            if (f.getParentDirectory().createDirectory().failed() || !f.replaceWithData(b.getData(), b.getSize())) {
                AlertWindow::showMessageBoxAsync(
                    MessageBoxIconType::WarningIcon, "GHOST", "Could not save your preset.");
            }
        };

        for (auto& row : trails)
            for (size_t i = 0; i < 96; ++i)
                row[i] = p.residual[i].load(std::memory_order_relaxed);
        startTimerHz(30);
    }

    void paint(Graphics& g) override {
        put(g, background, {0.f, 0.f, 1536.f, 1200.f});
        put(g, mist, {16.f, 635.f, 548.f, 247.f});

        // Replace the two missing-glyph tofu boxes in panelclean.png with crisp legend strokes
        g.setColour(Colour(0xff08090a));
        g.fillRect(R{1196.f, 156.f, 22.f, 14.f});
        g.fillRect(R{1332.f, 156.f, 20.f, 14.f});
        g.setColour(Colour(0xffdfe0e2));
        g.fillRect(R{1197.f, 161.5f, 18.f, 2.f});
        g.setColour(Colour(0xff77797a));
        g.fillRect(R{1333.f, 162.f, 17.f, 1.5f});

        for (size_t i = 0; i < 12; ++i) {
            float x = float(xs[i]), y = float(ys[i]);
            label(g,
                  String(names[i]).toUpperCase(),
                  {x - (i == 0 ? 230.f : 110.f), (i == 0 ? 216.f : y - 86.f) - 18.f, i == 0 ? 460.f : 220.f, 36.f},
                  i == 0 ? 28.f : 19.f,
                  .13f);
            float v = p.raw[i]->load(std::memory_order_relaxed);
            if (std::abs(v) < .05f)
                v = 0.f;
            String number = std::abs(v - std::round(v)) > .04f ? String(v, 1) : String(roundToInt(v));
            String value = number + (i == 1 ? " s" : i == 5 ? " cents" : "%");
            label(g, value, {x - 120.f, (i == 0 ? 739.f : y + 82.f) - 30.f, 240.f, 60.f}, i == 0 ? 46.f : 25.f);
        }
        label(g, "FREEZE", {1095.f, 687.f, 170.f, 34.f}, 19.f, .13f);

        std::array<float, 96> src{}, wet{};
        for (size_t k = 0; k < 96; ++k) {
            src[k] = p.source[k].load(std::memory_order_relaxed);
            wet[k] = p.residual[k].load(std::memory_order_relaxed);
        }
        const float blurNorm = p.raw[3]->load(std::memory_order_relaxed) * .01f;

        Graphics::ScopedSaveState clipGuard(g);
        Path displayClip;
        displayClip.addRoundedRectangle(593.f, 136.f, 927.f, 274.f, 15.f);
        g.reduceClipRegion(displayClip);
        for (int i = 3; i >= 0; --i) {
            float alpha = .38f * std::pow(.68f, float(i));
            trace(g, trails[static_cast<size_t>(i)], i + 2, Colour(0xff66686a).withAlpha(alpha), blurNorm);
        }
        trace(g, wet, 1, Colour(0xff77797a), blurNorm);
        trace(g, src, 0, Colour(0xffdfe0e2), 0.f);
    }

    void paintOverChildren(Graphics& g) override {
        const int prog = jlimit(0, static_cast<int>(factory.size()) - 1, p.getCurrentProgram());
        label(g, factory[static_cast<size_t>(prog)].name, {824.f, 32.f, 306.f, 45.f}, 18.f, .12f);
    }
};

class Editor final : public AudioProcessorEditor {
    Panel panel;

public:
    explicit Editor(Ghost& p) : AudioProcessorEditor(p), panel(p) {
        addAndMakeVisible(panel);
        setResizable(true, true);
        setResizeLimits(640, 500, 2304, 1800);
        getConstrainer()->setFixedAspectRatio(1536.0 / 1200.0);
        setSize(1280, 1000);
    }

    void resized() override {
        panel.setTransform(AffineTransform::scale(getWidth() / 1536.f, getHeight() / 1200.f));
    }
};
} // namespace

juce::AudioProcessorEditor* Ghost::createEditor() {
    return new Editor(*this);
}
