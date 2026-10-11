// Gain match for every factory bank.
//
// A preset is a tonal or dynamic choice, not a volume change. This tool loads
// each factory preset of each product, plays pink noise at a mixing level
// through the very engine the plug-in uses, and measures how much louder or
// quieter the preset leaves it. With --fix it moves the product's output
// control so the preset comes out within the tolerance, and writes the bank.
//
//   AmanorsacGainMatch <repo root> [--fix] [--tolerance dB] [--only A06,D01]
//
// Exit code is the number of presets outside the tolerance (after fixing, if
// asked), so the same binary is the CI check.

#include "common/dsp/AnalogFrontEnd.h"
#include "common/dsp/AnchorDSP.h"
#include "common/presets/PresetManager.h"
#include "common/state/PluginSpec.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <cmath>
#include <iostream>
#include <map>

namespace
{
constexpr double rate = 48000.0;
constexpr int block = 256;
constexpr float inputRmsDb = -18.0f;

class Harness final : public juce::AudioProcessor
{
public:
    explicit Harness(const amanorsac::PluginSpec& spec)
        : AudioProcessor(BusesProperties().withInput("In", juce::AudioChannelSet::stereo(), true)
                                          .withOutput("Out", juce::AudioChannelSet::stereo(), true)),
          state(*this, nullptr, "MATCH", amanorsac::PluginSpec::createParameterLayout(spec)) {}
    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainInputChannelSet() == l.getMainOutputChannelSet(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    const juce::String getName() const override { return "Match"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}
    juce::AudioProcessorValueTreeState state;
};

/** The product exactly as the plug-in runs it: console strip plus engine. */
struct Product
{
    explicit Product(const juce::String& json) : spec(amanorsac::PluginSpec::fromJson(json)), harness(spec)
    {
        frontEnd.configure(spec);
        frontEnd.prepare(rate, block);
        dsp.prepare(rate, block, 2);
    }

    void set(const juce::String& id, float v)
    {
        if (auto* parameter = harness.state.getParameter(id)) parameter->setValueNotifyingHost(parameter->convertTo0to1(v));
    }

    [[nodiscard]] const amanorsac::ParameterDescriptor* find(const juce::String& id) const
    {
        for (const auto& d : spec.parameters) if (d.id == id) return &d;
        return nullptr;
    }

    void load(const juce::DynamicObject* values)
    {
        for (const auto& d : spec.parameters) set(d.id, d.defaultValue);
        if (values != nullptr)
            for (const auto& property : values->getProperties())
                if (const auto* d = find(property.name.toString()))
                    set(d->id, amanorsac::presets::PresetManager::resolveValue(*d, property.value));
        dsp.reset();
        frontEnd.reset();
    }

    /** Level change in dB of pink noise at a mixing level, steady state. */
    float measure()
    {
        juce::Random random(21);
        constexpr int seconds = 5, skip = 2;
        juce::AudioBuffer<float> audio(2, static_cast<int>(rate) * seconds);
        float pink[2] {};
        for (int i = 0; i < audio.getNumSamples(); ++i)
            for (int c = 0; c < 2; ++c)
            {
                pink[c] = 0.985f * pink[c] + (random.nextFloat() * 2.0f - 1.0f) * 0.18f;
                audio.setSample(c, i, pink[c]);
            }
        double sum = 0.0;
        for (int c = 0; c < 2; ++c) for (int i = 0; i < audio.getNumSamples(); ++i) sum += double(audio.getSample(c, i)) * audio.getSample(c, i);
        const auto rms = std::sqrt(sum / (2.0 * audio.getNumSamples()));
        audio.applyGain(static_cast<float>(juce::Decibels::decibelsToGain(inputRmsDb) / rms));

        double inPower = 0.0, outPower = 0.0;
        const auto from = static_cast<int>(rate) * skip;
        for (int c = 0; c < 2; ++c) for (int i = from; i < audio.getNumSamples(); ++i) inPower += double(audio.getSample(c, i)) * audio.getSample(c, i);
        for (int start = 0; start < audio.getNumSamples(); start += block)
        {
            const auto count = juce::jmin(block, audio.getNumSamples() - start);
            juce::AudioBuffer<float> view(audio.getArrayOfWritePointers(), 2, start, count);
            frontEnd.processFront(view, harness.state, 2);
            dsp.process(view, harness.state, spec.id);
            frontEnd.processBack(view, harness.state, 2);
        }
        for (int c = 0; c < 2; ++c) for (int i = from; i < audio.getNumSamples(); ++i) outPower += double(audio.getSample(c, i)) * audio.getSample(c, i);
        return static_cast<float>(10.0 * std::log10(juce::jmax(1.0e-20, outPower) / juce::jmax(1.0e-20, inPower)));
    }

    amanorsac::PluginSpec spec;
    Harness harness;
    amanorsac::AnchorDSP dsp;
    amanorsac::AnalogFrontEnd frontEnd;
};

/** The controls that set a product's output level, if it has any the engine
    honours. Several means they move together, as SPECTRA's band make-ups do. */
juce::StringArray outputControls(const juce::String& id)
{
    static const std::map<juce::String, juce::StringArray> table {
        { "A01", { "output_trim" } }, { "A02", { "output" } }, { "A03", { "output" } }, { "A04", { "output" } }, { "A05", { "output" } },
        { "A06", { "output" } }, { "A07", { "output" } }, { "A08", { "output" } }, { "A09", { "output" } }, { "A10", { "output" } },
        { "D01", { "output_gain" } }, { "D02", { "output_gain" } }, { "D10", { "output_gain" } },
        { "D03", { "band.01.makeup", "band.02.makeup", "band.03.makeup", "band.04.makeup", "band.05.makeup", "band.06.makeup" } } };
    const auto it = table.find(id);
    return it == table.end() ? juce::StringArray() : it->second;
}

/** Listen, delta, solo, freeze and mono-check presets exist to sound different. */
bool isAuditionPreset(const juce::DynamicObject* values)
{
    if (values == nullptr) return false;
    for (const auto& property : values->getProperties())
    {
        const auto key = property.name.toString();
        const auto truthy = property.value.isBool() ? static_cast<bool>(property.value)
                          : property.value.isString() ? property.value.toString().equalsIgnoreCase("on") || property.value.toString().equalsIgnoreCase("true")
                          : static_cast<double>(property.value) > 0.5;
        if (truthy && (key.endsWith("listen") || key.endsWith("delta") || key.endsWith(".solo") || key == "freeze"
                       || key == "mono_check" || key == "learn" || key == "auto_learn"))
            return true;
    }
    return false;
}

/** Products whose presets are meant to change level, and are judged elsewhere. */
bool exemptFromMatching(const juce::String& id)
{
    return id == "D04";   // PULSE LIMITER presets drive to a loudness target by design
}
}

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc < 2) { std::cout << "usage: AmanorsacGainMatch <repo root> [--fix] [--tolerance dB] [--only A06,D01]\n"; return 2; }
    const juce::File root { juce::String(argv[1]) };
    bool fix = false; float tolerance = 1.0f; juce::StringArray only;
    for (int i = 2; i < argc; ++i)
    {
        const juce::String a(argv[i]);
        if (a == "--fix") fix = true;
        else if (a == "--tolerance" && i + 1 < argc) tolerance = juce::String(argv[++i]).getFloatValue();
        else if (a == "--only" && i + 1 < argc) only.addTokens(juce::String(argv[++i]), ",", "");
    }

    int outside = 0, measured = 0, fixed = 0;
    std::cout << std::unitbuf;
    for (const auto* series : { "A", "D" })
        for (int n = 1; n <= 10; ++n)
        {
            const auto id = juce::String(series) + juce::String(n).paddedLeft('0', 2);
            if (! only.isEmpty() && ! only.contains(id)) continue;
            const auto specFile = root.getChildFile("specs/plugins/" + id + ".json");
            const auto bankFile = root.getChildFile("presets/factory/" + id + "_factory.json");
            if (! specFile.existsAsFile() || ! bankFile.existsAsFile()) continue;

            Product product(specFile.loadFileAsString());
            auto bank = juce::JSON::parse(bankFile.loadFileAsString());
            auto* presets = bank.getProperty("presets", {}).getArray();
            if (presets == nullptr) continue;
            const auto controls = outputControls(id);
            const auto* descriptor = controls.isEmpty() ? nullptr : product.find(controls[0]);
            const auto exempt = exemptFromMatching(id);
            std::cout << "\n== " << id << " " << product.spec.displayName
                      << (exempt ? "  (level change is the point of these presets; reported only)" : "")
                      << (descriptor == nullptr && ! exempt ? "  (no output control; reported only)" : "") << " ==\n";

            product.load(nullptr);
            const auto defaultDelta = product.measure();
            std::cout << "  " << juce::String(defaultDelta, 2).paddedLeft(' ', 7) << " dB  Default\n";
            // Defaults are reported; a compressor at its defaults is meant to compress.

            bool changed = false;
            for (auto& entry : *presets)
            {
                auto* object = entry.getDynamicObject();
                if (object == nullptr) continue;
                const auto name = object->getProperty("name").toString();
                auto* values = object->getProperty("values").getDynamicObject();
                product.load(values);
                auto delta = product.measure();
                ++measured;
                juce::String note;
                const auto audition = isAuditionPreset(values);
                if (audition) note = "  (audition preset, reported only)";

                if (fix && ! exempt && ! audition && descriptor != nullptr && std::abs(delta) > tolerance && values != nullptr)
                {
                    // Move the output control(s) by the error, within range, then
                    // measure again: the engine is not perfectly linear in level.
                    const auto readControl = [&](const juce::String& control)
                    {
                        return values->hasProperty(control)
                            ? amanorsac::presets::PresetManager::resolveValue(*descriptor, values->getProperty(control))
                            : descriptor->defaultValue;
                    };
                    for (int pass = 0; pass < 3 && std::abs(delta) > tolerance * 0.5f; ++pass)
                    {
                        for (const auto& control : controls)
                        {
                            const auto current = juce::jlimit(descriptor->minimum, descriptor->maximum, readControl(control) - delta);
                            values->setProperty(control, std::round(current * 10.0f) / 10.0f);
                        }
                        product.load(values);
                        delta = product.measure();
                    }
                    note = "  -> " + controls[0] + (controls.size() > 1 ? " (and " + juce::String(controls.size() - 1) + " more)" : juce::String())
                         + " " + juce::String(static_cast<double>(values->getProperty(controls[0])), 1) + " dB";
                    changed = true; ++fixed;
                }
                const auto bad = ! exempt && ! audition && std::abs(delta) > tolerance;
                // Only a preset that has an output control to move counts against the build.
                if (bad && descriptor != nullptr) ++outside;
                std::cout << (bad ? "  !" : "   ") << juce::String(delta, 2).paddedLeft(' ', 6) << " dB  " << name << note << "\n";
            }
            if (changed)
            {
                juce::FileOutputStream out(bankFile);
                out.setPosition(0); out.truncate();
                juce::JSON::writeToStream(out, bank, juce::JSON::FormatOptions().withIndentLevel(2).withSpacing(juce::JSON::Spacing::multiLine));
                std::cout << "  wrote " << bankFile.getFileName() << "\n";
            }
        }
    std::cout << "\n" << measured << " presets measured, " << fixed << " adjusted, " << outside << " outside +/-" << tolerance << " dB\n";
    return outside;
}
