#pragma once

#include "AnalogChassis.h"

namespace amanorsac::hw
{
/** Analog faceplates with generated Kente material and black/brass knob caps.
    Panels, live pointers, controls and legends share one coordinate system.
    The raster assets contain no baked-in parameter states or labels. */
class AnalogWorkbench : public AnalogChassis
{
public:
    static constexpr int width = 1440, height = 900;

    explicit AnalogWorkbench(ProductHost owner) : AnalogChassis(std::move(owner))
    {
        kenteFinish = host.spec->id.startsWith("A");
        accent = kenteFinish ? juce::Colour(0xfff49b28) : analog::Palette::forProduct(host.spec->id).accent;
        keyAccent = accent;
        getProperties().set("amanorsac.layoutVersion", kenteFinish ? 3 : 2);
        setSize(width, height);
    }

    ~AnalogWorkbench() override { attachments.clear(); }

    void paint(juce::Graphics& g) override
    {
        g.drawImageAt(background, 0, 0);
        brandPrint.draw(g, kenteFinish ? juce::Rectangle<float>(30, 22, 160, 58)
                                     : juce::Rectangle<float>(34, 28, 146, 46), 0.95f);
        text(g, host.spec->displayName.toUpperCase(), { 204, 30, 340, 28 }, kenteFinish ? 27.0f : 25.0f,
             kenteFinish ? juce::Colour(0xfff0e6d2) : cText, true, false);
        text(g, host.spec->primaryRole.toUpperCase(), { 205, 62, 340, 18 }, 12, accent, true, false);
        for (const auto& caption : captions)
            text(g, caption.text, caption.bounds, caption.size, caption.colour, caption.bold);
        text(g, "ANALOG COLLECTION   /   " + host.spec->id,
             { 32, 851, 330, 28 }, 12, cMuted, true, false);
        text(g, "DOUBLE-CLICK VALUE TO TYPE   /   CTRL-CLICK KNOB TO RESET",
             { 432, 851, 740, 28 }, 12, cMuted, false);
    }

    void resized() override
    {
        layoutTopBar(558, 34, 42, width - 28, { 62, 62, 66, 48, 48, 48, 48 });
    }

protected:
    struct Caption { juce::String text; juce::Rectangle<int> bounds; float size; juce::Colour colour; bool bold; };

    class Readout final : public juce::Component
    {
    public:
        Readout(HeritageKnob& control, const ParameterDescriptor& description, bool kente)
            : knob(control), descriptor(description), warm(kente)
        {
            setTitle(description.name + " value");
            setDescription("Double-click to enter a value. " + description.rangeText);
            setMouseCursor(juce::MouseCursor::IBeamCursor);
        }
        void mouseDoubleClick(const juce::MouseEvent&) override
        {
            juce::CallOutBox::launchAsynchronously(std::make_unique<ValueEntry>(knob), getScreenBounds(), nullptr);
        }
        void paint(juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().reduced(0.5f);
            g.setColour(juce::Colour(warm ? 0xff0b0b09 : 0xff131619)); g.fillRoundedRectangle(r, 4);
            g.setColour(warm ? cGold.withAlpha(isMouseOver() ? 0.9f : 0.5f)
                             : juce::Colour(isMouseOver() ? 0xff777c7f : 0xff383d40));
            g.drawRoundedRectangle(r, 4, 1);
            auto value = static_cast<float>(knob.getValue());
            auto unit = descriptor.unit;
            if (unit == "Hz" && std::abs(value) >= 1000) { value *= 0.001f; unit = "kHz"; }
            const auto decimals = unit == "kHz" || std::abs(value) < 10 ? 2 : 1;
            auto number = juce::String(value, decimals).trimCharactersAtEnd("0").trimCharactersAtEnd(".");
            if (number == "-0") number = "0";
            if (unit.isNotEmpty()) number += " " + unit;
            g.setColour(warm ? juce::Colour(0xfff0e6d2) : cText);
            g.setFont(juce::FontOptions("Consolas", warm ? 19.0f : 17.0f, juce::Font::plain));
            g.drawText(number, getLocalBounds(), juce::Justification::centred, false);
        }
    private:
        HeritageKnob& knob;
        ParameterDescriptor descriptor;
        bool warm;
    };

    static void text(juce::Graphics& g, const juce::String& value, juce::Rectangle<int> bounds,
                     float size, juce::Colour colour, bool bold, bool centred = true)
    {
        g.setColour(colour); g.setFont(analog::labelFont(size, bold));
        g.drawText(value, bounds, centred ? juce::Justification::centred : juce::Justification::centredLeft, false);
    }

    void label(juce::String title, int x, int y, int w, float size = 17, juce::Colour colour = cText)
    {
        if (kenteFinish) { size += 1; if (colour == cText) colour = juce::Colour(0xfff0e6d2); }
        captions.push_back({ std::move(title), { x, y, w, 24 }, size, colour, true });
    }

    void panel(juce::Rectangle<int> area, const juce::String& title = {})
    {
        panels.push_back(area);
        if (title.isNotEmpty()) captions.push_back({ title, area.withHeight(28).reduced(20, 0).translated(0, 12), 14, accent, true });
    }

    HeritageKnob* control(const juce::String& id, const juce::String& title, int cx, int cy,
                          int size = 76, juce::Colour tint = {})
    {
        const auto* d = find(*host.spec, id);
        if (d == nullptr) return nullptr;
        std::unique_ptr<HeritageKnob> knob;
        addKnob(knob, id, static_cast<float>(size), juce::Colour(kenteFinish ? 0xff252421 : 0xff343a3d),
                tint.isTransparent() ? accent : tint, 13, 3, {}, 13);
        knob->setBounds(cx - (size + 36) / 2, cy - (size + 36) / 2, size + 36, size + 36);
        knob->getProperties().set("amanorsac.parameterId", id);
        knob->getProperties().set("amanorsac.kenteFinish", kenteFinish);
        label(title, cx - 108, cy - size / 2 - 42, 216, 16);
        auto value = std::make_unique<Readout>(*knob, *d, kenteFinish);
        const auto readoutWidth = size < 52 ? 96 : 122;
        value->setBounds(cx - readoutWidth / 2, cy + size / 2 + 24, readoutWidth, 30);
        value->getProperties().set("amanorsac.parameterId", id);
        addAndMakeVisible(*value);
        values.push_back(std::move(value));
        auto* raw = knob.get();
        controls.push_back(std::move(knob));
        represented.addIfNotAlreadyThere(id);
        return raw;
    }

    void toggle(const juce::String& id, const juce::String& title, juce::Rectangle<int> area)
    {
        if (find(*host.spec, id) == nullptr) return;
        std::unique_ptr<PanelKey> key;
        addKey(key, id, title, accent);
        key->setTitle(title); key->setDescription("Toggle " + title);
        key->getProperties().set("amanorsac.parameterId", id);
        key->getProperties().set("amanorsac.kenteFinish", kenteFinish);
        key->setBounds(area);
        ownedKeys.push_back(std::move(key)); represented.addIfNotAlreadyThere(id);
    }

    void choices(const juce::String& id, const juce::String& title, juce::Rectangle<int> area,
                 juce::StringArray names = {})
    {
        const auto* d = find(*host.spec, id);
        if (d == nullptr) return;
        if (names.isEmpty()) for (auto name : d->choices) names.add(name.replaceCharacter('_', ' ').toUpperCase());
        if (title.isNotEmpty()) label(title, area.getX(), area.getY() - 32, area.getWidth(), 14, cMuted);
        const auto count = juce::jmin(names.size(), d->kind == ParameterDescriptor::Kind::boolean ? 2 : d->choices.size());
        const auto cell = (area.getWidth() - 6 * (count - 1)) / juce::jmax(1, count);
        for (int i = 0; i < count; ++i)
        {
            std::unique_ptr<PanelKey> key;
            addChoiceKey(key, id, i, names[i]);
            key->setTitle(title + " " + names[i]);
            key->getProperties().set("amanorsac.parameterId", id);
            key->getProperties().set("amanorsac.kenteFinish", kenteFinish);
            key->setBounds(area.getX() + i * (cell + 6), area.getY(), cell, area.getHeight());
            ownedKeys.push_back(std::move(key));
        }
        represented.addIfNotAlreadyThere(id);
    }

    void ladder(juce::Rectangle<int> area, bool input)
    {
        auto toLevel = [](float peak)
        {
            return juce::jlimit(0.0f, 1.0f, juce::jmap(juce::Decibels::gainToDecibels(juce::jmax(peak, 1.0e-6f)), -60.0f, 18.0f, 0.0f, 1.0f));
        };
        auto meter = std::make_unique<HeritageLedMeter>(
            [this, input, toLevel] { return toLevel(input ? host.peakIn(0) : host.peakOut(0)); },
            [this, input, toLevel] { return toLevel(input ? host.peakIn(1) : host.peakOut(1)); });
        meter->setAccent(accent); meter->setBounds(area); addAndMakeVisible(*meter);
        meter->getProperties().set("amanorsac.kenteFinish", kenteFinish);
        meters.push_back(std::move(meter));
    }

    void reduction(juce::Rectangle<int> area)
    {
        auto meter = std::make_unique<HeritageVu>([this] { return juce::jlimit(0.0f, 1.0f, -host.reductionDb() / 20.0f); });
        meter->setGainReductionScale(true); meter->setBounds(area); addAndMakeVisible(*meter);
        vus.push_back(std::move(meter));
    }

    void rails(bool heritage = false)
    {
        panel({ 16, 112, 200, 724 }, "INPUT"); panel({ 1224, 112, 200, 724 }, "OUTPUT");
        control(heritage ? "input_trim" : "input", "TRIM", 116, 236, 82);
        control(heritage ? "output_trim" : "output", "TRIM", 1324, 236, 82);
        if (find(*host.spec, "pad") != nullptr || find(*host.spec, "external_sc") != nullptr)
        {
            toggle("phase", "PHASE", { 32, 346, 84, 40 });
            toggle("pad", "PAD", { 128, 346, 72, 40 });
            toggle("external_sc", "EXT SC", { 128, 346, 72, 40 });
        }
        else toggle("phase", "POLARITY", { 48, 346, 136, 40 });
        const juce::String filter = find(*host.spec, "sc_hpf") != nullptr ? "sc_hpf" : "hpf";
        const auto* filterSpec = find(*host.spec, filter);
        if (filterSpec != nullptr && filterSpec->kind != ParameterDescriptor::Kind::boolean)
            control(filter, filter == "sc_hpf" ? "SIDECHAIN HPF" : "HIGH PASS", 116, 478, 66);
        else if (filterSpec != nullptr) toggle(filter, "HIGH PASS", { 48, 444, 136, 40 });
        if (heritage) toggle("filter_in", "FILTER IN", { 48, 584, 136, 40 });
        else if (find(*host.spec, "hpf_in") != nullptr) toggle("hpf_in", "FILTER IN", { 48, 584, 136, 40 });
        if (filter == "sc_hpf") toggle("hpf", "INPUT HPF", { 48, 584, 136, 40 });
        control("mix", "DRY / WET", 1324, 478, 66);
        ladder({ 48, 630, 136, 182 }, true); ladder({ 1256, 630, 136, 182 }, false);
        toggle("bypass", "BYPASS", { 1256, 848, 136, 40 });
    }

    void finish()
    {
        // Fail loudly in development if a new parameter has not been placed.
        for (const auto& d : host.spec->parameters) { juce::ignoreUnused(d); jassert(represented.contains(d.id)); }
        buildTopBar();
        if (kenteFinish)
        {
            for (auto* child : getChildren()) child->getProperties().set("amanorsac.kenteFinish", true);
            buildKenteBackground();
            resized();
            return;
        }
        background = juce::Image(juce::Image::RGB, width, height, false);
        juce::Graphics g(background);
        g.fillAll(juce::Colour(0xff141719));
        juce::ColourGradient metal(juce::Colour(0xff323638), 0, 0, juce::Colour(0xff202426), 0, height, false);
        g.setGradientFill(metal); g.fillRoundedRectangle({ 6.0f, 6.0f, width - 12.0f, height - 12.0f }, 12);
        juce::Random grain(601);
        for (int i = 0; i < 24000; ++i)
        {
            g.setColour(juce::Colours::white.withAlpha(grain.nextFloat() * 0.025f));
            g.fillRect(grain.nextInt(width - 16) + 8, grain.nextInt(height - 16) + 8, 1, 1);
        }
        g.setColour(juce::Colour(0xff101315)); g.fillRoundedRectangle(16, 16, width - 32, 80, 7);
        g.setColour(accent.withAlpha(0.65f)); g.fillRect(18, 18, 3, 76);
        for (auto area : panels)
        {
            auto r = area.toFloat();
            juce::ColourGradient face(juce::Colour(0xff282d30), r.getX(), r.getY(), juce::Colour(0xff22272a), r.getX(), r.getBottom(), false);
            g.setGradientFill(face); g.fillRoundedRectangle(r, 6);
            g.setColour(juce::Colour(0xff43494c)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1);
            g.setColour(juce::Colours::white.withAlpha(0.06f)); g.drawHorizontalLine(area.getY() + 1, r.getX() + 8, r.getRight() - 8);
        }
        // Four captive screws replace the repeated ornate frames and badges.
        for (auto p : { juce::Point<float>(10, 104), { width - 10.0f, 104 }, { 10, height - 10.0f }, { width - 10.0f, height - 10.0f } })
            analog::drawScrew(g, p, 4);
        resized();
    }

    void refreshExtras() override { for (auto& value : values) value->repaint(); }

    void buildKenteBackground()
    {
        juce::Image texture;
        int bytes = 0;
        if (const auto* data = AmanorsacBinaryData::getNamedResource("KENTE_BRONZE_TEXTURE_png", bytes))
            texture = juce::ImageFileFormat::loadFrom(data, static_cast<size_t>(bytes));
        getProperties().set("amanorsac.kenteAssetLoaded", texture.isValid() && kenteKnobImage().isValid());
        jassert(texture.isValid() && kenteKnobImage().isValid());
        background = juce::Image(juce::Image::RGB, width, height, false);
        juce::Graphics g(background);
        g.fillAll(juce::Colour(0xff17130e));
        if (texture.isValid())
        {
            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            g.drawImage(texture, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
        }
        // Tint the actual bitmap once, then mount translucent panels over it.
        // The Kente continues beneath the controls instead of forming a border.
        g.setColour(juce::Colour(0xff100e0b).withAlpha(0.27f)); g.fillAll();
        const auto inset = [&](juce::Rectangle<float> r, float opacity)
        {
            juce::ColourGradient face(juce::Colour(0xff171511).withAlpha(opacity), r.getX(), r.getY(),
                                      juce::Colour(0xff080807).withAlpha(opacity + 0.08f), r.getX(), r.getBottom(), false);
            g.setGradientFill(face); g.fillRoundedRectangle(r, 5);
            g.setColour(cGold.withAlpha(0.42f)); g.drawRoundedRectangle(r.reduced(0.5f), 5, 1);
            g.setColour(cGold.withAlpha(0.12f));
            g.drawHorizontalLine(juce::roundToInt(r.getY() + 2), r.getX() + 7, r.getRight() - 7);
        };
        inset({ 16, 16, width - 32.0f, 80 }, 0.70f);
        g.setColour(accent.withAlpha(0.8f)); g.fillRoundedRectangle(18, 22, 3, 66, 1);
        for (auto area : panels) inset(area.toFloat(), 0.68f);
        inset({ 16, 848, 368, 40 }, 0.67f);
        inset({ 420, 848, 786, 40 }, 0.67f);
        g.setColour(cGold.withAlpha(0.5f));
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 8, 1);
    }

    juce::Colour accent;
    bool kenteFinish = false;
    juce::StringArray represented;
    std::vector<juce::Rectangle<int>> panels;
    std::vector<Caption> captions;
    std::vector<std::unique_ptr<HeritageKnob>> controls;
    std::vector<std::unique_ptr<Readout>> values;
    std::vector<std::unique_ptr<PanelKey>> ownedKeys;
    std::vector<std::unique_ptr<HeritageLedMeter>> meters;
    std::vector<std::unique_ptr<HeritageVu>> vus;
    juce::Image background;
};
}
