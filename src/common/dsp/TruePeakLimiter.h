#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace amanorsac::dsp
{
/** Programme loudness to ITU-R BS.1770: K-weighting, then mean square over a
    sliding window. Momentary is 400 ms, short-term is 3 s. Mono-summed input
    is accepted; a stereo pair is weighted per channel and summed. */
class LoudnessMeter
{
public:
    void prepare(double sampleRate, int channels)
    {
        rate = sampleRate;
        channelCount = juce::jlimit(1, 2, channels);
        // Stage 1: high shelf (+4 dB above ~1.5 kHz). Stage 2: high-pass at ~38 Hz.
        // Coefficients from the standard, re-derived for the running sample rate.
        designShelf();
        designHighPass();
        const auto shortTerm = static_cast<size_t>(std::lround(rate * 3.0));
        const auto momentary = static_cast<size_t>(std::lround(rate * 0.4));
        for (auto& ring : rings) ring.assign(shortTerm, 0.0);
        momentaryLength = momentary;
        reset();
    }

    void reset()
    {
        for (auto& s : shelfState) s = {};
        for (auto& s : highPassState) s = {};
        for (auto& ring : rings) std::fill(ring.begin(), ring.end(), 0.0);
        position = 0;
        shortSum = momentarySum = 0.0;
    }

    /** Feeds one frame. */
    void push(float left, float right) noexcept
    {
        const std::array<float, 2> in { left, right };
        double power = 0.0;
        for (int c = 0; c < channelCount; ++c)
        {
            const auto weighted = biquad(highPassState[c], highPass, biquad(shelfState[c], shelf, in[c]));
            power += static_cast<double>(weighted) * weighted;
        }
        auto& ring = rings[0];
        const auto length = ring.size();
        const auto leaving = ring[position];
        const auto momentaryLeavingIndex = (position + length - momentaryLength) % length;
        const auto momentaryLeaving = ring[momentaryLeavingIndex];
        ring[position] = power;
        shortSum += power - leaving;
        momentarySum += power - momentaryLeaving;
        if (shortSum < 0.0) shortSum = 0.0;
        if (momentarySum < 0.0) momentarySum = 0.0;
        position = (position + 1) % length;
    }

    [[nodiscard]] float shortTermLufs() const noexcept { return toLufs(shortSum / static_cast<double>(rings[0].size())); }
    [[nodiscard]] float momentaryLufs() const noexcept { return toLufs(momentarySum / static_cast<double>(momentaryLength)); }

private:
    struct Coefficients { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };
    struct State { double z1 = 0, z2 = 0; };

    static float toLufs(double meanSquare) noexcept
    {
        return meanSquare > 1.0e-12 ? static_cast<float>(-0.691 + 10.0 * std::log10(meanSquare)) : -100.0f;
    }

    static float biquad(State& s, const Coefficients& c, float x) noexcept
    {
        const double y = c.b0 * x + s.z1;
        s.z1 = c.b1 * x - c.a1 * y + s.z2;
        s.z2 = c.b2 * x - c.a2 * y;
        return static_cast<float>(y);
    }

    void designShelf()
    {
        // BS.1770 pre-filter: f0 1681.97 Hz, Q 0.7072, gain +3.9998 dB, as a
        // high shelf, computed for any sample rate.
        const double f0 = 1681.974450955533, gainDb = 3.999843853973347, q = 0.7071752369554196;
        const double K = std::tan(juce::MathConstants<double>::pi * f0 / rate);
        const double Vh = std::pow(10.0, gainDb / 20.0), Vb = std::pow(Vh, 0.4996667741545416);
        const double a0 = 1.0 + K / q + K * K;
        shelf.b0 = (Vh + Vb * K / q + K * K) / a0;
        shelf.b1 = 2.0 * (K * K - Vh) / a0;
        shelf.b2 = (Vh - Vb * K / q + K * K) / a0;
        shelf.a1 = 2.0 * (K * K - 1.0) / a0;
        shelf.a2 = (1.0 - K / q + K * K) / a0;
    }

    void designHighPass()
    {
        const double f0 = 38.13547087602444, q = 0.5003270373238773;
        const double K = std::tan(juce::MathConstants<double>::pi * f0 / rate);
        const double a0 = 1.0 + K / q + K * K;
        highPass.b0 = 1.0 / a0;
        highPass.b1 = -2.0 / a0;
        highPass.b2 = 1.0 / a0;
        highPass.a1 = 2.0 * (K * K - 1.0) / a0;
        highPass.a2 = (1.0 - K / q + K * K) / a0;
    }

    double rate = 48000.0;
    int channelCount = 2;
    Coefficients shelf, highPass;
    std::array<State, 2> shelfState {}, highPassState {};
    std::array<std::vector<double>, 1> rings;
    size_t position = 0, momentaryLength = 1;
    double shortSum = 0.0, momentarySum = 0.0;
};

/** Finds the peak a DAC would reconstruct between samples: the signal is
    interpolated by a windowed-sinc polyphase filter and the largest magnitude
    across all phases is the true peak. BS.1770 Annex 2 uses 4x; more phases
    tighten the estimate. */
class TruePeakDetector
{
public:
    static constexpr int tapsPerPhase = 16;

    void setPhases(int phases)
    {
        phases = juce::jlimit(1, 16, phases);
        if (phases == phaseCount) return;
        phaseCount = phases;
        kernel.assign(static_cast<size_t>(phases * tapsPerPhase), 0.0f);
        // Each phase is a sinc delayed by a fraction of a sample, Blackman-windowed.
        for (int p = 0; p < phases; ++p)
            for (int t = 0; t < tapsPerPhase; ++t)
            {
                const auto x = static_cast<double>(t - tapsPerPhase / 2 + 1) - static_cast<double>(p) / phases;
                const auto sinc = std::abs(x) < 1.0e-9 ? 1.0 : std::sin(juce::MathConstants<double>::pi * x) / (juce::MathConstants<double>::pi * x);
                const auto n = (static_cast<double>(t) + 0.5 - static_cast<double>(p) / phases) / tapsPerPhase;
                const auto window = 0.42 - 0.5 * std::cos(2.0 * juce::MathConstants<double>::pi * n) + 0.08 * std::cos(4.0 * juce::MathConstants<double>::pi * n);
                kernel[static_cast<size_t>(p * tapsPerPhase + t)] = static_cast<float>(sinc * window);
            }
    }

    void reset() noexcept { history.fill(0.0f); write = 0; }

    /** Pushes one sample and returns the true peak around it. The estimate is
        for the sample tapsPerPhase/2 ago, which the caller's lookahead absorbs. */
    float push(float sample) noexcept
    {
        history[static_cast<size_t>(write)] = sample;
        write = (write + 1) % tapsPerPhase;
        auto peak = std::abs(history[static_cast<size_t>((write + tapsPerPhase / 2) % tapsPerPhase)]);
        if (phaseCount <= 1) return peak;
        for (int p = 1; p < phaseCount; ++p)
        {
            float acc = 0.0f;
            const auto* k = kernel.data() + p * tapsPerPhase;
            for (int t = 0; t < tapsPerPhase; ++t)
                acc += k[t] * history[static_cast<size_t>((write + t) % tapsPerPhase)];
            peak = juce::jmax(peak, std::abs(acc));
        }
        return peak;
    }

private:
    int phaseCount = 0;
    std::vector<float> kernel;
    std::array<float, tapsPerPhase> history {};
    int write = 0;
};

/** A look-ahead gain stage that cannot overshoot its ceiling.

    The gain the ceiling demands at each sample is run through a sliding
    minimum two windows long and then a moving average one window long. The
    average at any point only ever includes minima whose windows cover the
    sample being output, so the applied gain is never above what that sample
    needs, and the approach to a peak is a smooth ramp rather than a step. */
class LookaheadGain
{
public:
    void prepare(int maximumWindow)
    {
        capacity = juce::jmax(1, maximumWindow);
        // The monotonic queue never holds more entries than its window.
        queueIndex.assign(static_cast<size_t>(capacity * 2 + 2), 0);
        queueValue.assign(static_cast<size_t>(capacity * 2 + 2), 1.0f);
        averageHistory.assign(static_cast<size_t>(capacity + 1), 1.0f);
        reset();
    }

    void setWindow(int samples) noexcept
    {
        const auto wanted = juce::jlimit(0, capacity, samples);
        if (wanted != window) { window = wanted; reset(); }
    }

    [[nodiscard]] int latency() const noexcept { return window; }

    void reset() noexcept
    {
        std::fill(averageHistory.begin(), averageHistory.end(), 1.0f);
        head = tail = 0;
        averageWrite = 0;
        averageSum = static_cast<double>(window + 1);
        index = 0;
    }

    /** Feeds the gain the current sample wants (<= 1) and returns the gain to
        apply to the sample `latency()` behind it. */
    float push(float desired) noexcept
    {
        if (window == 0) return desired;
        const auto minimumLength = 2 * window + 1;
        // Sliding minimum over the last 2L+1 samples: a monotonic queue in a
        // fixed ring, so nothing allocates on the audio thread.
        const auto size = static_cast<long long>(queueIndex.size());
        while (tail != head && queueValue[static_cast<size_t>((tail - 1 + size) % size)] >= desired) tail = (tail - 1 + size) % size;
        queueIndex[static_cast<size_t>(tail)] = index;
        queueValue[static_cast<size_t>(tail)] = desired;
        tail = (tail + 1) % size;
        while (queueIndex[static_cast<size_t>(head)] <= index - minimumLength) head = (head + 1) % size;
        const auto minimum = queueValue[static_cast<size_t>(head)];
        ++index;

        // Moving average over the last L+1 minima.
        const auto averageLength = window + 1;
        auto& slot = averageHistory[static_cast<size_t>(averageWrite)];
        averageSum += static_cast<double>(minimum) - slot;
        slot = minimum;
        averageWrite = (averageWrite + 1) % averageLength;
        return juce::jlimit(0.0f, 1.0f, static_cast<float>(averageSum / averageLength));
    }

private:
    int capacity = 1, window = 0;
    std::vector<long long> queueIndex;
    std::vector<float> queueValue, averageHistory;
    long long head = 0, tail = 0;
    int averageWrite = 0;
    double averageSum = 1.0;
    long long index = 0;
};
}
