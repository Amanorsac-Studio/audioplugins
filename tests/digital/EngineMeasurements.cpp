// Measurements for the engines the sound audit called out. Built once per
// product; each runs the measurements that belong to it.
//
//   D01 PRISM EQ        slopes are real, oversampling and linear phase report
//                       latency and keep the magnitude, auto gain matches level,
//                       dynamics do not depend on buffer size
//   D02 FLUX            dynamics do not depend on buffer size
//   D04 PULSE LIMITER   true peaks of the output never pass the ceiling, the
//                       loudness target is reached, latency is as reported,
//                       no clicks, buffer-size independent

#include <juce_audio_utils/juce_audio_utils.h>

#include "common/audio/PluginProcessor.h"
#include "common/dsp/TruePeakLimiter.h"

#include <algorithm>
#include <cmath>
#include <iostream>

using namespace amanorsac;

namespace
{
int failures = 0;
constexpr double rate = 48000.0;

void check(bool ok, const juce::String& what)
{
    std::cout << (ok ? "  ok    " : "  FAIL  ") << what << "\n";
    if (! ok) ++failures;
}

void set(PluginProcessor& p, const juce::String& id, float value)
{
    if (auto* parameter = p.state.getParameter(id)) parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
    else { std::cout << "  FAIL  no such control: " << id << "\n"; ++failures; }
}

std::unique_ptr<PluginProcessor> fresh(int block = 256)
{
    auto p = std::make_unique<PluginProcessor>();
    p->setPlayConfigDetails(2, 2, rate, block);
    return p;
}

juce::AudioBuffer<float> run(PluginProcessor& p, juce::AudioBuffer<float> audio, int block = 256)
{
    juce::MidiBuffer midi;
    for (int start = 0; start < audio.getNumSamples(); start += block)
    {
        const auto count = juce::jmin(block, audio.getNumSamples() - start);
        juce::AudioBuffer<float> view(audio.getArrayOfWritePointers(), audio.getNumChannels(), start, count);
        p.processBlock(view, midi);
    }
    return audio;
}

juce::AudioBuffer<float> sine(double seconds, float frequency, float level, int channels = 2, double phase = 0.0)
{
    juce::AudioBuffer<float> b(channels, static_cast<int>(rate * seconds));
    for (int i = 0; i < b.getNumSamples(); ++i)
        for (int c = 0; c < channels; ++c)
            b.setSample(c, i, level * static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * frequency * i / rate + phase)));
    return b;
}

juce::AudioBuffer<float> noise(double seconds, float level, int seed = 3)
{
    juce::Random random(seed);
    juce::AudioBuffer<float> b(2, static_cast<int>(rate * seconds));
    float pl = 0.0f, pr = 0.0f;
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        pl = 0.96f * pl + 0.25f * (random.nextFloat() * 2.0f - 1.0f);
        pr = 0.96f * pr + 0.25f * (random.nextFloat() * 2.0f - 1.0f);
        b.setSample(0, i, level * pl);
        b.setSample(1, i, level * pr);
    }
    return b;
}

double rms(const juce::AudioBuffer<float>& b, int from, int to, int channel = 0)
{
    double sum = 0.0; int n = 0;
    for (int i = juce::jmax(0, from); i < juce::jmin(to, b.getNumSamples()); ++i, ++n) sum += double(b.getSample(channel, i)) * b.getSample(channel, i);
    return n > 0 ? std::sqrt(sum / n) : 0.0;
}

float peakIn(const juce::AudioBuffer<float>& b, int from, int to)
{
    float peak = 0.0f;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = juce::jmax(0, from); i < juce::jmin(to, b.getNumSamples()); ++i) peak = juce::jmax(peak, std::abs(b.getSample(c, i)));
    return peak;
}

float maxDifference(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, int from = 0)
{
    float worst = 0.0f;
    for (int c = 0; c < a.getNumChannels(); ++c)
        for (int i = from; i < juce::jmin(a.getNumSamples(), b.getNumSamples()); ++i)
            worst = juce::jmax(worst, std::abs(a.getSample(c, i) - b.getSample(c, i)));
    return worst;
}

/** Magnitude of the output sine relative to the input, in dB, over the steady part. */
double gainAt(PluginProcessor& p, float frequency, int skip = 24000)
{
    const auto in = sine(2.0, frequency, 0.1f);
    const auto out = run(p, in);
    return 20.0 * std::log10(rms(out, skip, out.getNumSamples()) / juce::jmax(1.0e-12, rms(in, skip, in.getNumSamples())));
}

/** Independent 16x true-peak measurement of a buffer. */
float truePeak(const juce::AudioBuffer<float>& b, int from = 0)
{
    float worst = 0.0f;
    for (int c = 0; c < b.getNumChannels(); ++c)
    {
        dsp::TruePeakDetector detector;
        detector.setPhases(16);
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const auto peak = detector.push(b.getSample(c, i));
            if (i >= from + dsp::TruePeakDetector::tapsPerPhase) worst = juce::jmax(worst, peak);
        }
    }
    return worst;
}

float spikiness(const juce::AudioBuffer<float>& b, int from, int to)
{
    std::vector<float> values;
    for (int i = juce::jmax(2, from); i < juce::jmin(to, b.getNumSamples()); ++i)
        values.push_back(std::abs(b.getSample(0, i) - 2.0f * b.getSample(0, i - 1) + b.getSample(0, i - 2)));
    if (values.size() < 1000) return 0.0f;
    std::sort(values.begin(), values.end());
    return values.back() / juce::jmax(1.0e-9f, values[static_cast<size_t>(values.size() * 0.995)]);
}

// ================================================================== PRISM
void flatPrism(PluginProcessor& p)
{
    for (int b = 1; b <= 24; ++b) set(p, "band." + juce::String(b).paddedLeft('0', 2) + ".enabled", 0.0f);
    set(p, "auto_gain", 0.0f);
    set(p, "color_amount", 0.0f);
    set(p, "processing_quality", 2.0f);
    set(p, "oversampling", 0.0f);
}

void prismChecks()
{
    {
        // A low cut's slope must be what the knob says.
        for (const auto slope : { 6.0f, 24.0f, 48.0f, 96.0f })
        {
            auto p = fresh();
            flatPrism(*p);
            set(*p, "band.01.enabled", 1.0f); set(*p, "band.01.type", 3.0f); set(*p, "band.01.frequency", 1000.0f);
            set(*p, "band.01.q", 0.7071f); set(*p, "band.01.slope", slope);
            p->prepareToPlay(rate, 256);
            const auto at707 = gainAt(*p, 707.1f);
            auto q = fresh(); flatPrism(*q);
            set(*q, "band.01.enabled", 1.0f); set(*q, "band.01.type", 3.0f); set(*q, "band.01.frequency", 1000.0f);
            set(*q, "band.01.q", 0.7071f); set(*q, "band.01.slope", slope);
            q->prepareToPlay(rate, 256);
            const auto at500 = gainAt(*q, 500.0f);
            const auto measured = (at707 - at500) * 2.0;   // dB per octave, from the half octave below the corner
            check(std::abs(measured - slope) < slope * 0.15f + 1.0f,
                  "low cut set to " + juce::String(slope, 0) + " dB/oct measures " + juce::String(measured, 1) + " dB/oct");
        }
    }
    {
        // Oversampling and linear phase keep the curve and report their latency.
        struct Mode { const char* name; float quality, oversampling; };
        for (const auto& mode : { Mode { "eco", 0, 0 }, Mode { "high 4x", 2, 2 }, Mode { "linear phase", 3, 0 } })
        {
            auto p = fresh();
            flatPrism(*p);
            set(*p, "band.01.enabled", 1.0f); set(*p, "band.01.type", 0.0f); set(*p, "band.01.frequency", 2000.0f);
            set(*p, "band.01.q", 1.0f); set(*p, "band.01.gain", 6.0f);
            set(*p, "processing_quality", mode.quality); set(*p, "oversampling", mode.oversampling);
            p->prepareToPlay(rate, 256);
            // Settle: linear phase loads its FIR on a background thread.
            run(*p, noise(1.0, 0.1f));
            juce::Thread::sleep(300);
            run(*p, noise(0.5, 0.1f));
            const auto boost = gainAt(*p, 2000.0f);
            const auto latency = p->getLatencySamples();
            check(std::abs(boost - 6.0) < 0.6, juce::String(mode.name) + ": a +6 dB bell measures " + juce::String(boost, 2) + " dB");
            if (mode.quality == 3) check(latency >= 1000, juce::String(mode.name) + " reports its FIR latency (" + juce::String(latency) + " samples)");
            else if (mode.oversampling > 0) check(latency > 0 && latency < 200, juce::String(mode.name) + " reports oversampling latency (" + juce::String(latency) + " samples)");
            else check(latency == 0, juce::String(mode.name) + " reports zero latency");
        }
    }
    {
        // Linear phase really is: an impulse comes out symmetric about its centre.
        auto p = fresh();
        flatPrism(*p);
        set(*p, "band.01.enabled", 1.0f); set(*p, "band.01.type", 0.0f); set(*p, "band.01.frequency", 1000.0f);
        set(*p, "band.01.q", 2.0f); set(*p, "band.01.gain", 9.0f); set(*p, "processing_quality", 3.0f);
        p->prepareToPlay(rate, 256);
        run(*p, noise(1.0, 0.1f)); juce::Thread::sleep(300); run(*p, noise(0.5, 0.1f));
        juce::AudioBuffer<float> impulse(2, 24000); impulse.clear(); impulse.setSample(0, 2000, 1.0f); impulse.setSample(1, 2000, 1.0f);
        const auto out = run(*p, impulse);
        int centre = 0; for (int i = 0; i < out.getNumSamples(); ++i) if (std::abs(out.getSample(0, i)) > std::abs(out.getSample(0, centre))) centre = i;
        double asym = 0.0, energy = 0.0;
        for (int k = 1; k < 1500 && centre - k >= 0 && centre + k < out.getNumSamples(); ++k)
        {
            asym += std::abs(out.getSample(0, centre - k) - out.getSample(0, centre + k));
            energy += std::abs(out.getSample(0, centre - k)) + std::abs(out.getSample(0, centre + k));
        }
        check(energy > 0 && asym / energy < 0.02, "linear phase impulse response is symmetric (asymmetry " + juce::String(asym / juce::jmax(1.0e-9, energy) * 100.0, 2) + " %)");
        check(centre - 2000 == p->getLatencySamples(), "linear phase delay equals the reported latency (" + juce::String(centre - 2000) + " vs " + juce::String(p->getLatencySamples()) + ")");
    }
    {
        // Auto gain matches level rather than guessing.
        auto p = fresh();
        flatPrism(*p);
        set(*p, "band.01.enabled", 1.0f); set(*p, "band.01.type", 1.0f); set(*p, "band.01.frequency", 300.0f); set(*p, "band.01.gain", 8.0f);
        set(*p, "band.02.enabled", 1.0f); set(*p, "band.02.type", 2.0f); set(*p, "band.02.frequency", 3000.0f); set(*p, "band.02.gain", 6.0f);
        set(*p, "auto_gain", 1.0f);
        p->prepareToPlay(rate, 256);
        const auto in = noise(4.0, 0.2f);
        const auto out = run(*p, in);
        const auto from = out.getNumSamples() - 48000;
        const auto change = 20.0 * std::log10(rms(out, from, out.getNumSamples()) / rms(in, from, in.getNumSamples()));
        check(std::abs(change) < 1.0, "auto gain holds the level with +8 and +6 dB shelves engaged (change " + juce::String(change, 2) + " dB)");
    }
    {
        // Dynamics must not depend on the host buffer size.
        auto configure = [](PluginProcessor& p)
        {
            flatPrism(p);
            set(p, "band.01.enabled", 1.0f); set(p, "band.01.type", 0.0f); set(p, "band.01.frequency", 1500.0f);
            set(p, "band.01.q", 1.0f); set(p, "band.01.dynamic_mode", 1.0f); set(p, "band.01.threshold", -30.0f);
            set(p, "band.01.dynamic_range", 12.0f); set(p, "band.01.attack", 5.0f); set(p, "band.01.release", 120.0f);
        };
        const auto in = noise(2.0, 0.4f, 9);
        auto small = fresh(64); configure(*small); small->prepareToPlay(rate, 64);
        auto large = fresh(1024); configure(*large); large->prepareToPlay(rate, 1024);
        const auto diff = maxDifference(run(*small, in, 64), run(*large, in, 1024));
        check(diff < 1.0e-3f, "dynamic band gives the same output at 64 and 1024 sample buffers (difference " + juce::String(diff, 6) + ")");
    }
}

// ================================================================== FLUX
void fluxChecks()
{
    auto configure = [](PluginProcessor& p)
    {
        set(p, "band_count", 2.0f); set(p, "adaptive", 0.0f);
        set(p, "band.01.frequency", 400.0f); set(p, "band.01.threshold", -30.0f); set(p, "band.01.range", -8.0f); set(p, "band.01.attack", 3.0f); set(p, "band.01.release", 100.0f);
        set(p, "band.02.frequency", 4000.0f); set(p, "band.02.threshold", -32.0f); set(p, "band.02.range", -6.0f); set(p, "band.02.attack", 2.0f); set(p, "band.02.release", 80.0f);
    };
    const auto in = noise(2.0, 0.4f, 9);
    auto small = fresh(64); configure(*small); small->prepareToPlay(rate, 64);
    auto large = fresh(1024); configure(*large); large->prepareToPlay(rate, 1024);
    const auto diff = maxDifference(run(*small, in, 64), run(*large, in, 1024));
    check(diff < 1.0e-3f, "dynamic bands give the same output at 64 and 1024 sample buffers (difference " + juce::String(diff, 6) + ")");

    auto p = fresh(); configure(*p); p->prepareToPlay(rate, 256);
    const auto out = run(*p, sine(2.0, 400.0f, 0.3f));
    const auto spike = spikiness(out, 4800, out.getNumSamples());
    check(spike < 3.0f, "gain changes are smooth, no stepping (worst spike " + juce::String(spike, 2) + "x)");
}

// ================================================================== LIMITER
void limiterSetup(PluginProcessor& p, float threshold, float ceiling, float lookahead = 1.0f, int oversampling = 2)
{
    set(p, "threshold", threshold); set(p, "ceiling", ceiling); set(p, "lookahead", lookahead);
    set(p, "oversampling", static_cast<float>(oversampling)); set(p, "true_peak", 1.0f);
    set(p, "transient_preserve", 0.0f); set(p, "release", 100.0f); set(p, "style", 1.0f); set(p, "target_enable", 0.0f); set(p, "target_lufs", -9.0f);
}

void limiterChecks()
{
    {
        // Loud noise driven hard: the output's true peak stays under the ceiling.
        for (const auto ceilingDb : { -1.0f, -0.3f })
        {
            auto p = fresh();
            limiterSetup(*p, -12.0f, ceilingDb, 1.5f, 2);
            p->prepareToPlay(rate, 256);
            const auto out = run(*p, noise(3.0, 0.8f));
            const auto peakDb = juce::Decibels::gainToDecibels(truePeak(out, 4800));
            check(peakDb <= ceilingDb + 0.1f, "true peak of the output stays under a " + juce::String(ceilingDb, 1) + " dBTP ceiling (measured " + juce::String(peakDb, 2) + " dBTP)");
        }
    }
    {
        // The classic inter-sample case: a tone near a quarter of the sample rate
        // whose samples sit below its real peaks.
        auto p = fresh();
        limiterSetup(*p, -6.0f, -1.0f, 1.5f, 3);
        p->prepareToPlay(rate, 256);
        const auto out = run(*p, sine(2.0, 12000.0f, 0.9f, 2, juce::MathConstants<double>::pi / 4.0));
        const auto peakDb = juce::Decibels::gainToDecibels(truePeak(out, 4800));
        check(peakDb <= -0.9f, "inter-sample peaks of a 12 kHz tone are caught (true peak " + juce::String(peakDb, 2) + " dBTP)");
    }
    {
        // Sample-peak mode must miss them, or the true-peak mode is not doing anything.
        auto p = fresh();
        limiterSetup(*p, -6.0f, -1.0f, 1.5f, 0);
        set(*p, "true_peak", 0.0f);
        p->prepareToPlay(rate, 256);
        const auto out = run(*p, sine(2.0, 12000.0f, 0.9f, 2, juce::MathConstants<double>::pi / 4.0));
        const auto samplePeak = juce::Decibels::gainToDecibels(peakIn(out, 4800, out.getNumSamples()));
        const auto realPeak = juce::Decibels::gainToDecibels(truePeak(out, 4800));
        check(samplePeak <= -0.9f && realPeak > samplePeak + 0.3f,
              "with true peak off, samples obey the ceiling while the real peak overshoots (" + juce::String(samplePeak, 2) + " vs " + juce::String(realPeak, 2) + " dBTP)");
    }
    {
        // Latency reported equals delay measured.
        auto p = fresh();
        limiterSetup(*p, 0.0f, -1.0f, 2.0f, 2);
        p->prepareToPlay(rate, 256);
        juce::AudioBuffer<float> click(2, 8192); click.clear(); click.setSample(0, 1000, 0.1f); click.setSample(1, 1000, 0.1f);
        const auto out = run(*p, click);
        int at = 0; for (int i = 0; i < out.getNumSamples(); ++i) if (std::abs(out.getSample(0, i)) > std::abs(out.getSample(0, at))) at = i;
        check(at - 1000 == p->getLatencySamples(), "measured delay equals the reported latency (" + juce::String(at - 1000) + " vs " + juce::String(p->getLatencySamples()) + " samples)");
    }
    {
        // Loudness target: sustained material lands near the target.
        auto p = fresh();
        limiterSetup(*p, -3.0f, -1.0f, 1.0f, 2);
        set(*p, "target_enable", 1.0f); set(*p, "target_lufs", -14.0f);
        p->prepareToPlay(rate, 256);
        auto out = run(*p, noise(14.0, 0.5f));
        dsp::LoudnessMeter meter; meter.prepare(rate, 2);
        for (int i = out.getNumSamples() - 3 * 48000; i < out.getNumSamples(); ++i) meter.push(out.getSample(0, i), out.getSample(1, i));
        const auto lufs = meter.shortTermLufs();
        check(std::abs(lufs + 14.0f) < 1.0f, "TARGET -14 LUFS: output measures " + juce::String(lufs, 1) + " LUFS");
    }
    {
        // Gain changes are smooth: a loud tone through heavy limiting has no clicks.
        auto p = fresh();
        limiterSetup(*p, -12.0f, -1.0f, 1.0f, 2);
        p->prepareToPlay(rate, 256);
        const auto out = run(*p, sine(2.0, 220.0f, 0.9f));
        const auto spike = spikiness(out, 24000, out.getNumSamples());
        check(spike < 3.0f, "heavy limiting of a tone is click-free (worst spike " + juce::String(spike, 2) + "x)");
    }
    {
        auto p = fresh(64); limiterSetup(*p, -10.0f, -1.0f, 1.0f, 2); p->prepareToPlay(rate, 64);
        auto q = fresh(1024); limiterSetup(*q, -10.0f, -1.0f, 1.0f, 2); q->prepareToPlay(rate, 1024);
        const auto in = noise(2.0, 0.6f, 5);
        const auto diff = maxDifference(run(*p, in, 64), run(*q, in, 1024), 4800);
        check(diff < 2.0e-3f, "same output at 64 and 1024 sample buffers (difference " + juce::String(diff, 6) + ")");
    }
    {
        auto p = fresh(); limiterSetup(*p, 0.0f, -0.1f, 1.0f, 2); set(*p, "target_lufs", -24.0f);
        p->prepareToPlay(rate, 256);
        juce::AudioBuffer<float> silence(2, 48000); silence.clear();
        check(peakIn(run(*p, silence), 0, 48000) < 1.0e-7f, "silence in gives silence out");
    }
}
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto id = fresh()->spec.id;
    std::cout << std::unitbuf << "== " << id << " engine measurements ==\n";
   #if AMANORSAC_LICENSING_ENABLED
    std::cout << "  note  this build enforces the licence, so output may be muted; run the test build\n";
   #endif
    if (id == "D01") prismChecks();
    else if (id == "D02") fluxChecks();
    else if (id == "D04") limiterChecks();
    else std::cout << "  this product has no engine measurements\n";
    std::cout << (failures == 0 ? "PASS" : "FAIL") << ": " << id << " measurements, " << failures << " failure(s)\n";
    return failures == 0 ? 0 : 1;
}
