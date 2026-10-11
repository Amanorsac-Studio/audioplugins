#include "AnchorDSP.h"

#include <complex>

namespace amanorsac
{
namespace
{
float gainFromDb(float decibels) noexcept
{
    return juce::Decibels::decibelsToGain(decibels, -100.0f);
}
}

void AnchorDSP::Biquad::reset() noexcept
{
    z1 = 0.0f;
    z2 = 0.0f;
}

void AnchorDSP::Biquad::setPeak(double rate, float frequency, float q, float gainLinear) noexcept
{
    const auto omega = juce::MathConstants<double>::twoPi * static_cast<double>(frequency) / rate;
    const auto sine = static_cast<float>(std::sin(omega));
    const auto cosine = static_cast<float>(std::cos(omega));
    const auto alpha = sine / (2.0f * juce::jmax(0.001f, q));
    const auto amplitude = std::sqrt(juce::jmax(0.000001f, gainLinear));
    const auto a0 = 1.0f + alpha / amplitude;
    b0 = (1.0f + alpha * amplitude) / a0;
    b1 = (-2.0f * cosine) / a0;
    b2 = (1.0f - alpha * amplitude) / a0;
    a1 = (-2.0f * cosine) / a0;
    a2 = (1.0f - alpha / amplitude) / a0;
}

void AnchorDSP::Biquad::setBandPass(double rate, float frequency, float q) noexcept
{
    const auto omega = juce::MathConstants<double>::twoPi * static_cast<double>(frequency) / rate;
    const auto sine = static_cast<float>(std::sin(omega));
    const auto cosine = static_cast<float>(std::cos(omega));
    const auto alpha = sine / (2.0f * juce::jmax(0.001f, q));
    const auto a0 = 1.0f + alpha;
    b0 = alpha / a0;
    b1 = 0.0f;
    b2 = -b0;
    a1 = (-2.0f * cosine) / a0;
    a2 = (1.0f - alpha) / a0;
}

void AnchorDSP::Biquad::setNotch(double rate, float frequency, float q) noexcept
{
    const auto omega = juce::MathConstants<double>::twoPi * static_cast<double>(frequency) / rate;
    const auto sine = static_cast<float>(std::sin(omega));
    const auto cosine = static_cast<float>(std::cos(omega));
    const auto alpha = sine / (2.0f * juce::jmax(0.001f, q));
    const auto normaliser = 1.0f / (1.0f + alpha);
    b0 = normaliser;
    b1 = -2.0f * cosine * normaliser;
    b2 = normaliser;
    a1 = b1;
    a2 = (1.0f - alpha) * normaliser;
}

void AnchorDSP::Biquad::setLowPass(double rate, float frequency, float q) noexcept
{
    const auto omega = juce::MathConstants<double>::twoPi * static_cast<double>(frequency) / rate;
    const auto sine = static_cast<float>(std::sin(omega));
    const auto cosine = static_cast<float>(std::cos(omega));
    const auto alpha = sine / (2.0f * q);
    const auto a0 = 1.0f + alpha;
    b0 = ((1.0f - cosine) * 0.5f) / a0;
    b1 = (1.0f - cosine) / a0;
    b2 = b0;
    a1 = (-2.0f * cosine) / a0;
    a2 = (1.0f - alpha) / a0;
}

void AnchorDSP::Biquad::setHighPass(double rate, float frequency, float q) noexcept
{
    const auto omega = juce::MathConstants<double>::twoPi * static_cast<double>(frequency) / rate;
    const auto sine = static_cast<float>(std::sin(omega));
    const auto cosine = static_cast<float>(std::cos(omega));
    const auto alpha = sine / (2.0f * q);
    const auto a0 = 1.0f + alpha;
    b0 = ((1.0f + cosine) * 0.5f) / a0;
    b1 = (-(1.0f + cosine)) / a0;
    b2 = b0;
    a1 = (-2.0f * cosine) / a0;
    a2 = (1.0f - alpha) / a0;
}

void AnchorDSP::Biquad::setLowShelf(double rate, float frequency, float gainLinear) noexcept
{
    const auto amplitude = std::sqrt(juce::jmax(0.000001f, gainLinear));
    const auto omega = juce::MathConstants<double>::twoPi * static_cast<double>(frequency) / rate;
    const auto cosine = static_cast<float>(std::cos(omega));
    const auto sine = static_cast<float>(std::sin(omega));
    const auto alphaTerm = sine * std::sqrt(2.0f * amplitude);
    const auto a0 = (amplitude + 1.0f) + (amplitude - 1.0f) * cosine + alphaTerm;
    b0 = amplitude * ((amplitude + 1.0f) - (amplitude - 1.0f) * cosine + alphaTerm) / a0;
    b1 = 2.0f * amplitude * ((amplitude - 1.0f) - (amplitude + 1.0f) * cosine) / a0;
    b2 = amplitude * ((amplitude + 1.0f) - (amplitude - 1.0f) * cosine - alphaTerm) / a0;
    a1 = -2.0f * ((amplitude - 1.0f) + (amplitude + 1.0f) * cosine) / a0;
    a2 = ((amplitude + 1.0f) + (amplitude - 1.0f) * cosine - alphaTerm) / a0;
}

void AnchorDSP::Biquad::setHighShelf(double rate, float frequency, float gainLinear) noexcept
{
    const auto amplitude = std::sqrt(juce::jmax(0.000001f, gainLinear));
    const auto omega = juce::MathConstants<double>::twoPi * static_cast<double>(frequency) / rate;
    const auto cosine = static_cast<float>(std::cos(omega));
    const auto sine = static_cast<float>(std::sin(omega));
    const auto alphaTerm = sine * std::sqrt(2.0f * amplitude);
    const auto a0 = (amplitude + 1.0f) - (amplitude - 1.0f) * cosine + alphaTerm;
    b0 = amplitude * ((amplitude + 1.0f) + (amplitude - 1.0f) * cosine + alphaTerm) / a0;
    b1 = -2.0f * amplitude * ((amplitude - 1.0f) + (amplitude + 1.0f) * cosine) / a0;
    b2 = amplitude * ((amplitude + 1.0f) + (amplitude - 1.0f) * cosine - alphaTerm) / a0;
    a1 = 2.0f * ((amplitude - 1.0f) - (amplitude + 1.0f) * cosine) / a0;
    a2 = ((amplitude + 1.0f) - (amplitude - 1.0f) * cosine - alphaTerm) / a0;
}

void AnchorDSP::Biquad::setLowShelf(double rate, float frequency, float gainLinear, float slope) noexcept
{
    const auto amplitude = std::sqrt(juce::jmax(0.000001f, gainLinear));
    const auto omega = juce::MathConstants<double>::twoPi * static_cast<double>(frequency) / rate;
    const auto cosine = static_cast<float>(std::cos(omega));
    const auto sine = static_cast<float>(std::sin(omega));
    const auto s = juce::jlimit(0.05f, 4.0f, slope);
    const auto alpha = sine * 0.5f * std::sqrt(juce::jmax(0.0001f, (amplitude + 1.0f / amplitude) * (1.0f / s - 1.0f) + 2.0f));
    const auto beta = 2.0f * std::sqrt(amplitude) * alpha;
    const auto a0 = (amplitude + 1.0f) + (amplitude - 1.0f) * cosine + beta;
    b0 = amplitude * ((amplitude + 1.0f) - (amplitude - 1.0f) * cosine + beta) / a0;
    b1 = 2.0f * amplitude * ((amplitude - 1.0f) - (amplitude + 1.0f) * cosine) / a0;
    b2 = amplitude * ((amplitude + 1.0f) - (amplitude - 1.0f) * cosine - beta) / a0;
    a1 = -2.0f * ((amplitude - 1.0f) + (amplitude + 1.0f) * cosine) / a0;
    a2 = ((amplitude + 1.0f) + (amplitude - 1.0f) * cosine - beta) / a0;
}

void AnchorDSP::Biquad::setHighShelf(double rate, float frequency, float gainLinear, float slope) noexcept
{
    const auto amplitude = std::sqrt(juce::jmax(0.000001f, gainLinear));
    const auto omega = juce::MathConstants<double>::twoPi * static_cast<double>(frequency) / rate;
    const auto cosine = static_cast<float>(std::cos(omega));
    const auto sine = static_cast<float>(std::sin(omega));
    const auto s = juce::jlimit(0.05f, 4.0f, slope);
    const auto alpha = sine * 0.5f * std::sqrt(juce::jmax(0.0001f, (amplitude + 1.0f / amplitude) * (1.0f / s - 1.0f) + 2.0f));
    const auto beta = 2.0f * std::sqrt(amplitude) * alpha;
    const auto a0 = (amplitude + 1.0f) - (amplitude - 1.0f) * cosine + beta;
    b0 = amplitude * ((amplitude + 1.0f) + (amplitude - 1.0f) * cosine + beta) / a0;
    b1 = -2.0f * amplitude * ((amplitude - 1.0f) + (amplitude + 1.0f) * cosine) / a0;
    b2 = amplitude * ((amplitude + 1.0f) + (amplitude - 1.0f) * cosine - beta) / a0;
    a1 = 2.0f * ((amplitude - 1.0f) - (amplitude + 1.0f) * cosine) / a0;
    a2 = ((amplitude + 1.0f) - (amplitude - 1.0f) * cosine - beta) / a0;
}

void AnchorDSP::Biquad::setFirstOrderLowPass(double rate, float frequency) noexcept
{
    const auto k = static_cast<float>(std::tan(juce::MathConstants<double>::pi * static_cast<double>(frequency) / rate));
    const auto norm = 1.0f / (1.0f + k);
    b0 = k * norm; b1 = b0; b2 = 0.0f;
    a1 = (k - 1.0f) * norm; a2 = 0.0f;
}

void AnchorDSP::Biquad::setFirstOrderHighPass(double rate, float frequency) noexcept
{
    const auto k = static_cast<float>(std::tan(juce::MathConstants<double>::pi * static_cast<double>(frequency) / rate));
    const auto norm = 1.0f / (1.0f + k);
    b0 = norm; b1 = -norm; b2 = 0.0f;
    a1 = (k - 1.0f) * norm; a2 = 0.0f;
}

void AnchorDSP::Biquad::setIdentity() noexcept
{
    b0 = 1.0f; b1 = 0.0f; b2 = 0.0f; a1 = 0.0f; a2 = 0.0f;
}

float AnchorDSP::Biquad::process(float input) noexcept
{
    const auto output = b0 * input + z1;
    z1 = b1 * input - a1 * output + z2;
    z2 = b2 * input - a2 * output;
    return output;
}

void AnchorDSP::prepare(double newSampleRate, int maximumBlockSize, int channels)
{
    sampleRate = newSampleRate;
    dryBuffer.resize(static_cast<size_t>(juce::jmax(1, maximumBlockSize * channels)));
    spectraStride = static_cast<size_t>(juce::jmax(1, maximumBlockSize));
    spectraBuffer.resize(static_cast<size_t>(juce::jmax(1, channels))
                         * (spectraBands + 2) * spectraStride);
    const auto tapeDelaySamples = static_cast<size_t>(std::ceil(newSampleRate * 0.025))
                                  + static_cast<size_t>(juce::jmax(1, maximumBlockSize)) + 2;
    for (auto& delay : tapeDelay) delay.assign(tapeDelaySamples, 0.0f);
    const auto plateLineCapacity = static_cast<size_t>(std::ceil(newSampleRate * 0.09)) + 2;
    const auto preDelayCapacity = static_cast<size_t>(std::ceil(newSampleRate * 0.51)) + 2;
    for (auto& channel : plateLines)
        for (auto& line : channel) line.assign(plateLineCapacity, 0.0f);
    for (auto& delay : platePreDelay) delay.assign(preDelayCapacity, 0.0f);
    const auto limiterCapacity = static_cast<size_t>(std::ceil(newSampleRate * 0.021)) + 32
                                 + static_cast<size_t>(juce::jmax(1, maximumBlockSize)) + 2;
    for (auto& delay : limiterDelay) delay.assign(limiterCapacity, 0.0f);
    for (auto& delay : limiterDry) delay.assign(limiterCapacity, 0.0f);
    for (auto& stage : limiterLookahead) stage.prepare(static_cast<int>(std::ceil(newSampleRate * 0.02)) + 2);
    for (auto& detector : limiterDetectors) { detector.setPhases(8); detector.reset(); }
    limiterOutputMeter.prepare(newSampleRate, channels);
    limiterLoudnessTrim = 0.0f; limiterTrimCounter = 0; limiterDrive = -1.0f; limiterFastGain.fill(1.0f); limiterHold.fill(0.0f); limiterDryPosition.fill(0);
    const auto orbitCapacity = static_cast<size_t>(std::ceil(newSampleRate * 6.12))
                               + static_cast<size_t>(juce::jmax(1, maximumBlockSize)) + 2;
    for (auto& delay : orbitDelay) delay.assign(orbitCapacity, 0.0f);
    for (auto& line : spaceLines) line.assign(static_cast<size_t>(std::ceil(newSampleRate * 0.12)) + 4, 0.0f);
    for (auto& side : spaceDiffusers) for (auto& line : side) line.assign(static_cast<size_t>(std::ceil(newSampleRate * 0.03)) + 4, 0.0f);
    for (auto& line : spacePre) line.assign(static_cast<size_t>(std::ceil(newSampleRate * 0.6)) + 4, 0.0f);
    for (auto& band : fluxEnvelopes)
        for (auto& envelope : band)
            envelope.prepare(newSampleRate);
    for (auto& band : prismEnvelopes)
        for (auto& envelope : band)
            envelope.prepare(newSampleRate);
    for (auto& band : spectraEnvelopes)
        for (auto& envelope : band)
            envelope.prepare(newSampleRate);
    for (auto& envelope : analogDynamicsEnvelopes) envelope.prepare(newSampleRate);
    for (auto& envelope : deesserEnvelopes) envelope.prepare(newSampleRate);
    for (auto& band : resonanceEnvelopes)
        for (auto& envelope : band) envelope.prepare(newSampleRate);
    for (auto& envelope : orbitDuckEnvelopes) envelope.prepare(newSampleRate);

    // Heritage: 20 ms gain ramps, real 2x/4x oversampling for the character
    // stage, and a dry delay so mix/bypass stay aligned with the wet path.
    for (auto* smoother : { &heritageInputGain, &heritageOutputGain, &heritageCompensation, &heritageMix, &heritageBypass })
        smoother->reset(newSampleRate, 0.02);
    plateBypass.reset(newSampleRate, 0.02);
    plateBypass.setCurrentAndTargetValue(0.0f);
    const auto oversampledChannels = static_cast<size_t>(juce::jlimit(1, static_cast<int>(maxChannels), channels));
    for (size_t stage = 0; stage < heritageOversampling.size(); ++stage)
    {
        heritageOversampling[stage] = std::make_unique<juce::dsp::Oversampling<float>>(
            oversampledChannels, stage + 1,
            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
        heritageOversampling[stage]->initProcessing(static_cast<size_t>(juce::jmax(1, maximumBlockSize)));
    }
    for (size_t stage = 0; stage < prismOversampling.size(); ++stage)
    {
        prismOversampling[stage] = std::make_unique<juce::dsp::Oversampling<float>>(
            oversampledChannels, stage + 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
        prismOversampling[stage]->initProcessing(static_cast<size_t>(juce::jmax(1, maximumBlockSize)));
    }
    prismOversampleChoice = -1;
    // Linear phase: about 85 ms of FIR, a power of two for the FFT.
    prismFirTaps = 1;
    while (prismFirTaps < static_cast<size_t>(newSampleRate * 0.085)) prismFirTaps <<= 1;
    prismFft = std::make_unique<juce::dsp::FFT>(static_cast<int>(std::log2(prismFirTaps)));
    prismLinear.prepare({ newSampleRate, static_cast<juce::uint32>(juce::jmax(1, maximumBlockSize)), static_cast<juce::uint32>(oversampledChannels) });
    prismLinearSignature = -1.0e30f;
    prismDynamicDb.fill(0.0f); fluxDynamicDb.fill(0.0f); prismAppliedDb.fill(1.0e9f); fluxAppliedDb.fill(1.0e9f);
    prismUpdateCounter = fluxUpdateCounter = 0;
    prismInPower = prismOutPower = 0.0; prismAutoGainDb = 0.0f;
    for (auto& band : prismEnvelopes) for (auto& envelope : band) envelope.prepare(newSampleRate);
    heritageOversampleChoice = -1;
    heritageLatency = 0;
    for (auto& ring : heritageDryDelay) ring.assign(heritageDryCapacity, 0.0f);
    heritageDryPosition.fill(0);
    reset();
}

void AnchorDSP::reset()
{
    for (auto& channel : heritageFilters)
        for (auto& filter : channel)
            filter.reset();
    heritagePrevious.fill(0.0f);
    heritageInputGain.setCurrentAndTargetValue(heritageInputGain.getTargetValue());
    heritageOutputGain.setCurrentAndTargetValue(heritageOutputGain.getTargetValue());
    heritageCompensation.setCurrentAndTargetValue(heritageCompensation.getTargetValue());
    heritageMix.setCurrentAndTargetValue(heritageMix.getTargetValue());
    heritageBypass.setCurrentAndTargetValue(heritageBypass.getTargetValue());
    heritagePrimed = false;
    for (auto& oversampler : heritageOversampling) if (oversampler != nullptr) oversampler->reset();
    for (auto& oversampler : prismOversampling) if (oversampler != nullptr) oversampler->reset();
    prismLinear.reset();
    prismDynamicDb.fill(0.0f); fluxDynamicDb.fill(0.0f); prismAppliedDb.fill(1.0e9f); fluxAppliedDb.fill(1.0e9f);
    prismUpdateCounter = fluxUpdateCounter = 0;
    prismInPower = prismOutPower = 0.0; prismAutoGainDb = 0.0f;
    for (auto& channel : prismFilters) for (auto& band : channel) for (auto& stage : band) stage.reset();
    for (auto& ring : heritageDryDelay) std::fill(ring.begin(), ring.end(), 0.0f);
    heritageDryPosition.fill(0);
    for (auto& channel : prismDetectors) for (auto& filter : channel) filter.reset();
    for (auto& band : prismEnvelopes) for (auto& envelope : band) envelope.reset();
    for (auto& channel : fluxFilters)
        for (auto& filter : channel)
            filter.reset();
    for (auto& channel : fluxDetectors)
        for (auto& filter : channel)
            filter.reset();
    for (auto& band : fluxEnvelopes)
        for (auto& envelope : band)
            envelope.reset();
    for (auto& channel : spectraLowPass)
        for (auto& crossover : channel)
            for (auto& filter : crossover)
                filter.reset();
    for (auto& channel : spectraHighPass)
        for (auto& crossover : channel)
            for (auto& filter : crossover)
                filter.reset();
    for (auto& band : spectraEnvelopes)
        for (auto& envelope : band)
            envelope.reset();
    for (auto& history : spectraLinearHistory) history.fill(0.0f);
    spectraLinearPosition.fill(0);
    for (auto& channel : ironFilters)
        for (auto& filter : channel)
            filter.reset();
    for (auto& channel : consoleFilters)
        for (auto& filter : channel)
            filter.reset();
    for (auto& channel : tapeFilters)
        for (auto& filter : channel)
            filter.reset();
    for (auto& channel : valveFilters)
        for (auto& filter : channel)
            filter.reset();
    for (auto& filter : dynamicsSidechainFilters) filter.reset();
    for (auto& envelope : analogDynamicsEnvelopes) envelope.reset();
    analogProgramDb.fill(0.0f); analogHoldSamples.fill(0.0f);
    for (auto& channel : passiveEqFilters)
        for (auto& filter : channel) filter.reset();
    for (auto& channel : plateToneFilters)
        for (auto& filter : channel) filter.reset();
    for (auto& channel : plateLines)
        for (auto& line : channel) std::fill(line.begin(), line.end(), 0.0f);
    for (auto& channel : platePositions) channel.fill(0);
    for (auto& channel : plateDampingState) channel.fill(0.0f);
    for (auto& delay : platePreDelay) std::fill(delay.begin(), delay.end(), 0.0f);
    platePreDelayPosition.fill(0);
    for (auto& delay : limiterDelay) std::fill(delay.begin(), delay.end(), 0.0f);
    limiterPosition.fill(0); limiterGain.fill(1.0f); limiterPrevious.fill(0.0f);
    for (auto& delay : limiterDry) std::fill(delay.begin(), delay.end(), 0.0f);
    for (auto& stage : limiterLookahead) stage.reset();
    for (auto& detector : limiterDetectors) detector.reset();
    limiterOutputMeter.reset(); limiterLoudnessTrim = 0.0f; limiterTrimCounter = 0; limiterDrive = -1.0f; limiterFastGain.fill(1.0f); limiterHold.fill(0.0f); limiterDryPosition.fill(0);
    for (auto& filter : deesserDetectors) filter.reset();
    for (auto& filter : deesserFilters) filter.reset();
    for (auto& envelope : deesserEnvelopes) envelope.reset();
    for (auto& channel : resonanceDetectors) for (auto& filter : channel) filter.reset();
    for (auto& channel : resonanceFilters) for (auto& filter : channel) filter.reset();
    for (auto& band : resonanceEnvelopes) for (auto& envelope : band) envelope.reset();
    resonanceProfile.fill(0.0f); resonanceProfileValid = false;
    for (auto& delay : orbitDelay) std::fill(delay.begin(), delay.end(), 0.0f);
    orbitPosition.fill(0); orbitPhase = 0.0;
    for (auto& filter : orbitMainFilter) filter.reset();
    orbitBaseSmooth = 0.0f; orbitTapSmooth.fill(0.0f);
    orbitBaseVelocity = 0.0f; orbitTapVelocity.fill(0.0f);
    for (auto& line : spaceLines) std::fill(line.begin(), line.end(), 0.0f);
    for (auto& side : spaceDiffusers) for (auto& line : side) std::fill(line.begin(), line.end(), 0.0f);
    for (auto& line : spacePre) std::fill(line.begin(), line.end(), 0.0f);
    spacePositions.fill(0); spacePrePosition.fill(0);
    for (auto& side : spaceDiffuserPositions) side.fill(0);
    spaceDampState.fill(0.0f); spaceLowState.fill(0.0f);
    spacePhase = 0.0; spaceSizeSmooth = 0.0f;
    for (auto& channel : orbitTapFilters) for (auto& filter : channel) filter.reset();
    for (auto& envelope : orbitDuckEnvelopes) envelope.reset();
    for (auto& position : tapeWritePosition) position = 0;
    for (auto& delay : tapeDelay) std::fill(delay.begin(), delay.end(), 0.0f);
    tapeWowPhase = 0.0;
    tapeFlutterPhase = 0.0;
}

float AnchorDSP::value(const juce::AudioProcessorValueTreeState& state, const juce::String& id, float fallback) const
{
    if (const auto* parameter = state.getRawParameterValue(parameterPrefix + id))
        return parameter->load(std::memory_order_relaxed);
    return fallback;
}

void AnchorDSP::applyInputAndOutput(juce::AudioBuffer<float>& buffer, float inputDb, float outputDb)
{
    buffer.applyGain(gainFromDb(inputDb + outputDb));
}

namespace
{
/** How many second-order sections a cut slope needs, and the Q of each so the
    cascade is Butterworth. 6 dB/oct is a single first-order section. */
int cutStages(float slopeDbPerOctave) noexcept
{
    return juce::jlimit(1, 8, juce::roundToInt(slopeDbPerOctave / 12.0f));
}

float butterworthQ(int stage, int stages) noexcept
{
    // Poles of a 2N-order Butterworth, paired into N sections.
    const auto angle = (2.0 * stage + 1.0) * juce::MathConstants<double>::pi / (4.0 * stages);
    return static_cast<float>(1.0 / (2.0 * std::sin(angle)));
}
}

void AnchorDSP::setPrismStage(Biquad& filter, int type, double rate, float frequency, float q, float gainLinear,
                              int stage, int stages, bool firstOrder) noexcept
{
    switch (type)
    {
        case 1: filter.setLowShelf(rate, frequency, gainLinear); break;
        case 2: filter.setHighShelf(rate, frequency, gainLinear); break;
        case 3:
            if (firstOrder) filter.setFirstOrderHighPass(rate, frequency);
            else filter.setHighPass(rate, frequency, butterworthQ(stage, stages) * (stage == stages - 1 ? q / 0.7071f : 1.0f));
            break;
        case 4:
            if (firstOrder) filter.setFirstOrderLowPass(rate, frequency);
            else filter.setLowPass(rate, frequency, butterworthQ(stage, stages) * (stage == stages - 1 ? q / 0.7071f : 1.0f));
            break;
        case 5: filter.setNotch(rate, frequency, q); break;
        case 6: filter.setBandPass(rate, frequency, q); break;
        case 7: filter.setPeak(rate, frequency, q, std::sqrt(gainLinear)); break;
        default: filter.setPeak(rate, frequency, q, gainLinear); break;
    }
}

double AnchorDSP::prismBandMagnitude(int type, double rate, float frequency, float q, float gainDb, float slope, double at) const
{
    const auto stages = (type == 3 || type == 4) ? cutStages(slope) : 1;
    const auto firstOrder = (type == 3 || type == 4) && slope < 9.0f;
    const auto w = juce::MathConstants<double>::twoPi * at / rate;
    const std::complex<double> e1 = std::polar(1.0, -w), e2 = std::polar(1.0, -2.0 * w);
    double magnitude = 1.0;
    for (int stage = 0; stage < stages; ++stage)
    {
        Biquad scratch;
        setPrismStage(scratch, type, rate, frequency, q, gainFromDb(gainDb), stage, stages, firstOrder);
        magnitude *= std::abs((double(scratch.b0) + double(scratch.b1) * e1 + double(scratch.b2) * e2) / (1.0 + double(scratch.a1) * e1 + double(scratch.a2) * e2));
    }
    return magnitude;
}

void AnchorDSP::designPrismLinearPhase(const juce::AudioProcessorValueTreeState& state, int channels)
{
    // A zero-phase FIR whose magnitude is the product of every static, stereo
    // band. Frequency sampling at N points, inverse FFT, centred and windowed.
    const auto n = static_cast<int>(prismFirTaps);
    const auto bins = n / 2 + 1;
    juce::AudioBuffer<float> impulse(channels, n);
    std::vector<std::complex<float>> spectrum(static_cast<size_t>(n)), time(static_cast<size_t>(n));

    for (int channel = 0; channel < channels; ++channel)
    {
        for (int k = 0; k < bins; ++k)
        {
            const auto f = static_cast<double>(k) * sampleRate / n;
            double magnitude = 1.0;
            for (size_t band = 0; band < prismBands; ++band)
            {
                const auto prefix = "band." + juce::String(static_cast<int>(band) + 1).paddedLeft('0', 2);
                if (value(state, prefix + ".enabled", 1) < 0.5f) continue;
                if (std::lround(value(state, prefix + ".dynamic_mode")) != 0) continue;
                if (std::lround(value(state, prefix + ".stereo_mode")) != 0) continue;
                magnitude *= prismBandMagnitude(static_cast<int>(std::lround(value(state, prefix + ".type"))), sampleRate,
                                                juce::jlimit(20.0f, static_cast<float>(sampleRate * 0.45), value(state, prefix + ".frequency", 1000)),
                                                juce::jlimit(0.05f, 50.0f, value(state, prefix + ".q", 1)),
                                                value(state, prefix + ".gain"), value(state, prefix + ".slope", 24), juce::jmax(f, 1.0));
            }
            spectrum[static_cast<size_t>(k)] = { static_cast<float>(magnitude), 0.0f };
            if (k > 0 && k < n / 2) spectrum[static_cast<size_t>(n - k)] = spectrum[static_cast<size_t>(k)];
        }
        prismFft->perform(spectrum.data(), time.data(), true);

        auto* taps = impulse.getWritePointer(channel);
        for (int i = 0; i < n; ++i)
        {
            // Rotate so the zero-phase response is centred, and window it. The
            // inverse FFT is already scaled, and the window is 1 at the centre
            // where the response lives, so the magnitude comes out as designed.
            const auto source = (i + n / 2) % n;
            const auto window = 0.5 - 0.5 * std::cos(juce::MathConstants<double>::twoPi * (i + 0.5) / n);
            taps[i] = static_cast<float>(time[static_cast<size_t>(source)].real() * window);
        }
    }

    prismLinear.loadImpulseResponse(std::move(impulse), sampleRate,
                                    channels > 1 ? juce::dsp::Convolution::Stereo::yes : juce::dsp::Convolution::Stereo::no,
                                    juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no);
}

void AnchorDSP::processPrism(juce::AudioBuffer<float>& buffer, const juce::AudioProcessorValueTreeState& state)
{
    // Signal flow: input gain -> [linear-phase FIR for static stereo bands]
    // -> oversample -> bands (cascaded slopes, per-sample dynamics, L/R/M/S)
    // -> colour -> downsample -> measured auto gain -> output gain.
    const auto channels = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    const auto samples = buffer.getNumSamples();
    if (channels <= 0 || samples <= 0) return;
    buffer.applyGain(gainFromDb(value(state, "input_gain")));
    for (int channel = 0; channel < channels; ++channel)
        juce::FloatVectorOperations::copy(dryBuffer.data() + channel * samples, buffer.getReadPointer(channel), samples);

    const auto quality = juce::jlimit(0, 3, static_cast<int>(std::lround(value(state, "processing_quality", 2))));
    const auto linear = quality == 3;
    // Eco and linear-phase run at the base rate; normal and high oversample as set.
    auto osChoice = (quality == 0 || linear) ? 0 : juce::jlimit(0, 3, static_cast<int>(std::lround(value(state, "oversampling", 1))));
    auto* oversampler = osChoice > 0 ? prismOversampling[static_cast<size_t>(osChoice - 1)].get() : nullptr;
    if (osChoice != prismOversampleChoice)
    {
        prismOversampleChoice = osChoice;
        if (oversampler != nullptr) oversampler->reset();
    }
    const auto rate = sampleRate * static_cast<double>(1 << osChoice);
    int latency = oversampler != nullptr ? static_cast<int>(std::lround(oversampler->getLatencyInSamples())) : 0;

    juce::dsp::AudioBlock<float> base(buffer);
    auto block = base.getSubsetChannelBlock(0, static_cast<size_t>(channels));

    // ---- linear phase: the static stereo bands become one FIR
    if (linear)
    {
        float signature = 0.0f;
        for (size_t band = 0; band < prismBands; ++band)
        {
            const auto prefix = "band." + juce::String(static_cast<int>(band) + 1).paddedLeft('0', 2);
            if (value(state, prefix + ".enabled", 1) < 0.5f) continue;
            signature += static_cast<float>(band + 1) * (std::round(value(state, prefix + ".frequency", 1000)) * 0.001f
                       + std::round(value(state, prefix + ".gain") * 10.0f) * 0.01f + std::round(value(state, prefix + ".q", 1) * 100.0f) * 0.0001f
                       + value(state, prefix + ".type") * 3.0f + value(state, prefix + ".slope", 24) * 0.1f
                       + value(state, prefix + ".stereo_mode") * 7.0f + value(state, prefix + ".dynamic_mode") * 11.0f);
        }
        if (signature != prismLinearSignature)
        {
            prismLinearSignature = signature;
            designPrismLinearPhase(state, channels);
        }
        juce::dsp::ProcessContextReplacing<float> context(block);
        prismLinear.process(context);
        latency += static_cast<int>(prismFirTaps / 2);
    }
    heritageLatency = latency;

    auto work = oversampler != nullptr ? oversampler->processSamplesUp(block) : block;
    const auto workSamples = static_cast<int>(work.getNumSamples());

    bool anySolo = false;
    for (size_t band = 0; band < prismBands; ++band)
        anySolo = anySolo || value(state, "band." + juce::String(static_cast<int>(band) + 1).paddedLeft('0', 2) + ".solo") > .5f;

    // Dynamic gain follows the detector per sample and is smoothed, so the
    // result no longer depends on the host's buffer size.
    const auto smoothing = static_cast<float>(1.0 - std::exp(-1.0 / (0.004 * rate)));
    constexpr int updateEvery = 16;

    for (size_t band = 0; band < prismBands; ++band)
    {
        const auto prefix = "band." + juce::String(static_cast<int>(band) + 1).paddedLeft('0', 2);
        const auto enabled = value(state, prefix + ".enabled", 1) > .5f;
        const auto solo = value(state, prefix + ".solo") > .5f;
        bandActivity[band].store(0.0f, std::memory_order_relaxed);
        if (! enabled || (anySolo && ! solo)) { prismDynamicDb[band] = 0.0f; prismAppliedDb[band] = 1.0e9f; continue; }

        const auto frequency = juce::jlimit(20.0f, static_cast<float>(rate * .45), value(state, prefix + ".frequency", 1000));
        const auto q = juce::jlimit(.05f, 50.0f, value(state, prefix + ".q", 1));
        const auto staticGain = value(state, prefix + ".gain");
        const auto type = static_cast<int>(std::lround(value(state, prefix + ".type")));
        const auto slope = value(state, prefix + ".slope", 24);
        const auto dynamicMode = static_cast<int>(std::lround(value(state, prefix + ".dynamic_mode")));
        const auto stereoMode = static_cast<int>(std::lround(value(state, prefix + ".stereo_mode")));
        const auto deltaEnabled = value(state, prefix + ".delta") > .5f;
        const auto isCut = type == 3 || type == 4;

        // Static stereo bands already went through the FIR in linear mode.
        if (linear && dynamicMode == 0 && stereoMode == 0 && ! deltaEnabled) continue;
        // A bell or shelf at 0 dB with no dynamics is an identity; skip it.
        if (dynamicMode == 0 && type <= 2 && std::abs(staticGain) < 1.0e-5f && ! deltaEnabled) continue;

        const auto stages = isCut ? cutStages(slope) : 1;
        const auto firstOrder = isCut && slope < 9.0f;
        const auto midSide = channels == 2 && (stereoMode == 3 || stereoMode == 4);
        const auto channelActive = [stereoMode](int channel)
        {
            if (stereoMode == 1 || stereoMode == 3) return channel == 0;
            if (stereoMode == 2 || stereoMode == 4) return channel == 1;
            return true;
        };

        if (midSide)
            for (int sample = 0; sample < workSamples; ++sample)
            {
                const auto l = work.getSample(0, sample), r = work.getSample(1, sample);
                work.setSample(0, sample, (l + r) * .5f);
                work.setSample(1, sample, (l - r) * .5f);
            }

        const auto threshold = value(state, prefix + ".threshold", -24);
        const auto range = value(state, prefix + ".dynamic_range", 6);
        for (int channel = 0; channel < channels; ++channel)
            if (dynamicMode > 0 && channelActive(channel))
            {
                prismDetectors[static_cast<size_t>(channel)][band].setBandPass(rate, frequency, q);
                prismEnvelopes[band][static_cast<size_t>(channel)].setAttackRelease(value(state, prefix + ".attack", 15), value(state, prefix + ".release", 220));
            }

        auto& smoothed = prismDynamicDb[band];
        auto& appliedGain = prismAppliedDb[band];
        if (prismApplied[band].changed(frequency, q, type, slope, stereoMode)) appliedGain = 1.0e9f;
        for (int sample = 0; sample < workSamples; ++sample)
        {
            if (dynamicMode > 0)
            {
                float level = 0.0f;
                for (int channel = 0; channel < channels; ++channel)
                {
                    if (! channelActive(channel)) continue;
                    const auto c = static_cast<size_t>(channel);
                    level = juce::jmax(level, prismEnvelopes[band][c].processSample(prismDetectors[c][band].process(work.getSample(channel, sample))));
                }
                const auto levelDb = juce::Decibels::gainToDecibels(level, -120.0f);
                const auto target = dynamicMode == 1 ? -juce::jmin(range, juce::jmax(0.0f, levelDb - threshold) * .5f)
                                                     : juce::jmin(range, juce::jmax(0.0f, threshold - levelDb) * .5f);
                smoothed += smoothing * (target - smoothed);
            }
            else smoothed = 0.0f;

            if ((prismUpdateCounter + sample) % updateEvery == 0 || appliedGain > 1.0e8f)
            {
                const auto totalGain = staticGain + smoothed;
                if (std::abs(totalGain - appliedGain) > 1.0e-4f || appliedGain > 1.0e8f)
                {
                    appliedGain = totalGain;
                    for (int channel = 0; channel < channels; ++channel)
                    {
                        if (! channelActive(channel)) continue;
                        for (int stage = 0; stage < stages; ++stage)
                            setPrismStage(prismFilters[static_cast<size_t>(channel)][band][static_cast<size_t>(stage)], type, rate,
                                          frequency, q, gainFromDb(totalGain), stage, stages, firstOrder);
                    }
                }
            }

            for (int channel = 0; channel < channels; ++channel)
            {
                if (! channelActive(channel)) continue;
                auto& cascade = prismFilters[static_cast<size_t>(channel)][band];
                const auto before = work.getSample(channel, sample);
                auto after = before;
                for (int stage = 0; stage < stages; ++stage) after = cascade[static_cast<size_t>(stage)].process(after);
                work.setSample(channel, sample, deltaEnabled ? after - before : after);
            }
        }
        bandActivity[band].store(smoothed, std::memory_order_relaxed);

        if (midSide)
            for (int sample = 0; sample < workSamples; ++sample)
            {
                const auto m = work.getSample(0, sample), s = work.getSample(1, sample);
                work.setSample(0, sample, m + s);
                work.setSample(1, sample, m - s);
            }
    }
    prismUpdateCounter = (prismUpdateCounter + workSamples) % updateEvery;

    // ---- colour, inside the oversampled region where its harmonics belong
    const auto drive = gainFromDb(value(state, "color_drive"));
    const auto amount = value(state, "color_amount") * 0.01f;
    const auto colorMode = static_cast<int>(std::lround(value(state, "color_mode")));
    if (amount > 0.0f)
        for (int channel = 0; channel < channels; ++channel)
            for (int sample = 0; sample < workSamples; ++sample)
            {
                const auto dry = work.getSample(channel, sample), driven = dry * drive;
                const auto wet = colorMode == 1 ? std::tanh(driven + .04f * driven * driven)
                               : colorMode == 2 ? static_cast<float>(std::atan(driven) * 2.0 / juce::MathConstants<double>::pi)
                               : colorMode == 3 ? std::tanh(driven * 1.35f) / 1.15f : std::tanh(driven);
                work.setSample(channel, sample, juce::jmap(amount, dry, wet / juce::jmax(1.0f, drive * .72f)));
            }

    if (oversampler != nullptr) oversampler->processSamplesDown(block);

    // ---- auto gain: measured, not guessed. The wet path is trimmed so its
    //      level over the last second matches the input's, within +/-12 dB.
    if (value(state, "auto_gain", 1) > .5f && (! linear || prismLinear.getCurrentIRSize() > 0))
    {
        double in = 0.0, out = 0.0;
        for (int channel = 0; channel < channels; ++channel)
        {
            const auto* dry = dryBuffer.data() + channel * samples;
            const auto* wet = buffer.getReadPointer(channel);
            for (int sample = 0; sample < samples; ++sample) { in += double(dry[sample]) * dry[sample]; out += double(wet[sample]) * wet[sample]; }
        }
        const auto forget = std::exp(-static_cast<double>(samples) / (1.0 * sampleRate));
        prismInPower = prismInPower * forget + in * (1.0 - forget);
        prismOutPower = prismOutPower * forget + out * (1.0 - forget);
        if (prismInPower > 1.0e-10 && prismOutPower > 1.0e-10)
        {
            const auto wanted = juce::jlimit(-12.0f, 12.0f, static_cast<float>(10.0 * std::log10(prismInPower / prismOutPower)));
            prismAutoGainDb += (wanted - prismAutoGainDb) * static_cast<float>(1.0 - std::exp(-static_cast<double>(samples) / (0.3 * sampleRate)));
        }
    }
    else prismAutoGainDb = 0.0f;
    buffer.applyGain(gainFromDb(value(state, "output_gain") + prismAutoGainDb));
}

void AnchorDSP::processFlux(juce::AudioBuffer<float>& buffer, const juce::AudioProcessorValueTreeState& state)
{
    const auto channelCount = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    const auto samples = buffer.getNumSamples();
    if (channelCount <= 0 || samples <= 0) return;
    for (int channel = 0; channel < channelCount; ++channel)
        juce::FloatVectorOperations::copy(dryBuffer.data() + channel * samples, buffer.getReadPointer(channel), samples);
    buffer.applyGain(gainFromDb(value(state, "input_gain")));
    const auto activeBands = juce::jlimit(1, static_cast<int>(fluxBands), static_cast<int>(std::lround(value(state, "band_count", 4.0f))));
    const auto useExternalSidechain = value(state, "external_sc") > 0.5f && buffer.getNumChannels() >= channelCount * 2;
    const auto adaptive = value(state, "adaptive", 1.0f) > 0.5f;
    const auto autoLearn = value(state, "auto_learn") > 0.5f;
    bool listening = false;

    for (auto i = static_cast<size_t>(juce::jmax(0, activeBands)); i < bandActivity.size(); ++i)
    {
        bandActivity[i].store(0.0f, std::memory_order_relaxed);
        if (i < fluxAppliedDb.size()) fluxAppliedDb[i] = 1.0e9f;
    }

    // Per-sample detection, smoothed gain, coefficients refreshed every 16
    // samples on a counter that runs across blocks: the same audio gives the
    // same result at any buffer size.
    const auto smoothing = static_cast<float>(1.0 - std::exp(-1.0 / (0.004 * sampleRate)));
    constexpr int updateEvery = 16;

    for (int band = 0; band < activeBands; ++band)
    {
        const auto b = static_cast<size_t>(band);
        const auto prefix = "band." + juce::String(band + 1).paddedLeft('0', 2);
        const auto frequency = juce::jlimit(20.0f, static_cast<float>(sampleRate * 0.45), value(state, prefix + ".frequency", 1000.0f));
        const auto q = juce::jlimit(0.1f, 24.0f, value(state, prefix + ".q", 1.2f));
        const auto attack = value(state, prefix + ".attack", 20.0f);
        const auto release = value(state, prefix + ".release", 250.0f);
        const auto stereoMode = static_cast<int>(std::lround(value(state, prefix + ".stereo_mode")));
        const auto midSide = channelCount == 2 && (stereoMode == 3 || stereoMode == 4);
        const auto channelActive = [stereoMode](int channel)
        {
            if (stereoMode == 1 || stereoMode == 3) return channel == 0;
            if (stereoMode == 2 || stereoMode == 4) return channel == 1;
            return true;
        };
        const auto baseThreshold = value(state, prefix + ".threshold", -24.0f);
        const auto ratio = value(state, prefix + ".ratio", 2.0f);
        const auto requestedRange = value(state, prefix + ".range", -4.0f);
        const auto upward = value(state, prefix + ".direction") >= 0.5f;
        const auto range = upward ? std::abs(requestedRange) : -std::abs(requestedRange);
        const auto mode = upward ? DynamicsGainComputer::Mode::expandUp : DynamicsGainComputer::Mode::compress;
        const auto bandListen = value(state, prefix + ".listen") > 0.5f;
        listening = listening || bandListen;

        if (midSide)
            for (int sample = 0; sample < samples; ++sample)
            {
                const auto left = buffer.getSample(0, sample), right = buffer.getSample(1, sample);
                buffer.setSample(0, sample, (left + right) * .5f);
                buffer.setSample(1, sample, (left - right) * .5f);
            }

        for (int channel = 0; channel < channelCount; ++channel)
            if (channelActive(channel))
            {
                fluxDetectors[static_cast<size_t>(channel)][b].setBandPass(sampleRate, frequency, q);
                fluxEnvelopes[b][static_cast<size_t>(channel)].setAttackRelease(attack, release);
            }

        auto& smoothed = fluxDynamicDb[b];
        auto& applied = fluxAppliedDb[b];
        if (fluxApplied[b].changed(frequency, q, 0, 0.0f, stereoMode)) applied = 1.0e9f;
        for (int sample = 0; sample < samples; ++sample)
        {
            float level = 0.0f;
            for (int channel = 0; channel < channelCount; ++channel)
            {
                if (! channelActive(channel)) continue;
                const auto c = static_cast<size_t>(channel);
                const auto detectorChannel = useExternalSidechain ? channel + channelCount : channel;
                level = juce::jmax(level, fluxEnvelopes[b][c].processSample(fluxDetectors[c][b].process(buffer.getSample(detectorChannel, sample))));
            }
            const auto levelDb = juce::Decibels::gainToDecibels(level, -120.0f);
            auto threshold = baseThreshold;
            if (autoLearn) threshold = levelDb - 6.0f;
            else if (adaptive) threshold += juce::jlimit(-12.0f, 12.0f, (levelDb - threshold) * 0.2f);
            const auto target = DynamicsGainComputer::gainDecibels(levelDb, threshold, ratio, range, mode);
            smoothed += smoothing * (target - smoothed);

            if ((fluxUpdateCounter + sample) % updateEvery == 0 || applied > 1.0e8f)
                if (std::abs(smoothed - applied) > 1.0e-4f || applied > 1.0e8f)
                {
                    applied = smoothed;
                    for (int channel = 0; channel < channelCount; ++channel)
                        if (channelActive(channel))
                            fluxFilters[static_cast<size_t>(channel)][b].setPeak(sampleRate, frequency, q, gainFromDb(applied));
                }

            for (int channel = 0; channel < channelCount; ++channel)
            {
                if (! channelActive(channel)) continue;
                const auto before = buffer.getSample(channel, sample);
                const auto processed = fluxFilters[static_cast<size_t>(channel)][b].process(before);
                buffer.setSample(channel, sample, bandListen ? before - processed : processed);
            }
        }
        bandActivity[b].store(smoothed, std::memory_order_relaxed);

        if (midSide)
            for (int sample = 0; sample < samples; ++sample)
            {
                const auto mid = buffer.getSample(0, sample), side = buffer.getSample(1, sample);
                buffer.setSample(0, sample, mid + side);
                buffer.setSample(1, sample, mid - side);
            }
    }
    fluxUpdateCounter = (fluxUpdateCounter + samples) % updateEvery;

    buffer.applyGain(gainFromDb(value(state, "output_gain")));
    if (value(state, "delta") > 0.5f && ! listening)
        for (int channel = 0; channel < channelCount; ++channel)
        {
            auto* output = buffer.getWritePointer(channel);
            const auto* dry = dryBuffer.data() + channel * buffer.getNumSamples();
            for (int sample = 0; sample < buffer.getNumSamples(); ++sample) output[sample] = dry[sample] - output[sample];
        }
}

void AnchorDSP::processSpectra(juce::AudioBuffer<float>& buffer, const juce::AudioProcessorValueTreeState& state)
{
    const auto samples = buffer.getNumSamples();
    const auto channels = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    const auto bandCount = juce::jlimit(2, static_cast<int>(spectraBands),
                                       static_cast<int>(std::lround(value(state, "band_count", 4.0f))));
    const auto required = static_cast<size_t>(channels) * (spectraBands + 2) * spectraStride;
    jassert(spectraStride >= static_cast<size_t>(samples) && spectraBuffer.size() >= required);
    if (spectraStride < static_cast<size_t>(samples) || spectraBuffer.size() < required)
        return;

    const auto scratch = [this](int channel, size_t slot)
    {
        return spectraBuffer.data() + (static_cast<size_t>(channel) * (spectraBands + 2) + slot) * spectraStride;
    };

    for (int channel = 0; channel < channels; ++channel)
    {
        juce::FloatVectorOperations::copy(dryBuffer.data() + channel * samples,
                                          buffer.getReadPointer(channel), samples);
        juce::FloatVectorOperations::copy(scratch(channel, spectraBands),
                                          buffer.getReadPointer(channel), samples);
    }

    std::array<float, spectraCrossovers> crossoverFrequencies {};
    float previousFrequency = 20.0f;
    for (int crossover = 0; crossover < bandCount - 1; ++crossover)
    {
        const auto prefix = "xover." + juce::String(crossover + 1).paddedLeft('0', 2) + ".frequency";
        const auto maximum = static_cast<float>(sampleRate * 0.45);
        const auto lowerBound = juce::jmin(maximum, previousFrequency * 1.25f);
        const auto frequency = juce::jlimit(lowerBound, maximum,
                                            value(state, prefix, 1000.0f));
        crossoverFrequencies[static_cast<size_t>(crossover)] = frequency;
        previousFrequency = frequency;
    }

    const auto linearPhase = value(state, "split_phase") > 0.5f;
    if (linearPhase)
    {
        constexpr auto delay = (spectraLinearTaps - 1) / 2;
        std::array<std::array<float, spectraLinearTaps>, spectraCrossovers> coefficients {};
        for (int crossover = 0; crossover < bandCount - 1; ++crossover)
        {
            auto& taps = coefficients[static_cast<size_t>(crossover)];
            const auto normalisedCutoff = crossoverFrequencies[static_cast<size_t>(crossover)] / static_cast<float>(sampleRate);
            float sum = 0.0f;
            for (size_t tap = 0; tap < spectraLinearTaps; ++tap)
            {
                const auto offset = static_cast<double>(tap) - static_cast<double>(delay);
                const auto sinc = offset == 0.0 ? 2.0 * normalisedCutoff
                    : std::sin(2.0 * juce::MathConstants<double>::pi * normalisedCutoff * offset)
                      / (juce::MathConstants<double>::pi * offset);
                const auto window = 0.5 - 0.5 * std::cos(juce::MathConstants<double>::twoPi
                                                         * static_cast<double>(tap)
                                                         / static_cast<double>(spectraLinearTaps - 1));
                taps[tap] = static_cast<float>(sinc * window);
                sum += taps[tap];
            }
            if (std::abs(sum) > 1.0e-9f)
                for (auto& tap : taps) tap /= sum;
        }

        for (int channel = 0; channel < channels; ++channel)
        {
            auto& history = spectraLinearHistory[static_cast<size_t>(channel)];
            auto& position = spectraLinearPosition[static_cast<size_t>(channel)];
            const auto* source = scratch(channel, spectraBands);
            auto* alignedDry = scratch(channel, spectraBands + 1);
            for (int sample = 0; sample < samples; ++sample)
            {
                history[position] = source[sample];
                alignedDry[sample] = history[(position + spectraLinearTaps - delay) % spectraLinearTaps];
                std::array<float, spectraCrossovers> lowpasses {};
                for (int crossover = 0; crossover < bandCount - 1; ++crossover)
                    for (size_t tap = 0; tap < spectraLinearTaps; ++tap)
                        lowpasses[static_cast<size_t>(crossover)]
                            += coefficients[static_cast<size_t>(crossover)][tap]
                               * history[(position + spectraLinearTaps - tap) % spectraLinearTaps];
                scratch(channel, 0)[sample] = lowpasses[0];
                for (int band = 1; band < bandCount - 1; ++band)
                    scratch(channel, static_cast<size_t>(band))[sample]
                        = lowpasses[static_cast<size_t>(band)] - lowpasses[static_cast<size_t>(band - 1)];
                scratch(channel, static_cast<size_t>(bandCount - 1))[sample]
                    = alignedDry[sample] - lowpasses[static_cast<size_t>(bandCount - 2)];
                position = (position + 1) % spectraLinearTaps;
            }
        }
    }
    else
    {
        for (int crossover = 0; crossover < bandCount - 1; ++crossover)
        {
            const auto frequency = crossoverFrequencies[static_cast<size_t>(crossover)];
            for (int channel = 0; channel < channels; ++channel)
            {
                const auto sourceSlot = spectraBands + static_cast<size_t>(crossover & 1);
                const auto destinationSlot = spectraBands + static_cast<size_t>((crossover + 1) & 1);
                const auto* source = scratch(channel, sourceSlot);
                auto* low = scratch(channel, static_cast<size_t>(crossover));
                auto* high = scratch(channel, destinationSlot);
                auto& lowFilters = spectraLowPass[static_cast<size_t>(channel)][static_cast<size_t>(crossover)];
                auto& highFilters = spectraHighPass[static_cast<size_t>(channel)][static_cast<size_t>(crossover)];
                for (auto& filter : lowFilters) filter.setLowPass(sampleRate, frequency);
                for (auto& filter : highFilters) filter.setHighPass(sampleRate, frequency);
                for (int sample = 0; sample < samples; ++sample)
                {
                    auto lowSample = source[sample], highSample = source[sample];
                    for (auto& filter : lowFilters) lowSample = filter.process(lowSample);
                    for (auto& filter : highFilters) highSample = filter.process(highSample);
                    low[sample] = lowSample;
                    high[sample] = highSample;
                }
            }
        }
        const auto finalRemainder = spectraBands + static_cast<size_t>((bandCount - 1) & 1);
        for (int channel = 0; channel < channels; ++channel)
            juce::FloatVectorOperations::copy(scratch(channel, static_cast<size_t>(bandCount - 1)),
                                              scratch(channel, finalRemainder), samples);
    }

    std::array<float, spectraBands> gainDb {};
    std::array<bool, spectraBands> bypass {};
    std::array<bool, spectraBands> solo {};
    std::array<bool, spectraBands> delta {};
    float gainSum = 0.0f;
    int linkedBands = 0;
    bool anySolo = false;

    for (int band = 0; band < bandCount; ++band)
    {
        const auto prefix = "band." + juce::String(band + 1).paddedLeft('0', 2);
        bypass[static_cast<size_t>(band)] = value(state, prefix + ".bypass") > 0.5f;
        solo[static_cast<size_t>(band)] = value(state, prefix + ".solo") > 0.5f;
        delta[static_cast<size_t>(band)] = value(state, prefix + ".delta") > 0.5f;
        anySolo = anySolo || solo[static_cast<size_t>(band)];
        if (bypass[static_cast<size_t>(band)]) continue;

        float linkedEnvelope = 0.0f;
        for (int channel = 0; channel < channels; ++channel)
        {
            auto& envelope = spectraEnvelopes[static_cast<size_t>(band)][static_cast<size_t>(channel)];
            envelope.setAttackRelease(value(state, prefix + ".attack", 20.0f),
                                      value(state, prefix + ".release", 250.0f));
            const auto* bandSamples = scratch(channel, static_cast<size_t>(band));
            for (int sample = 0; sample < samples; ++sample)
                envelope.processSample(bandSamples[sample]);
            linkedEnvelope = juce::jmax(linkedEnvelope, envelope.current());
        }

        const auto modeIndex = static_cast<int>(std::lround(value(state, prefix + ".mode")));
        const auto mode = modeIndex == 1 ? DynamicsGainComputer::Mode::expandUp
                         : modeIndex == 2 ? DynamicsGainComputer::Mode::expandDown
                                          : DynamicsGainComputer::Mode::compress;
        const auto requestedRange = value(state, prefix + ".range", -6.0f);
        const auto range = mode == DynamicsGainComputer::Mode::expandUp
                               ? std::abs(requestedRange) : -std::abs(requestedRange);
        gainDb[static_cast<size_t>(band)] = DynamicsGainComputer::gainDecibels(
            juce::Decibels::gainToDecibels(linkedEnvelope, -120.0f),
            value(state, prefix + ".threshold", -24.0f),
            value(state, prefix + ".ratio", 3.0f), range, mode);
        gainSum += gainDb[static_cast<size_t>(band)];
        ++linkedBands;
    }

    const auto link = juce::jlimit(0.0f, 1.0f, value(state, "global_link", 100.0f) * 0.01f);
    const auto linkedGain = linkedBands > 0 ? gainSum / static_cast<float>(linkedBands) : 0.0f;
    const auto mix = juce::jlimit(0.0f, 1.0f, value(state, "global_mix", 100.0f) * 0.01f);

    for (int channel = 0; channel < channels; ++channel)
    {
        auto* output = buffer.getWritePointer(channel);
        juce::FloatVectorOperations::clear(output, samples);
        for (int band = 0; band < bandCount; ++band)
        {
            if (anySolo && !solo[static_cast<size_t>(band)]) continue;
            const auto prefix = "band." + juce::String(band + 1).paddedLeft('0', 2);
            const auto dynamics = bypass[static_cast<size_t>(band)]
                                      ? 0.0f
                                      : juce::jmap(link, gainDb[static_cast<size_t>(band)], linkedGain);
            if (channel == 0) bandActivity[static_cast<size_t>(band)].store(dynamics, std::memory_order_relaxed);
            const auto totalGain = bypass[static_cast<size_t>(band)]
                                       ? 1.0f
                                       : gainFromDb(dynamics + value(state, prefix + ".makeup"));
            const auto* bandSamples = scratch(channel, static_cast<size_t>(band));
            for (int sample = 0; sample < samples; ++sample)
            {
                const auto wet = delta[static_cast<size_t>(band)]
                                     ? bandSamples[sample] * (totalGain - 1.0f)
                                     : bandSamples[sample] * totalGain;
                output[sample] += wet;
            }
        }

        const auto* dry = linearPhase ? scratch(channel, spectraBands + 1)
                                      : dryBuffer.data() + channel * samples;
        for (int sample = 0; sample < samples; ++sample)
            output[sample] = dry[sample] + mix * (output[sample] - dry[sample]);
    }
}

void AnchorDSP::processHeritage(juce::AudioBuffer<float>& buffer, const juce::AudioProcessorValueTreeState& state)
{
    // Signal flow per the build specification:
    // input trim -> HPF/LPF -> five bands -> analog character -> auto gain -> mix -> output trim.
    const auto samplesPerChannel = buffer.getNumSamples();
    const auto channelCount = buffer.getNumChannels();
    const auto channels = juce::jmin<int>(channelCount, static_cast<int>(maxChannels));
    if (samplesPerChannel <= 0 || channels <= 0) return;

    // ---- control-rate reads
    const auto inputDb = value(state, "input_trim");
    const auto outputDb = value(state, "output_trim");
    const auto mixTarget = juce::jlimit(0.0f, 1.0f, value(state, "mix", 100.0f) * 0.01f);
    const auto bypassTarget = value(state, "bypass", 0.0f) > 0.5f ? 1.0f : 0.0f;
    const auto invert = value(state, "phase", 0.0f) > 0.5f;
    const auto character = juce::jlimit(0, 3, static_cast<int>(std::lround(value(state, "character"))));
    const auto drive = juce::jlimit(0.0f, 10.0f, value(state, "drive"));
    const auto oversampleChoice = juce::jlimit(0, 2, static_cast<int>(std::lround(value(state, "oversampling", 1.0f))));
    const auto midSide = value(state, "stereo_mode") > 0.5f && channels >= 2;
    const auto eqEngaged = value(state, "eq_in", 1.0f) > 0.5f;
    const auto filtersEngaged = value(state, "filter_in", 1.0f) > 0.5f;
    const auto steepFilters = value(state, "filter_slope", 0.0f) > 0.5f;   // 0 = 18 dB/oct, 1 = 24 dB/oct
    const auto autoGain = value(state, "auto_gain", 1.0f) > 0.5f;

    heritageInputGain.setTargetValue(gainFromDb(inputDb) * (invert ? -1.0f : 1.0f));
    heritageMix.setTargetValue(mixTarget);
    heritageBypass.setTargetValue(bypassTarget);
    if (! heritagePrimed)
    {
        heritageInputGain.setCurrentAndTargetValue(heritageInputGain.getTargetValue());
        heritageMix.setCurrentAndTargetValue(mixTarget);
        heritageBypass.setCurrentAndTargetValue(bypassTarget);
    }

    // ---- latency follows the oversampler in use, and the dry path is delayed
    //      to match so mix and bypass never comb against the wet signal.
    auto* oversampler = oversampleChoice > 0 ? heritageOversampling[static_cast<size_t>(oversampleChoice - 1)].get()
                                             : nullptr;
    if (oversampleChoice != heritageOversampleChoice)
    {
        heritageOversampleChoice = oversampleChoice;
        if (oversampler != nullptr) oversampler->reset();
    }
    heritageLatency = oversampler != nullptr ? static_cast<int>(std::lround(oversampler->getLatencyInSamples())) : 0;
    const auto dryDelay = juce::jlimit(0, static_cast<int>(heritageDryCapacity) - 1, heritageLatency);

    // ---- capture the raw input, delayed by the reported latency
    const auto dryAvailable = dryBuffer.size() >= static_cast<size_t>(samplesPerChannel * channelCount);
    jassert(dryAvailable);
    if (dryAvailable)
        for (int channel = 0; channel < channels; ++channel)
        {
            auto& ring = heritageDryDelay[static_cast<size_t>(channel)];
            auto& position = heritageDryPosition[static_cast<size_t>(channel)];
            const auto* in = buffer.getReadPointer(channel);
            auto* dry = dryBuffer.data() + channel * samplesPerChannel;
            for (int sample = 0; sample < samplesPerChannel; ++sample)
            {
                ring[position] = in[sample];
                const auto readIndex = (position + heritageDryCapacity - static_cast<size_t>(dryDelay)) % heritageDryCapacity;
                dry[sample] = ring[readIndex];
                position = (position + 1) % heritageDryCapacity;
            }
        }

    // ---- input trim and polarity, smoothed
    for (int sample = 0; sample < samplesPerChannel; ++sample)
    {
        const auto gain = heritageInputGain.getNextValue();
        for (int channel = 0; channel < channels; ++channel)
            buffer.getWritePointer(channel)[sample] *= gain;
    }

    // ---- L/R -> M/S
    if (midSide)
        for (int sample = 0; sample < samplesPerChannel; ++sample)
        {
            const auto left = buffer.getSample(0, sample);
            const auto right = buffer.getSample(1, sample);
            buffer.setSample(0, sample, (left + right) * 0.70710678f);
            buffer.setSample(1, sample, (left - right) * 0.70710678f);
        }

    // ---- filters and bands
    const std::array<juce::String, 5> names { "low", "lowmid", "mid", "highmid", "high" };
    const auto nyquistGuard = static_cast<float>(sampleRate * 0.45);
    const auto hpfHz = juce::jlimit(20.0f, nyquistGuard, value(state, "hpf", 20.0f));
    const auto lpfHz = juce::jlimit(100.0f, nyquistGuard, value(state, "lpf", 40000.0f));
    // the HPF legend reads OFF at its minimum, and an LPF above the audio band is off
    const auto hpfActive = filtersEngaged && hpfHz > 20.5f;
    const auto lpfActive = filtersEngaged && value(state, "lpf", 40000.0f) < 39000.0f;

    auto boostSum = 0.0f;
    if (eqEngaged)
        for (const auto& name : names)
            if (value(state, "band." + name + ".enabled", 1.0f) > 0.5f)
                boostSum += juce::jmax(0.0f, value(state, "band." + name + ".gain", 0.0f));

    // slot map: 0/7 high-pass stages, 1..5 bands, 6/8 low-pass stages
    static constexpr std::array<size_t, 9> chainOrder { 0, 7, 1, 2, 3, 4, 5, 6, 8 };

    for (int channel = 0; channel < channels; ++channel)
    {
        auto& filters = heritageFilters[static_cast<size_t>(channel)];

        if (hpfActive)
        {
            if (steepFilters)
            {
                // 4th-order Butterworth: two biquads with the classic Q pair
                filters[0].setHighPass(sampleRate, hpfHz, 0.54119610f);
                filters[7].setHighPass(sampleRate, hpfHz, 1.30656296f);
            }
            else
            {
                // 3rd-order: one biquad plus a first-order section
                filters[0].setHighPass(sampleRate, hpfHz, 0.70710678f);
                filters[7].setFirstOrderHighPass(sampleRate, hpfHz);
            }
        }
        else { filters[0].setIdentity(); filters[7].setIdentity(); }

        if (lpfActive)
        {
            if (steepFilters)
            {
                filters[6].setLowPass(sampleRate, lpfHz, 0.54119610f);
                filters[8].setLowPass(sampleRate, lpfHz, 1.30656296f);
            }
            else
            {
                filters[6].setLowPass(sampleRate, lpfHz, 0.70710678f);
                filters[8].setFirstOrderLowPass(sampleRate, lpfHz);
            }
        }
        else { filters[6].setIdentity(); filters[8].setIdentity(); }

        for (size_t band = 0; band < names.size(); ++band)
        {
            const auto prefix = "band." + names[band];
            const auto engaged = eqEngaged && value(state, prefix + ".enabled", 1.0f) > 0.5f;
            auto& filter = filters[band + 1];
            if (! engaged) { filter.setIdentity(); continue; }

            const auto frequency = juce::jlimit(20.0f, nyquistGuard, value(state, prefix + ".freq", 1000.0f));
            const auto gain = gainFromDb(value(state, prefix + ".gain", 0.0f));
            // LOW and HIGH are shelves, as printed on the faceplate. Their Q and
            // SLOPE knobs set the shelf slope: 1.0 is the steepest monotonic
            // curve, below it the transition softens, above it the shelf gains a
            // resonant corner in the classic passive-EQ manner.
            if (names[band] == "low")
                filter.setLowShelf(sampleRate, frequency, gain,
                                   juce::jlimit(0.3f, 3.0f, value(state, prefix + ".q", 0.7f)));
            else if (names[band] == "high")
                filter.setHighShelf(sampleRate, frequency, gain,
                                    juce::jlimit(0.3f, 3.0f, value(state, prefix + ".slope", 0.7f)));
            else
                filter.setPeak(sampleRate, frequency,
                               juce::jlimit(0.3f, 3.0f, value(state, prefix + ".q", 0.9f)), gain);
        }

        auto* samples = buffer.getWritePointer(channel);
        for (int sample = 0; sample < samplesPerChannel; ++sample)
        {
            auto processed = samples[sample];
            for (const auto index : chainOrder)
                processed = filters[index].process(processed);
            samples[sample] = processed;
        }
    }

    // ---- analog character, run at the oversampled rate when selected. The
    //      oversampler is always traversed when engaged so the reported latency
    //      stays constant whether or not the shaper is currently active.
    const auto shaping = character != 0 && drive > 0.0f;
    const auto driveAmount = drive * 0.1f;
    const auto driveGain = 1.0f + driveAmount * (character == 1 ? 2.4f : character == 2 ? 3.6f : 2.8f);
    const auto shape = [character, driveAmount, driveGain](float sample)
    {
        if (character == 1)
        {
            const auto bias = 0.018f * driveAmount;
            return (std::tanh(sample * driveGain + bias) - std::tanh(bias))
                 / juce::jmax(0.1f, std::tanh(driveGain));
        }
        if (character == 2)
        {
            const auto evenHarmonic = 0.16f * driveAmount * sample * sample;
            return std::tanh(sample * driveGain + evenHarmonic) / juce::jmax(0.1f, std::tanh(driveGain));
        }
        return std::atan(sample * driveGain * 1.35f) / juce::jmax(0.1f, std::atan(driveGain * 1.35f));
    };
    const auto maximumStep = 0.12f + (1.0f - driveAmount) * 0.38f;

    auto shapeChannel = [&](float* data, size_t length, int channel)
    {
        if (! shaping) return;
        auto& previous = heritagePrevious[static_cast<size_t>(channel)];
        for (size_t i = 0; i < length; ++i)
        {
            auto x = data[i];
            if (character == 3)   // tape: gentle slew limiting before the curve
                x = previous + juce::jlimit(-maximumStep, maximumStep, x - previous);
            previous = x;
            data[i] = shape(x);
        }
    };

    if (oversampler != nullptr)
    {
        juce::dsp::AudioBlock<float> block(buffer.getArrayOfWritePointers(),
                                           static_cast<size_t>(channels),
                                           static_cast<size_t>(samplesPerChannel));
        auto up = oversampler->processSamplesUp(block);
        for (int channel = 0; channel < channels; ++channel)
            shapeChannel(up.getChannelPointer(static_cast<size_t>(channel)), up.getNumSamples(), channel);
        oversampler->processSamplesDown(block);
    }
    else
    {
        for (int channel = 0; channel < channels; ++channel)
            shapeChannel(buffer.getWritePointer(channel), static_cast<size_t>(samplesPerChannel), channel);
    }

    // ---- M/S -> L/R
    if (midSide)
        for (int sample = 0; sample < samplesPerChannel; ++sample)
        {
            const auto mid = buffer.getSample(0, sample);
            const auto side = buffer.getSample(1, sample);
            buffer.setSample(0, sample, (mid + side) * 0.70710678f);
            buffer.setSample(1, sample, (mid - side) * 0.70710678f);
        }

    // ---- auto gain -> mix -> output trim -> bypass crossfade, all smoothed
    const auto compensationDb = autoGain ? -(boostSum * 0.12f + (character == 0 ? 0.0f : drive * 0.16f)) : 0.0f;
    // Auto gain rides the wet path only, so MIX 0 % is the untouched input.
    heritageOutputGain.setTargetValue(gainFromDb(outputDb));
    heritageCompensation.setTargetValue(gainFromDb(compensationDb));
    if (! heritagePrimed)
    {
        heritageOutputGain.setCurrentAndTargetValue(heritageOutputGain.getTargetValue());
        heritageCompensation.setCurrentAndTargetValue(heritageCompensation.getTargetValue());
        heritagePrimed = true;
    }

    for (int sample = 0; sample < samplesPerChannel; ++sample)
    {
        const auto mix = heritageMix.getNextValue();
        const auto out = heritageOutputGain.getNextValue();
        const auto compensation = heritageCompensation.getNextValue();
        const auto bypass = heritageBypass.getNextValue();
        for (int channel = 0; channel < channels; ++channel)
        {
            auto* wet = buffer.getWritePointer(channel);
            const auto dry = dryAvailable ? dryBuffer[static_cast<size_t>(channel * samplesPerChannel + sample)]
                                          : wet[sample];
            auto y = dry + mix * (wet[sample] * compensation - dry);
            y *= out;
            wet[sample] = y + bypass * (dry - y);
        }
    }
}

namespace
{
/** The level a saturation stage gives material at a mixing level (-18 dBFS RMS),
    so dividing by it leaves the stage level-neutral whatever the drive. Both
    polarities are taken, so an asymmetric stage is judged on its average. */
template <typename Curve>
float levelCompensation(Curve&& curve) noexcept
{
    constexpr float reference = 0.126f;   // -18 dBFS
    const auto up = std::abs(curve(reference)), down = std::abs(curve(-reference));
    const auto gain = (up + down) * 0.5f / reference;
    return gain > 1.0e-4f ? 1.0f / gain : 1.0f;
}
}

void AnchorDSP::processIron(juce::AudioBuffer<float>& buffer, const juce::AudioProcessorValueTreeState& state)
{
    const auto channels = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    const auto transformer = juce::jlimit(0, 2, static_cast<int>(std::lround(value(state, "transformer"))));
    const auto impedance = juce::jlimit(0, 2, static_cast<int>(std::lround(value(state, "impedance", 1.0f))));
    const auto inputDb = value(state, "input") - (value(state, "pad") > 0.5f ? 20.0f : 0.0f);
    const auto drive = value(state, "drive", 25.0f) * 0.01f;
    const auto saturation = value(state, "saturation", 20.0f) * 0.01f;
    // DRIVE pushes the core harder; the level is taken back out afterwards,
    // so the control changes the colour, not the volume.
    const auto driveLift = 1.0f + drive * (3.0f + transformer);
    const auto driveGain = gainFromDb(inputDb) * driveLift;
    const std::array<float, 3> biases { 0.015f, -0.025f, 0.045f };
    const std::array<float, 3> compensation { 0.98f, 0.94f, 0.90f };
    const auto bias = biases[static_cast<size_t>(transformer)] * saturation;
    const auto compensate = levelCompensation([&](float x)
    {
        const auto driven = x * driveLift;
        return juce::jmap(saturation, driven, std::tanh(driven + bias) - std::tanh(bias));
    });
    const auto phase = value(state, "phase") > 0.5f ? -1.0f : 1.0f;
    const auto impedanceTilt = static_cast<float>(impedance - 1) * 0.75f;

    for (int channel = 0; channel < channels; ++channel)
    {
        auto& filters = ironFilters[static_cast<size_t>(channel)];
        if (value(state, "hpf_in", 1.0f) > 0.5f)
            filters[0].setHighPass(sampleRate, juce::jlimit(20.0f, 320.0f, value(state, "hpf", 50.0f)));
        else
            filters[0].setIdentity();
        filters[1].setLowShelf(sampleRate, 120.0f,
                               gainFromDb(value(state, "low_tone") + impedanceTilt));
        filters[2].setHighShelf(sampleRate, 7000.0f,
                                gainFromDb(value(state, "high_tone") - impedanceTilt));
        auto* samples = buffer.getWritePointer(channel);
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            auto processed = filters[0].process(samples[sample] * driveGain);
            processed = filters[1].process(processed);
            processed = filters[2].process(processed);
            const auto saturated = std::tanh(processed + bias) - std::tanh(bias);
            samples[sample] = phase * compensation[static_cast<size_t>(transformer)]
                              * juce::jmap(saturation, processed, saturated) * compensate;
        }
    }
    buffer.applyGain(gainFromDb(value(state, "output")));
}

void AnchorDSP::processConsole(juce::AudioBuffer<float>& buffer, const juce::AudioProcessorValueTreeState& state)
{
    const auto samplesPerChannel = buffer.getNumSamples();
    const auto channels = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    for (int channel = 0; channel < channels; ++channel)
        juce::FloatVectorOperations::copy(dryBuffer.data() + channel * samplesPerChannel,
                                          buffer.getReadPointer(channel), samplesPerChannel);

    const auto midSide = channels == 2 && value(state, "stereo_mode") >= 1.5f;
    if (midSide)
        for (int sample = 0; sample < samplesPerChannel; ++sample)
        {
            const auto left = buffer.getSample(0, sample);
            const auto right = buffer.getSample(1, sample);
            buffer.setSample(0, sample, (left + right) * 0.5f);
            buffer.setSample(1, sample, (left - right) * 0.5f);
        }

    const auto drive = value(state, "drive", 20.0f) * 0.01f;
    const auto color = value(state, "bus_color", 20.0f) * 0.01f;
    const auto driveLift = 1.0f + drive * 4.0f;
    const auto inputGain = gainFromDb(value(state, "input")) * driveLift;
    const auto blend = juce::jlimit(0.0f, 1.0f, drive + color * 0.6f);
    const auto compensate = levelCompensation([&](float x)
    {
        const auto driven = x * driveLift;
        return juce::jmap(blend, driven, std::tanh(driven * (1.0f + color * 2.5f)) / (1.0f + color * 0.8f));
    });
    const auto noiseEnabled = value(state, "noise") > 0.5f;
    for (int channel = 0; channel < channels; ++channel)
    {
        auto& filters = consoleFilters[static_cast<size_t>(channel)];
        if (value(state, "hpf_in", 1.0f) > 0.5f)
            filters[0].setHighPass(sampleRate, juce::jlimit(20.0f, 300.0f, value(state, "hpf", 40.0f)));
        else
            filters[0].setIdentity();
        if (value(state, "eq_in", 1.0f) > 0.5f)
        {
            filters[1].setLowShelf(sampleRate, 120.0f, gainFromDb(value(state, "low")));
            filters[2].setPeak(sampleRate,
                               juce::jlimit(100.0f, 8000.0f, value(state, "mid_freq", 1200.0f)),
                               0.85f, gainFromDb(value(state, "mid")));
            filters[3].setHighShelf(sampleRate, 9000.0f, gainFromDb(value(state, "high")));
        }
        else
            for (size_t stage = 1; stage < 4; ++stage) filters[stage].setIdentity();
        auto* samples = buffer.getWritePointer(channel);
        auto& random = noiseState[static_cast<size_t>(channel)];
        for (int sample = 0; sample < samplesPerChannel; ++sample)
        {
            auto processed = samples[sample] * inputGain;
            for (auto& filter : filters) processed = filter.process(processed);
            const auto saturated = std::tanh(processed * (1.0f + color * 2.5f))
                                   / (1.0f + color * 0.8f);
            processed = juce::jmap(blend, processed, saturated) * compensate;
            if (noiseEnabled)
            {
                random = random * 1664525u + 1013904223u;
                processed += (static_cast<float>(random >> 8) / 8388607.5f - 1.0f) * 0.00002f;
            }
            samples[sample] = processed;
        }
    }

    if (midSide)
        for (int sample = 0; sample < samplesPerChannel; ++sample)
        {
            const auto mid = buffer.getSample(0, sample);
            const auto side = buffer.getSample(1, sample);
            buffer.setSample(0, sample, mid + side);
            buffer.setSample(1, sample, mid - side);
        }

    const auto mix = juce::jlimit(0.0f, 1.0f, value(state, "mix", 100.0f) * 0.01f);
    for (int channel = 0; channel < channels; ++channel)
    {
        auto* samples = buffer.getWritePointer(channel);
        const auto* dry = dryBuffer.data() + channel * samplesPerChannel;
        for (int sample = 0; sample < samplesPerChannel; ++sample)
            samples[sample] = dry[sample] + mix * (samples[sample] - dry[sample]);
    }
    buffer.applyGain(gainFromDb(value(state, "output")));
}

void AnchorDSP::processTape(juce::AudioBuffer<float>& buffer, const juce::AudioProcessorValueTreeState& state)
{
    const auto samplesPerChannel = buffer.getNumSamples();
    const auto channels = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    for (int channel = 0; channel < channels; ++channel)
        juce::FloatVectorOperations::copy(dryBuffer.data() + channel * samplesPerChannel,
                                          buffer.getReadPointer(channel), samplesPerChannel);

    const auto formula = juce::jlimit(0, 2, static_cast<int>(std::lround(value(state, "formula", 2.0f))));
    const auto speed = juce::jlimit(0, 2, static_cast<int>(std::lround(value(state, "speed", 1.0f))));
    const auto saturation = value(state, "saturation", 30.0f) * 0.01f;
    const auto driveLift = 1.0f + saturation * (2.8f - 0.4f * formula);
    const auto inputGain = gainFromDb(value(state, "input") + value(state, "bias")) * driveLift;
    const auto tapeCurve = [formula](float x)
    {
        return formula == 0 ? std::tanh(x * 0.85f)
             : formula == 1 ? std::atan(x * 1.4f) * 0.72f
                            : std::tanh(x * 1.15f);
    };
    const auto compensate = levelCompensation([&](float x)
    {
        const auto driven = x * driveLift;
        return juce::jmap(saturation, driven, tapeCurve(driven));
    });
    const auto wowDepth = value(state, "wow", 5.0f) * 0.00004f * static_cast<float>(sampleRate);
    const auto flutterDepth = value(state, "flutter", 4.0f) * 0.000006f * static_cast<float>(sampleRate);
    const std::array<float, 3> bumpFrequency { 65.0f, 90.0f, 125.0f };
    const std::array<float, 3> rolloffFrequency { 9000.0f, 13000.0f, 18000.0f };
    const auto hiss = value(state, "hiss") * 0.0000015f;

    for (int channel = 0; channel < channels; ++channel)
    {
        auto& filters = tapeFilters[static_cast<size_t>(channel)];
        filters[0].setPeak(sampleRate, bumpFrequency[static_cast<size_t>(speed)], 0.65f,
                           gainFromDb(value(state, "head_bump") * 0.045f));
        filters[1].setLowPass(sampleRate,
                              rolloffFrequency[static_cast<size_t>(speed)]
                                  * (1.0f - value(state, "hf_rolloff") * 0.006f));
        filters[2].setHighPass(sampleRate, 18.0f);
        auto& delay = tapeDelay[static_cast<size_t>(channel)];
        auto& writePosition = tapeWritePosition[static_cast<size_t>(channel)];
        auto& random = noiseState[static_cast<size_t>(channel)];
        auto* samples = buffer.getWritePointer(channel);
        for (int sample = 0; sample < samplesPerChannel; ++sample)
        {
            delay[writePosition] = samples[sample];
            const auto modulation = 1.0f + wowDepth * static_cast<float>(std::sin(tapeWowPhase))
                                    + flutterDepth * static_cast<float>(std::sin(tapeFlutterPhase));
            const auto integerDelay = static_cast<size_t>(juce::jlimit(1.0f,
                static_cast<float>(delay.size() - 2), modulation));
            const auto readPosition = (writePosition + delay.size() - integerDelay) % delay.size();
            auto processed = delay[readPosition] * inputGain;
            processed = filters[0].process(processed);
            processed = filters[1].process(processed);
            processed = filters[2].process(processed);
            processed = juce::jmap(saturation, processed, tapeCurve(processed)) * compensate;
            random = random * 1664525u + 1013904223u;
            processed += (static_cast<float>(random >> 8) / 8388607.5f - 1.0f) * hiss;
            samples[sample] = processed;
            writePosition = (writePosition + 1) % delay.size();
            tapeWowPhase += juce::MathConstants<double>::twoPi * 0.45 / sampleRate;
            tapeFlutterPhase += juce::MathConstants<double>::twoPi * 6.3 / sampleRate;
        }
    }

    tapeWowPhase = std::fmod(tapeWowPhase, juce::MathConstants<double>::twoPi);
    tapeFlutterPhase = std::fmod(tapeFlutterPhase, juce::MathConstants<double>::twoPi);
    const auto mix = juce::jlimit(0.0f, 1.0f, value(state, "mix", 100.0f) * 0.01f);
    for (int channel = 0; channel < channels; ++channel)
    {
        auto* samples = buffer.getWritePointer(channel);
        const auto* dry = dryBuffer.data() + channel * samplesPerChannel;
        for (int sample = 0; sample < samplesPerChannel; ++sample)
            samples[sample] = dry[sample] + mix * (samples[sample] - dry[sample]);
    }
    buffer.applyGain(gainFromDb(value(state, "output")));
}

void AnchorDSP::processValve(juce::AudioBuffer<float>& buffer, const juce::AudioProcessorValueTreeState& state)
{
    const auto samplesPerChannel = buffer.getNumSamples();
    const auto channels = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    for (int channel = 0; channel < channels; ++channel)
        juce::FloatVectorOperations::copy(dryBuffer.data() + channel * samplesPerChannel,
                                          buffer.getReadPointer(channel), samplesPerChannel);
    const auto topology = juce::jlimit(0, 2, static_cast<int>(std::lround(value(state, "topology"))));
    const auto driveGain = gainFromDb(value(state, "drive", 6.0f));
    const auto bias = value(state, "bias") * 0.0025f;
    const auto density = value(state, "density", 50.0f) * 0.01f;
    const auto harmonic = value(state, "harmonic_balance", 25.0f) * 0.01f;
    const auto softClip = value(state, "soft_clip", 1.0f) > 0.5f;
    // BIAS is the engineer's offset; EVEN / ODD adds the stage's own asymmetry.
    const auto asymmetry = bias + (1.0f - harmonic) * 0.35f;
    const auto triodeOffset = std::tanh(asymmetry);
    const auto pentodeOffset = std::atan(asymmetry * (1.4f + density)) * 0.72f;
    const auto valveStage = [&](float driven)
    {
        const auto shifted = driven + asymmetry;
        const auto triode = std::tanh(shifted) - triodeOffset;
        const auto pentode = std::atan(shifted * (1.4f + density)) * 0.72f - pentodeOffset
                             + harmonic * 0.10f * driven * std::abs(driven);
        auto out = topology == 0 ? triode
                 : topology == 1 ? pentode
                                 : std::tanh((triode + pentode) * 0.9f);
        if (softClip) out = std::tanh(out * (1.0f + density));
        return out;
    };
    // DRIVE sets how hard the valve works, not how loud it comes out.
    const auto compensate = levelCompensation([&](float x) { return valveStage(x * driveGain); });
    for (int channel = 0; channel < channels; ++channel)
    {
        auto& filters = valveFilters[static_cast<size_t>(channel)];
        const auto tone = value(state, "tone") * 0.01f;
        filters[0].setHighShelf(sampleRate, 3200.0f,
                                gainFromDb(tone * 8.0f + value(state, "pre_emphasis") * 0.06f));
        filters[1].setHighShelf(sampleRate, 4200.0f,
                                gainFromDb(-value(state, "post_emphasis") * 0.06f));
        auto* samples = buffer.getWritePointer(channel);
        for (int sample = 0; sample < samplesPerChannel; ++sample)
        {
            // EVEN / ODD sets how far off centre the valve is driven. Asymmetry
            // is what makes even-order harmonics, so EVEN runs the stage
            // off-centre and ODD runs it symmetrically. It shapes every topology.
            const auto processed = valveStage(filters[0].process(samples[sample] * driveGain));
            samples[sample] = filters[1].process(processed * compensate);
        }
    }
    const auto mix = juce::jlimit(0.0f, 1.0f, value(state, "mix", 100.0f) * 0.01f);
    for (int channel = 0; channel < channels; ++channel)
    {
        auto* samples = buffer.getWritePointer(channel);
        const auto* dry = dryBuffer.data() + channel * samplesPerChannel;
        for (int sample = 0; sample < samplesPerChannel; ++sample)
            samples[sample] = dry[sample] + mix * (samples[sample] - dry[sample]);
    }
    buffer.applyGain(gainFromDb(value(state, "output")));
}

void AnchorDSP::processAnalogCompressor(juce::AudioBuffer<float>& buffer,
                                        const juce::AudioProcessorValueTreeState& state,
                                        const juce::String& pluginId)
{
    const auto samplesPerChannel = buffer.getNumSamples();
    const auto channels = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    for (int channel = 0; channel < channels; ++channel)
        juce::FloatVectorOperations::copy(dryBuffer.data() + channel * samplesPerChannel,
                                          buffer.getReadPointer(channel), samplesPerChannel);

    float threshold = -18.0f;
    float ratio = 4.0f;
    float attackMs = 10.0f;
    float releaseMs = 300.0f;
    float makeupDb = 0.0f;
    float saturation = 0.0f;
    float stereoLink = 1.0f;
    bool useExternalSidechain = false;
    // What tells the three apart: the knee, and how the recovery listens to
    // the programme. FET: near-hard knee, release as set. Opto: soft knee and
    // a two-stage recovery whose slow tail grows with how long it has been
    // working. VCA: the knee switch is a real curve, AUTO is programme-dependent.
    float kneeDb = 2.0f;
    float programShare = 0.0f;      // how much of the recovery the slow stage owns
    float programMinMs = 0.0f, programMaxMs = 0.0f;
    if (pluginId == "A06")
    {
        const std::array<float, 6> ratios { 2.0f, 4.0f, 8.0f, 12.0f, 20.0f, 30.0f };
        ratio = ratios[static_cast<size_t>(juce::jlimit(0, 5,
                    static_cast<int>(std::lround(value(state, "ratio", 1.0f)))) )];
        attackMs = value(state, "attack", 1.0f);
        releaseMs = value(state, "release", 200.0f);
        makeupDb = value(state, "makeup");
        saturation = value(state, "saturation", 15.0f) * 0.01f;
        useExternalSidechain = value(state, "external_sc") > 0.5f
                               && buffer.getNumChannels() >= channels * 2;
        buffer.applyGain(gainFromDb(value(state, "input")));
    }
    else if (pluginId == "A07")
    {
        threshold = -6.0f - value(state, "peak_reduction", 35.0f) * 0.48f;
        ratio = 4.0f;
        attackMs = value(state, "response", 1.0f) < 0.5f ? 8.0f : 25.0f;
        releaseMs = juce::jmax(40.0f, value(state, "release", 0.6f) * 1000.0f * 0.35f);   // the fast half of the opto cell
        kneeDb = 10.0f;
        programShare = 0.5f;
        programMinMs = value(state, "release", 0.6f) * 1000.0f;
        programMaxMs = programMinMs * 5.0f;
        makeupDb = value(state, "gain");
        saturation = value(state, "saturation", 15.0f) * 0.01f;
        stereoLink = value(state, "stereo_link", 100.0f) * 0.01f;
    }
    else
    {
        const std::array<float, 4> ratios { 1.5f, 2.0f, 4.0f, 10.0f };
        threshold = value(state, "threshold", -18.0f);
        kneeDb = value(state, "knee", 1.0f) > 0.5f ? 12.0f : 0.0f;
        ratio = ratios[static_cast<size_t>(juce::jlimit(0, 3,
                    static_cast<int>(std::lround(value(state, "ratio", 2.0f)))) )];
        attackMs = value(state, "attack", 10.0f);
        releaseMs = value(state, "release", 0.3f) * 1000.0f;
        if (value(state, "auto_release") > 0.5f)
        {
            // AUTO: quick after a brief grab, slow after a sustained one.
            releaseMs = 80.0f;
            programShare = 0.6f;
            programMinMs = 120.0f;
            programMaxMs = 900.0f;
        }
        makeupDb = value(state, "makeup");
        stereoLink = value(state, "stereo_link", 100.0f) * 0.01f;
    }

    for (int channel = 0; channel < channels; ++channel)
    {
        dynamicsSidechainFilters[static_cast<size_t>(channel)].setHighPass(
            sampleRate, value(state, "sc_hpf", 80.0f));
        analogDynamicsEnvelopes[static_cast<size_t>(channel)].setAttackRelease(attackMs, releaseMs);
    }

    float deepestReduction = 0.0f;
    const auto holdReference = 0.1f * static_cast<float>(sampleRate);   // 100 ms of work counts as "sustained"
    for (int sample = 0; sample < samplesPerChannel; ++sample)
    {
        std::array<float, maxChannels> gainDb {};
        float linkedGain = 0.0f;
        for (int channel = 0; channel < channels; ++channel)
        {
            const auto c = static_cast<size_t>(channel);
            const auto detectorChannel = useExternalSidechain ? channel + channels : channel;
            const auto detector = dynamicsSidechainFilters[c].process(buffer.getSample(detectorChannel, sample));
            const auto envelope = analogDynamicsEnvelopes[c].processSample(detector);
            auto wanted = DynamicsGainComputer::gainDecibels(
                juce::Decibels::gainToDecibels(envelope, -120.0f), threshold, ratio, -36.0f,
                DynamicsGainComputer::Mode::compress, kneeDb);
            if (programShare > 0.0f)
            {
                // The slow stage follows the reduction down at once and lets go
                // over a time that stretches with how long it has been holding.
                auto& slow = analogProgramDb[c];
                auto& hold = analogHoldSamples[c];
                if (wanted < slow) { slow = wanted; hold = juce::jmin(hold + 1.0f, 1.0e7f); }
                else
                {
                    const auto stretch = juce::jlimit(0.0f, 1.0f, hold / (holdReference * 10.0f));
                    const auto releaseFor = juce::jmap(stretch, programMinMs, programMaxMs);
                    const auto coefficient = std::exp(-1.0f / (0.001f * releaseFor * static_cast<float>(sampleRate)));
                    slow = wanted + coefficient * (slow - wanted);
                    hold = juce::jmax(0.0f, hold - 0.25f);
                }
                wanted = juce::jmap(programShare, wanted, slow);
            }
            gainDb[c] = wanted;
            linkedGain = juce::jmin(linkedGain, gainDb[c]);
        }
        for (int channel = 0; channel < channels; ++channel)
        {
            const auto appliedDb = juce::jmap(juce::jlimit(0.0f, 1.0f, stereoLink),
                                              gainDb[static_cast<size_t>(channel)], linkedGain);
            deepestReduction = juce::jmin(deepestReduction, appliedDb);
            auto processed = buffer.getSample(channel, sample) * gainFromDb(appliedDb + makeupDb);
            if (saturation > 0.0f)
                processed = juce::jmap(saturation, processed, std::tanh(processed * 1.5f) / 1.2f);
            buffer.setSample(channel, sample, processed);
        }
    }

    analogGainReduction.store(deepestReduction);
    const auto mix = juce::jlimit(0.0f, 1.0f, value(state, "mix", 100.0f) * 0.01f);
    for (int channel = 0; channel < channels; ++channel)
    {
        auto* samples = buffer.getWritePointer(channel);
        const auto* dry = dryBuffer.data() + channel * samplesPerChannel;
        for (int sample = 0; sample < samplesPerChannel; ++sample)
            samples[sample] = dry[sample] + mix * (samples[sample] - dry[sample]);
    }
    if (pluginId == "A06" || pluginId == "A07")
        buffer.applyGain(gainFromDb(value(state, "output")));
}

void AnchorDSP::processPassiveEq(juce::AudioBuffer<float>& buffer,
                                 const juce::AudioProcessorValueTreeState& state)
{
    const auto channels = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    const auto tube = value(state, "output_stage") < 0.5f;
    const auto drive = value(state, "drive", 10.0f) * 0.01f;
    // The output stage is driven by DRIVE and brought back to unity at a mixing level.
    const auto stageCurve = [tube](float x) { return tube ? std::tanh(x * 1.15f) / 1.05f : std::atan(x * 1.1f) * 0.92f; };
    const auto compensate = levelCompensation([&](float x) { const auto driven = x * (1.0f + drive * 2.0f); return juce::jmap(drive, driven, stageCurve(driven)); });
    for (int channel = 0; channel < channels; ++channel)
    {
        // The passive design's boost and cut are separate networks sharing one
        // frequency selector: the cut sits above the low boost and below the
        // high boost, which is why boosting and cutting at once does not
        // cancel but carves the classic curve.
        auto& filters = passiveEqFilters[static_cast<size_t>(channel)];
        const auto lowFrequency = value(state, "low_freq", 60.0f);
        const auto highFrequency = value(state, "high_freq", 10000.0f);
        filters[0].setLowShelf(sampleRate, lowFrequency, gainFromDb(value(state, "low_boost")));
        filters[1].setLowShelf(sampleRate, juce::jlimit(20.0f, 2000.0f, lowFrequency * 2.6f),
                               gainFromDb(-value(state, "low_cut")));
        filters[2].setPeak(sampleRate, value(state, "mid_freq", 1200.0f), 0.6f,
                           gainFromDb(value(state, "mid_gain")));
        filters[3].setHighShelf(sampleRate, highFrequency, gainFromDb(value(state, "high_boost")));
        filters[4].setHighShelf(sampleRate, juce::jlimit(1000.0f, 20000.0f, highFrequency * 0.55f),
                                gainFromDb(-value(state, "high_cut")));
        auto* samples = buffer.getWritePointer(channel);
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            auto processed = samples[sample] * (1.0f + drive * 2.0f);
            for (auto& filter : filters) processed = filter.process(processed);
            samples[sample] = juce::jmap(drive, processed, stageCurve(processed)) * compensate;
        }
    }
    buffer.applyGain(gainFromDb(value(state, "output")));
}

void AnchorDSP::processPlate(juce::AudioBuffer<float>& buffer,
                             const juce::AudioProcessorValueTreeState& state)
{
    const auto samplesPerChannel = buffer.getNumSamples();
    const auto channels = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    for (int channel = 0; channel < channels; ++channel)
        juce::FloatVectorOperations::copy(dryBuffer.data() + channel * samplesPerChannel,
                                          buffer.getReadPointer(channel), samplesPerChannel);
    const auto plate = juce::jlimit(0, 3, static_cast<int>(std::lround(value(state, "plate"))));
    // Input stage, phase and the era / tension switches from the faceplate.
    const auto inputGain = gainFromDb(value(state, "input")) * (value(state, "phase") > 0.5f ? -1.0f : 1.0f);
    const auto vintage = value(state, "era") > 0.5f;
    const auto tension = juce::jlimit(0, 2, static_cast<int>(std::lround(value(state, "tension", 1.0f))));
    const auto hpfEngaged = value(state, "hpf", 1.0f) > 0.5f;
    plateBypass.setTargetValue(value(state, "bypass") > 0.5f ? 1.0f : 0.0f);
    for (int channel = 0; channel < channels; ++channel)
        buffer.applyGain(channel, 0, samplesPerChannel, inputGain);
    const auto preDelaySamples = static_cast<size_t>(std::lround(value(state, "pre_delay", 25.0f)
                                                                 * 0.001 * sampleRate));
    const auto decay = value(state, "decay", 2.5f);
    // A slack plate rings longer and darker; a tight one is shorter and brighter.
    // Vintage adds the extra HF loss of an older transducer pair.
    const std::array<float, 3> tensionScale { 1.08f, 1.0f, 0.93f };
    const std::array<float, 3> tensionDamping { 0.06f, 0.0f, -0.04f };
    const auto damping = juce::jlimit(0.02f, 0.98f, value(state, "damp", 45.0f) * 0.009f + 0.05f
                                      + tensionDamping[static_cast<size_t>(tension)] + (vintage ? 0.10f : 0.0f));
    const auto drive = value(state, "drive", 10.0f) * 0.01f;
    const auto crosstalk = value(state, "crosstalk", 25.0f) * 0.01f;
    const auto noiseAmount = value(state, "noise") * 0.000001f;
    const auto width = value(state, "width", 110.0f) * 0.01f;
    const std::array<double, plateLineCount> baseTimes { 0.0297, 0.0371, 0.0411, 0.0437 };
    const auto plateScale = (0.88 + 0.08 * plate) * tensionScale[static_cast<size_t>(tension)];

    for (int channel = 0; channel < channels; ++channel)
    {
        auto& preDelay = platePreDelay[static_cast<size_t>(channel)];
        auto& prePosition = platePreDelayPosition[static_cast<size_t>(channel)];
        auto& random = noiseState[static_cast<size_t>(channel)];
        if (hpfEngaged)
            plateToneFilters[static_cast<size_t>(channel)][0].setHighPass(
                sampleRate, value(state, "bass_cut", 80.0f));
        else
            plateToneFilters[static_cast<size_t>(channel)][0].setIdentity();
        plateToneFilters[static_cast<size_t>(channel)][1].setHighShelf(
            sampleRate, 6500.0f, gainFromDb(value(state, "treble")));
        if (vintage)
            plateToneFilters[static_cast<size_t>(channel)][2].setFirstOrderLowPass(sampleRate, 5200.0f);
        else
            plateToneFilters[static_cast<size_t>(channel)][2].setIdentity();
        auto* output = buffer.getWritePointer(channel);
        for (int sample = 0; sample < samplesPerChannel; ++sample)
        {
            preDelay[prePosition] = output[sample];
            const auto read = (prePosition + preDelay.size()
                               - juce::jmin(preDelaySamples, preDelay.size() - 1)) % preDelay.size();
            const auto input = std::tanh(preDelay[read] * (1.0f + drive * 2.0f));
            prePosition = (prePosition + 1) % preDelay.size();

            std::array<float, plateLineCount> taps {};
            std::array<float, plateLineCount> damped {};
            for (size_t line = 0; line < plateLineCount; ++line)
            {
                auto& storage = plateLines[static_cast<size_t>(channel)][line];
                auto& position = platePositions[static_cast<size_t>(channel)][line];
                const auto length = juce::jlimit<size_t>(2, storage.size() - 1,
                    static_cast<size_t>(std::lround(baseTimes[line] * plateScale * sampleRate)));
                const auto readPosition = (position + storage.size() - length) % storage.size();
                taps[line] = storage[readPosition];
                plateDampingState[static_cast<size_t>(channel)][line]
                    += damping * (taps[line] - plateDampingState[static_cast<size_t>(channel)][line]);
                damped[line] = plateDampingState[static_cast<size_t>(channel)][line];
            }
            // Energy-preserving 4x4 Hadamard feedback matrix. The previous shared-sum
            // feedback could exceed unity and howl with dense material.
            const std::array<float, plateLineCount> scattered {
                (damped[0] + damped[1] + damped[2] + damped[3]) * 0.5f,
                (damped[0] - damped[1] + damped[2] - damped[3]) * 0.5f,
                (damped[0] + damped[1] - damped[2] - damped[3]) * 0.5f,
                (damped[0] - damped[1] - damped[2] + damped[3]) * 0.5f
            };
            for (size_t line = 0; line < plateLineCount; ++line)
            {
                auto& storage = plateLines[static_cast<size_t>(channel)][line];
                auto& position = platePositions[static_cast<size_t>(channel)][line];
                const auto lineSeconds = baseTimes[line] * plateScale;
                const auto feedback = static_cast<float>(std::pow(0.001, lineSeconds / decay));
                storage[position] = input * 0.24f + std::tanh(scattered[line]) * feedback;
                position = (position + 1) % storage.size();
            }
            random = random * 1664525u + 1013904223u;
            auto wet = (taps[0] + taps[1] - taps[2] + taps[3]) * 0.24f;
            wet += (static_cast<float>(random >> 8) / 8388607.5f - 1.0f) * noiseAmount;
            wet = std::tanh(wet * 1.2f) * 2.4f;
            output[sample] = plateToneFilters[static_cast<size_t>(channel)][2].process(
                plateToneFilters[static_cast<size_t>(channel)][1].process(
                    plateToneFilters[static_cast<size_t>(channel)][0].process(wet)));
        }
    }

    if (channels == 2)
        for (int sample = 0; sample < samplesPerChannel; ++sample)
        {
            const auto left = buffer.getSample(0, sample), right = buffer.getSample(1, sample);
            const auto mid = (left + right) * 0.5f;
            const auto side = (left - right) * 0.5f * width;
            buffer.setSample(0, sample, mid + side + right * crosstalk * 0.1f);
            buffer.setSample(1, sample, mid - side + left * crosstalk * 0.1f);
        }
    // Mix against the untouched input, output trim on the processed signal only,
    // then a click-free bypass crossfade back to the untouched input.
    const auto mix = juce::jlimit(0.0f, 1.0f, value(state, "mix", 100.0f) * 0.01f);
    const auto plateDryGain = std::cos(mix * juce::MathConstants<float>::halfPi);
    const auto plateWetGain = std::sin(mix * juce::MathConstants<float>::halfPi);
    const auto outputGain = gainFromDb(value(state, "output"));
    for (int channel = 0; channel < channels; ++channel)
    {
        auto* wet = buffer.getWritePointer(channel);
        const auto* dry = dryBuffer.data() + channel * samplesPerChannel;
        auto bypass = plateBypass;
        for (int sample = 0; sample < samplesPerChannel; ++sample)
        {
            const auto processed = (dry[sample] * inputGain * plateDryGain + wet[sample] * plateWetGain) * outputGain;
            const auto amount = bypass.getNextValue();
            wet[sample] = processed + amount * (dry[sample] - processed);
        }
        if (channel == channels - 1) plateBypass = bypass;
    }
}

void AnchorDSP::processLimiter(juce::AudioBuffer<float>& buffer,
                               const juce::AudioProcessorValueTreeState& state)
{
    // Signal flow: input -> drive -> true-peak detector -> look-ahead gain ->
    // ceiling -> loudness meter. The detector interpolates between samples,
    // so the ceiling holds for what a converter reconstructs, not only for
    // the samples themselves. TARGET LUFS is a real BS.1770 measurement of
    // the output; the drive is trimmed slowly toward it.
    const auto samples = buffer.getNumSamples();
    const auto channels = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    if (samples <= 0 || channels <= 0) return;
    for (int channel = 0; channel < channels; ++channel)
        juce::FloatVectorOperations::copy(dryBuffer.data() + channel * samples, buffer.getReadPointer(channel), samples);

    const auto thresholdDb = value(state, "threshold", -8.0f);
    const auto ceilingDb = value(state, "ceiling", -1.0f);
    const auto ceiling = gainFromDb(ceilingDb);
    const auto targetLufs = value(state, "target_lufs", -14.0f);
    const auto targetOn = value(state, "target_enable") > 0.5f;
    const auto lookaheadMs = value(state, "lookahead", 1.0f);
    auto releaseMs = value(state, "release", 250.0f);
    const auto adaptive = value(state, "release_mode") < 0.5f;
    const auto style = juce::jlimit(0, 3, static_cast<int>(std::lround(value(state, "style", 1.0f))));
    releaseMs *= std::array<float, 4> { 1.35f, 1.0f, 0.72f, 0.5f }[static_cast<size_t>(style)];
    const auto link = juce::jlimit(0.0f, 1.0f, value(state, "stereo_link", 100.0f) * 0.01f);
    const auto preserve = juce::jlimit(0.0f, 1.0f, value(state, "transient_preserve", 40.0f) * 0.01f);
    const auto truePeak = value(state, "true_peak", 1.0f) > 0.5f;
    const auto oversamplingIndex = juce::jlimit(0, 4, static_cast<int>(std::lround(value(state, "oversampling", 3.0f))));
    const auto delta = value(state, "delta") > 0.5f;

    // 1x, 2x, 4x, 8x, 16x phases of interpolation. Off means sample peaks.
    const auto phases = truePeak ? (1 << oversamplingIndex) : 1;
    for (auto& detector : limiterDetectors) detector.setPhases(phases);
    const auto window = static_cast<int>(std::lround(lookaheadMs * 0.001 * sampleRate));
    for (auto& stage : limiterLookahead) stage.setWindow(window);
    // The detector reports the peak around the sample eight back, so the
    // audio is delayed by the window plus that, and the host is told the total.
    const auto detectorDelay = dsp::TruePeakDetector::tapsPerPhase / 2;
    const auto totalDelay = window + detectorDelay;
    heritageLatency = totalDelay;

    // Release: the slow path is the control; the fast path lets short
    // transients through, blended by TRANSIENT PRESERVE. Adaptive release
    // speeds up after brief reductions and slows after sustained ones.
    const auto slowCoefficient = std::exp(-1.0f / (0.001f * juce::jmax(5.0f, releaseMs) * static_cast<float>(sampleRate)));
    const auto fastCoefficient = std::exp(-1.0f / (0.001f * 12.0f * static_cast<float>(sampleRate)));

    // TARGET LUFS: measure the output, nudge the drive toward the target. The
    // correction is bounded and slow, so it is a trim, never a pump.
    // The trim is revised every 10 ms on a counter that runs across blocks, so
    // the result does not depend on the host's buffer size.
    const auto trimEvery = juce::jmax(1, static_cast<int>(std::lround(0.010 * sampleRate)));
    const auto trimCoefficient = static_cast<float>(1.0 - std::exp(-trimEvery / (2.5 * sampleRate)));
    // The drive itself glides over 10 ms, so neither a trim revision nor a
    // threshold move steps the audio.
    auto driveTarget = gainFromDb(-thresholdDb + limiterLoudnessTrim);
    if (limiterDrive < 0.0f) limiterDrive = driveTarget;
    const auto driveSmoothing = static_cast<float>(1.0 - std::exp(-1.0 / (0.010 * sampleRate)));

    float deepest = 1.0f;
    for (int sample = 0; sample < samples; ++sample)
    {
        if (++limiterTrimCounter >= trimEvery)
        {
            limiterTrimCounter = 0;
            const auto measured = limiterOutputMeter.shortTermLufs();
            if (! targetOn)
            {
                // TARGET off: any trim glides back to nothing.
                limiterLoudnessTrim += (0.0f - limiterLoudnessTrim) * trimCoefficient;
                driveTarget = gainFromDb(-thresholdDb + limiterLoudnessTrim);
            }
            else if (measured > -60.0f)
            {
                const auto wanted = juce::jlimit(-12.0f, 12.0f, targetLufs - measured + limiterLoudnessTrim);
                limiterLoudnessTrim += (wanted - limiterLoudnessTrim) * trimCoefficient;
                driveTarget = gainFromDb(-thresholdDb + limiterLoudnessTrim);
            }
            limiterMeasuredLufs.store(measured, std::memory_order_relaxed);
        }
        limiterDrive += driveSmoothing * (driveTarget - limiterDrive);
        const auto drive = limiterDrive;
        std::array<float, maxChannels> desired { 1.0f, 1.0f };
        float linkedDesired = 1.0f;
        for (int channel = 0; channel < channels; ++channel)
        {
            const auto c = static_cast<size_t>(channel);
            const auto driven = buffer.getSample(channel, sample) * drive;
            limiterDelay[c][limiterPosition[c]] = driven;
            const auto peak = limiterDetectors[c].push(driven);
            desired[c] = peak > ceiling ? ceiling / peak : 1.0f;
            linkedDesired = juce::jmin(linkedDesired, desired[c]);
        }

        for (int channel = 0; channel < channels; ++channel)
        {
            const auto c = static_cast<size_t>(channel);
            const auto wanted = juce::jmin(desired[c], juce::jmap(link, 1.0f, linkedDesired));

            // Two release envelopes, each only ever at or below what is wanted.
            auto& slow = limiterGain[c];
            auto& fast = limiterFastGain[c];
            auto& hold = limiterHold[c];
            if (wanted < slow) { slow = wanted; hold = juce::jmin(hold + 1.0f, 1.0e6f); }
            else
            {
                const auto stretch = juce::jlimit(0.25f, 2.0f, hold / (0.05f * static_cast<float>(sampleRate)));
                const auto coefficient = adaptive
                    ? std::exp(-1.0f / (0.001f * juce::jlimit(20.0f, 2000.0f, releaseMs * stretch) * static_cast<float>(sampleRate)))
                    : slowCoefficient;
                slow = wanted + coefficient * (slow - wanted);
                hold = juce::jmax(0.0f, hold - 0.5f);
            }
            fast = wanted < fast ? wanted : wanted + fastCoefficient * (fast - wanted);
            const auto blended = juce::jmap(preserve, slow, fast);

            // The look-ahead makes the reduction arrive before the peak, smoothly.
            const auto applied = limiterLookahead[c].push(blended);
            deepest = juce::jmin(deepest, applied);

            auto& delay = limiterDelay[c];
            const auto back = static_cast<size_t>(juce::jmin<int>(totalDelay, static_cast<int>(delay.size()) - 1));
            const auto read = (limiterPosition[c] + delay.size() - back) % delay.size();
            // The safety clamp should never engage; the check measures that it does not.
            const auto limited = juce::jlimit(-ceiling, ceiling, delay[read] * applied);
            limiterPosition[c] = (limiterPosition[c] + 1) % delay.size();

            // The dry path is delayed by the same amount, so DELTA lines up.
            auto& dry = limiterDry[c];
            dry[limiterDryPosition[c]] = dryBuffer[static_cast<size_t>(channel * samples + sample)];
            const auto dryRead = (limiterDryPosition[c] + dry.size() - back) % dry.size();
            const auto alignedDry = dry[dryRead];
            limiterDryPosition[c] = (limiterDryPosition[c] + 1) % dry.size();

            buffer.setSample(channel, sample, delta ? alignedDry - limited : limited);
        }
        limiterOutputMeter.push(buffer.getSample(0, sample), channels > 1 ? buffer.getSample(1, sample) : buffer.getSample(0, sample));
    }
    analogGainReduction.store(juce::Decibels::gainToDecibels(deepest, -60.0f), std::memory_order_relaxed);
}

void AnchorDSP::processDeesser(juce::AudioBuffer<float>& buffer,
                               const juce::AudioProcessorValueTreeState& state)
{
    const auto samples = buffer.getNumSamples();
    const auto channels = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    const auto profile = static_cast<int>(std::lround(value(state, "voice_profile")));
    const auto focus = juce::jlimit(1500.0f, static_cast<float>(sampleRate * 0.4),
                                    value(state, "focus", 6500.0f)
                                    * std::array<float, 3> { 1.0f, 1.15f, 0.85f }[static_cast<size_t>(juce::jlimit(0, 2, profile))]);
    const auto bandwidth = value(state, "bandwidth", 1.2f);
    const auto q = juce::jlimit(0.3f, 12.0f, 1.0f / juce::jmax(0.1f, bandwidth * 0.55f));
    float linkedEnvelope = 0.0f;
    for (int channel = 0; channel < channels; ++channel)
    {
        deesserDetectors[static_cast<size_t>(channel)].setBandPass(sampleRate, focus, q);
        deesserEnvelopes[static_cast<size_t>(channel)].setAttackRelease(
            value(state, "attack", 2.0f), value(state, "release", 120.0f));
        for (int sample = 0; sample < samples; ++sample)
        {
            const auto detector = deesserDetectors[static_cast<size_t>(channel)].process(buffer.getSample(channel, sample));
            dryBuffer[static_cast<size_t>(channel * samples + sample)] = detector;
            deesserEnvelopes[static_cast<size_t>(channel)].processSample(detector);
        }
        linkedEnvelope = juce::jmax(linkedEnvelope, deesserEnvelopes[static_cast<size_t>(channel)].current());
    }
    const auto levelDb = juce::Decibels::gainToDecibels(linkedEnvelope, -120.0f)
                         + value(state, "sensitivity");
    const auto reductionDb = levelDb > value(state, "threshold", -24.0f)
        ? -juce::jmin(value(state, "range", 8.0f), levelDb - value(state, "threshold", -24.0f)) : 0.0f;
    const auto mode = static_cast<int>(std::lround(value(state, "mode", 1.0f)));
    const auto listen = value(state, "listen") > 0.5f;
    for (int channel = 0; channel < channels; ++channel)
    {
        auto* output = buffer.getWritePointer(channel);
        if (listen)
        {
            juce::FloatVectorOperations::copy(output, dryBuffer.data() + channel * samples, samples);
            continue;
        }
        if (mode == 0)
            juce::FloatVectorOperations::multiply(output, gainFromDb(reductionDb), samples);
        else
        {
            deesserFilters[static_cast<size_t>(channel)].setPeak(sampleRate, focus, q,
                                                                 gainFromDb(reductionDb));
            const auto splitAmount = mode == 2 ? 0.7f : 1.0f;
            for (int sample = 0; sample < samples; ++sample)
            {
                const auto dry = output[sample];
                const auto filtered = deesserFilters[static_cast<size_t>(channel)].process(dry);
                output[sample] = dry + splitAmount * (filtered - dry);
            }
        }
    }
}

void AnchorDSP::processResonance(juce::AudioBuffer<float>& buffer,
                                 const juce::AudioProcessorValueTreeState& state)
{
    const auto samples = buffer.getNumSamples();
    const auto channels = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    for (int channel = 0; channel < channels; ++channel)
        juce::FloatVectorOperations::copy(dryBuffer.data() + channel * samples,
                                          buffer.getReadPointer(channel), samples);
    const auto stereoMode = static_cast<int>(std::lround(value(state, "stereo_mode")));
    const auto midSide = channels == 2 && (stereoMode == 1 || stereoMode == 2);
    if (midSide)
        for (int sample = 0; sample < samples; ++sample)
        {
            const auto left = buffer.getSample(0, sample), right = buffer.getSample(1, sample);
            buffer.setSample(0, sample, (left + right) * 0.5f);
            buffer.setSample(1, sample, (left - right) * 0.5f);
        }
    const auto channelActive = [stereoMode](int channel)
    {
        if (stereoMode == 1 || stereoMode == 3) return channel == 0;
        if (stereoMode == 2 || stereoMode == 4) return channel == 1;
        return true;
    };
    const auto low = value(state, "low_freq", 80.0f);
    const auto high = juce::jlimit(low * 1.1f, static_cast<float>(sampleRate * 0.42),
                                   value(state, "high_freq", 18000.0f));
    const auto selectivity = value(state, "selectivity", 60.0f) * 0.01f;
    const auto q = 1.0f + selectivity * 10.0f;
    const auto attack = 2.0f + (100.0f - value(state, "speed", 50.0f)) * 0.25f;
    const auto release = 40.0f + value(state, "smooth", 35.0f) * 5.0f;
    const auto learning = value(state, "learn") > 0.5f;
    const auto frozen = value(state, "freeze") > 0.5f;
    for (size_t band = 0; band < resonanceBandCount; ++band)
    {
        const auto t = static_cast<float>(band) / static_cast<float>(resonanceBandCount - 1);
        const auto frequency = low * std::pow(high / low, t);
        float linked = 0.0f;
        for (int channel = 0; channel < channels; ++channel)
        {
            if (!channelActive(channel)) continue;
            auto& detector = resonanceDetectors[static_cast<size_t>(channel)][band];
            auto& envelope = resonanceEnvelopes[band][static_cast<size_t>(channel)];
            detector.setBandPass(sampleRate, frequency, q);
            envelope.setAttackRelease(attack, release);
            for (int sample = 0; sample < samples; ++sample)
                envelope.processSample(detector.process(buffer.getSample(channel, sample)));
            linked = juce::jmax(linked, envelope.current());
        }
        if (learning || !resonanceProfileValid)
            resonanceProfile[band] += 0.08f * (linked - resonanceProfile[band]);
        const auto detectorLevel = frozen && resonanceProfileValid ? resonanceProfile[band] : linked;
        const auto sensitivity = value(state, "sensitivity", 50.0f) * 0.01f;
        const auto excess = juce::jmax(0.0f, juce::Decibels::gainToDecibels(detectorLevel, -120.0f)
                                             + 42.0f + sensitivity * 18.0f);
        const auto reduction = -juce::jmin(18.0f, excess * value(state, "depth", 35.0f) * 0.012f);
        for (int channel = 0; channel < channels; ++channel)
        {
            if (!channelActive(channel)) continue;
            auto& filter = resonanceFilters[static_cast<size_t>(channel)][band];
            filter.setPeak(sampleRate, frequency, q, gainFromDb(reduction));
            auto* output = buffer.getWritePointer(channel);
            for (int sample = 0; sample < samples; ++sample) output[sample] = filter.process(output[sample]);
        }
    }
    if (learning || !resonanceProfileValid) resonanceProfileValid = true;
    if (midSide)
        for (int sample = 0; sample < samples; ++sample)
        {
            const auto mid = buffer.getSample(0, sample), side = buffer.getSample(1, sample);
            buffer.setSample(0, sample, mid + side);
            buffer.setSample(1, sample, mid - side);
        }
    const auto transientKeep = value(state, "transient_keep", 65.0f) * 0.01f;
    for (int channel = 0; channel < channels; ++channel)
    {
        auto* output = buffer.getWritePointer(channel);
        const auto* dry = dryBuffer.data() + channel * samples;
        analogDynamicsEnvelopes[static_cast<size_t>(channel)].setAttackRelease(12.0f, 100.0f);
        for (int sample = 0; sample < samples; ++sample)
        {
            const auto envelope = analogDynamicsEnvelopes[static_cast<size_t>(channel)].processSample(dry[sample]);
            const auto transient = juce::jlimit(0.0f, 1.0f, (std::abs(dry[sample]) - envelope) * 5.0f);
            output[sample] = juce::jmap(transient * transientKeep, output[sample], dry[sample]);
        }
    }
    if (value(state, "delta") > 0.5f)
        for (int channel = 0; channel < channels; ++channel)
        {
            auto* output = buffer.getWritePointer(channel);
            const auto* dry = dryBuffer.data() + channel * samples;
            for (int sample = 0; sample < samples; ++sample) output[sample] = dry[sample] - output[sample];
        }
}

void AnchorDSP::processFrequencyShaper(juce::AudioBuffer<float>& buffer,
                                       const juce::AudioProcessorValueTreeState& state)
{
    const auto samples = buffer.getNumSamples();
    const auto channels = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    const auto scratch = [this](int channel, size_t slot) { return spectraBuffer.data() + (static_cast<size_t>(channel) * (spectraBands + 2) + slot) * spectraStride; };
    for (int c=0;c<channels;++c){juce::FloatVectorOperations::copy(dryBuffer.data()+c*samples,buffer.getReadPointer(c),samples);juce::FloatVectorOperations::copy(scratch(c,spectraBands),buffer.getReadPointer(c),samples);}
    float previous=20.0f;
    for(int x=0;x<5;++x){const auto id="xover."+juce::String(x+1).paddedLeft('0',2)+".frequency";const auto maximum=static_cast<float>(sampleRate*.44);const auto frequency=juce::jlimit(juce::jmin(maximum,previous*1.25f),maximum,value(state,id,1000.0f));previous=frequency;
        for(int c=0;c<channels;++c){const auto sourceSlot=spectraBands+static_cast<size_t>(x&1),destinationSlot=spectraBands+static_cast<size_t>((x+1)&1);const auto*source=scratch(c,sourceSlot);auto*low=scratch(c,static_cast<size_t>(x));auto*high=scratch(c,destinationSlot);auto&lp=spectraLowPass[static_cast<size_t>(c)][static_cast<size_t>(x)];auto&hp=spectraHighPass[static_cast<size_t>(c)][static_cast<size_t>(x)];for(auto&f:lp)f.setLowPass(sampleRate,frequency);for(auto&f:hp)f.setHighPass(sampleRate,frequency);for(int i=0;i<samples;++i){auto l=source[i],h=source[i];for(auto&f:lp)l=f.process(l);for(auto&f:hp)h=f.process(h);low[i]=l;high[i]=h;}}}
    for(int c=0;c<channels;++c){juce::FloatVectorOperations::copy(scratch(c,5),scratch(c,spectraBands+1),samples);juce::FloatVectorOperations::clear(scratch(c,spectraBands),samples);}
    bool anySolo=false;for(int z=0;z<6;++z)anySolo=anySolo||value(state,"zone."+juce::String(z+1).paddedLeft('0',2)+".solo")>.5f;
    for(int z=0;z<6;++z){const auto prefix="zone."+juce::String(z+1).paddedLeft('0',2);const auto enabled=value(state,prefix+".enabled",1)>.5f;const auto solo=value(state,prefix+".solo")>.5f;const auto amount=value(state,prefix+".harmonics")/48.0f;const auto density=value(state,prefix+".density",50)*.01f;for(int c=0;c<channels;++c){auto*b=scratch(c,static_cast<size_t>(z));if(!enabled||(anySolo&&!solo)){juce::FloatVectorOperations::clear(b,samples);continue;}auto*split=scratch(c,spectraBands);for(int i=0;i<samples;++i){const auto dry=b[i];split[i]+=dry;const auto wet=std::tanh(dry*(1.0f+amount*(2.0f+density*4.0f)));b[i]=juce::jmap(amount,dry,wet);}}if(channels==2){const auto width=value(state,prefix+".width",100)*.01f;auto*l=scratch(0,static_cast<size_t>(z));auto*r=scratch(1,static_cast<size_t>(z));for(int i=0;i<samples;++i){const auto m=(l[i]+r[i])*.5f,s=(l[i]-r[i])*.5f*width;l[i]=m+s;r[i]=m-s;}}}
    const auto wetMix=value(state,"global_mix",50)*.01f,direct=gainFromDb(value(state,"direct"));
    const auto punch=value(state,"punch")*.01f;
    float harmonicTotal=0.0f;
    for(int z=0;z<6;++z)harmonicTotal+=value(state,"zone."+juce::String(z+1).paddedLeft('0',2)+".harmonics")/48.0f;
    const auto automaticGain=value(state,"auto_gain",1)>.5f?1.0f/(1.0f+harmonicTotal*.05f):1.0f;
    for(int c=0;c<channels;++c)
    {
        auto*out=buffer.getWritePointer(c);const auto*dry=dryBuffer.data()+c*samples;
        analogDynamicsEnvelopes[static_cast<size_t>(c)].setAttackRelease(1.0f,80.0f);
        for(int i=0;i<samples;++i)
        {
            float wet=0;for(int z=0;z<6;++z)wet+=scratch(c,static_cast<size_t>(z))[i];const auto split=scratch(c,spectraBands)[i];
            const auto envelope=analogDynamicsEnvelopes[static_cast<size_t>(c)].processSample(dry[i]);
            const auto transient=juce::jmax(0.0f,std::abs(dry[i])-envelope);
            wet*=automaticGain*juce::jmax(0.0f,1.0f+punch*transient*4.0f);
            out[i]=split*(1.0f-wetMix)+wet*wetMix+dry[i]*direct;
        }
    }
}

void AnchorDSP::processOrbit(juce::AudioBuffer<float>& buffer,const juce::AudioProcessorValueTreeState& state)
{
    // Signal flow: input -> delay line. The main echo is read at TIME and is
    // the only thing fed back, so TIME and FEEDBACK behave the way every
    // delay does. The eight taps are extra reads of the same line, each with
    // its own time, level, pan and filter, so they repeat with the loop.
    const auto samples = buffer.getNumSamples();
    const auto channels = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    if (samples <= 0 || channels <= 0) return;

    const auto feedback = juce::jlimit(0.0f, 0.98f, value(state, "feedback", 35.0f) * 0.01f);
    const auto mix = juce::jlimit(0.0f, 1.0f, value(state, "mix", 25.0f) * 0.01f);
    const auto duck = juce::jlimit(0.0f, 1.0f, value(state, "duck", 25.0f) * 0.01f);
    const auto freeze = value(state, "freeze") > 0.5f;
    const auto sync = value(state, "tempo_sync", 1.0f) > 0.5f;
    const auto modRate = value(state, "mod_rate", 0.35f);
    const auto modDepth = freeze ? 0.0f : value(state, "mod_depth", 3.0f);
    const auto dryGain = std::cos(mix * juce::MathConstants<float>::halfPi);
    const auto wetGain = std::sin(mix * juce::MathConstants<float>::halfPi);

    // Tempo sync snaps every time to the host's sixteenth-note grid.
    const auto grid = static_cast<float>(60000.0 / juce::jlimit(20.0, 400.0, hostBpm) / 4.0);
    const auto snap = [sync, grid](float ms) { return sync ? juce::jmax(grid, std::round(ms / grid) * grid) : ms; };
    const auto toSamples = static_cast<float>(sampleRate * 0.001);
    const auto baseTarget = juce::jlimit(1.0f, 6000.0f, snap(value(state, "time", 375.0f))) * toSamples;

    std::array<bool, 8> tapEnabled {};
    std::array<float, 8> tapTarget {}, tapLevels {}, tapPanLeft {}, tapPanRight {}, tapPhaseSine {}, tapPhaseCosine {};
    float gainSum = 1.0f;   // the main echo
    for (int tap = 0; tap < 8; ++tap)
    {
        const auto index = static_cast<size_t>(tap);
        const auto prefix = "tap." + juce::String(tap + 1).paddedLeft('0', 2);
        tapEnabled[index] = value(state, prefix + ".enabled", tap == 0 ? 1.0f : 0.0f) >= 0.5f;
        tapTarget[index] = juce::jlimit(1.0f, 6000.0f, snap(value(state, prefix + ".time", 250.0f))) * toSamples;
        tapLevels[index] = gainFromDb(value(state, prefix + ".level", -6.0f));
        const auto pan = juce::jlimit(-1.0f, 1.0f, value(state, prefix + ".pan") * 0.01f);
        tapPanLeft[index] = std::sqrt((1.0f - pan) * 0.5f) * 1.41421356f;
        tapPanRight[index] = std::sqrt((1.0f + pan) * 0.5f) * 1.41421356f;
        tapPhaseSine[index] = static_cast<float>(std::sin(static_cast<double>(tap) * 0.9));
        tapPhaseCosine[index] = static_cast<float>(std::cos(static_cast<double>(tap) * 0.9));
        if (tapEnabled[index]) gainSum += tapLevels[index];
        for (int channel = 0; channel < channels; ++channel)
            orbitTapFilters[static_cast<size_t>(channel)][index].setLowPass(
                sampleRate, juce::jlimit(20.0f, static_cast<float>(sampleRate * 0.45), value(state, prefix + ".filter", 8000.0f)));
    }
    const auto wetNormalise = 1.0f / juce::jmax(1.0f, gainSum * 0.7f);

    for (int channel = 0; channel < channels; ++channel)
    {
        orbitDuckEnvelopes[static_cast<size_t>(channel)].setAttackRelease(5.0f, 120.0f);
        // The loop darkens a little on every repeat, like tape and bucket-brigade echoes.
        orbitMainFilter[static_cast<size_t>(channel)].setLowPass(sampleRate, static_cast<float>(juce::jmin(9000.0, sampleRate * 0.45)));
    }

    // First block after a reset: start on the target rather than sweeping to it.
    if (orbitBaseSmooth <= 0.0f)
    {
        orbitBaseSmooth = baseTarget;
        orbitTapSmooth = tapTarget;
    }

    const auto phaseStep = juce::MathConstants<double>::twoPi * modRate / sampleRate;
    auto phaseSine = static_cast<float>(std::sin(orbitPhase));
    auto phaseCosine = static_cast<float>(std::cos(orbitPhase));
    const auto stepSine = static_cast<float>(std::sin(phaseStep));
    const auto stepCosine = static_cast<float>(std::cos(phaseStep));
    const auto modSamples = modDepth * toSamples;
    // Time changes glide, which bends pitch like a real echo instead of clicking.
    const auto glide = static_cast<float>(1.0 - std::exp(-1.0 / (0.08 * sampleRate)));
    const auto ease = static_cast<float>(1.0 - std::exp(-1.0 / (0.012 * sampleRate)));

    // Linear-interpolated read `delaySamples` behind the write position.
    const auto readAt = [](const std::vector<float>& line, size_t writePosition, float delaySamples)
    {
        const auto size = line.size();
        const auto limited = juce::jlimit(1.0f, static_cast<float>(size) - 3.0f, delaySamples);
        const auto whole = static_cast<size_t>(limited);
        const auto fraction = limited - static_cast<float>(whole);
        const auto first = (writePosition + size - whole) % size;
        const auto second = (first + size - 1) % size;
        return line[first] + fraction * (line[second] - line[first]);
    };

    for (int sample = 0; sample < samples; ++sample)
    {
        // Never faster than 0.7 samples per sample: pitch bends between roughly
        // a third and one and two thirds, as a tape echo does, and never tears.
        // The speed itself eases in and out: starting a bend at full speed puts
        // a kink in the waveform, which is heard as a tick.
        const auto slew = [glide, ease](float& current, float& velocity, float target)
        {
            velocity += ease * (juce::jlimit(-0.7f, 0.7f, glide * (target - current)) - velocity);
            current += velocity;
        };
        slew(orbitBaseSmooth, orbitBaseVelocity, baseTarget);
        for (size_t tap = 0; tap < 8; ++tap)
            slew(orbitTapSmooth[tap], orbitTapVelocity[tap], tapTarget[tap]);

        for (int channel = 0; channel < channels; ++channel)
        {
            const auto channelIndex = static_cast<size_t>(channel);
            auto& delay = orbitDelay[channelIndex];
            const auto position = orbitPosition[channelIndex];
            const auto input = buffer.getSample(channel, sample);

            const auto raw = readAt(delay, position, orbitBaseSmooth + modSamples * phaseSine);
            const auto mainEcho = orbitMainFilter[channelIndex].process(raw);

            float wet = mainEcho;
            for (size_t tap = 0; tap < 8; ++tap)
            {
                if (! tapEnabled[tap]) continue;
                const auto modulation = phaseSine * tapPhaseCosine[tap] + phaseCosine * tapPhaseSine[tap];
                const auto tapped = readAt(delay, position, orbitTapSmooth[tap] + modSamples * modulation);
                wet += orbitTapFilters[channelIndex][tap].process(tapped) * tapLevels[tap]
                     * (channels == 1 ? 1.0f : (channel == 0 ? tapPanLeft[tap] : tapPanRight[tap]));
            }
            wet *= wetNormalise;

            // Frozen: the loop recirculates untouched and takes no new input.
            const auto limited = std::tanh(mainEcho * 0.8f) * 1.25f;
            delay[position] = freeze ? raw : input + feedback * limited;
            orbitPosition[channelIndex] = (position + 1) % delay.size();

            const auto envelope = orbitDuckEnvelopes[channelIndex].processSample(input);
            wet *= juce::jlimit(0.1f, 1.0f, 1.0f - duck * envelope * 2.0f);
            const auto output = dryGain * input + wetGain * wet;
            buffer.setSample(channel, sample, std::isfinite(output) ? output : input);
        }
        const auto nextSine = phaseSine * stepCosine + phaseCosine * stepSine;
        phaseCosine = phaseCosine * stepCosine - phaseSine * stepSine;
        phaseSine = nextSine;
    }
    orbitPhase = std::fmod(orbitPhase + phaseStep * samples, juce::MathConstants<double>::twoPi);
}

void AnchorDSP::processSpaceReverb(juce::AudioBuffer<float>& buffer,
                                   const juce::AudioProcessorValueTreeState& state)
{
    // A true stereo reverb: pre-delay -> early reflections and four all-pass
    // diffusers per side -> an eight-line feedback network mixed by a Hadamard
    // matrix. Each line's gain is set from its own length, so DECAY is the
    // real time the tail takes to fall 60 dB.
    const auto samples = buffer.getNumSamples();
    const auto channels = juce::jmin<int>(buffer.getNumChannels(), static_cast<int>(maxChannels));
    if (samples <= 0 || channels <= 0) return;

    const auto preSamples = static_cast<float>(value(state, "pre_delay", 25.0f) * 0.001 * sampleRate);
    const auto decay = juce::jlimit(0.1f, 40.0f, value(state, "decay", 2.4f));
    const auto sizeTarget = 0.5f + juce::jlimit(0.0f, 1.0f, value(state, "size", 70.0f) * 0.01f) * 0.9f;
    const auto density = juce::jlimit(0.0f, 1.0f, value(state, "density", 65.0f) * 0.01f);
    const auto diffusion = 0.35f + juce::jlimit(0.0f, 1.0f, value(state, "diffusion", 60.0f) * 0.01f) * 0.4f;
    const auto lateMix = juce::jlimit(0.0f, 1.0f, (value(state, "early_late") + 100.0f) * 0.005f);
    const auto lowDamp = juce::jlimit(0.1f, 2.0f, value(state, "low_damp", 0.8f));
    const auto highDamp = juce::jlimit(0.1f, 2.0f, value(state, "high_damp", 0.6f));
    const auto modRate = value(state, "mod_rate", 0.35f);
    const auto freeze = value(state, "freeze") > 0.5f;
    const auto modSamples = freeze ? 0.0f : static_cast<float>(value(state, "mod_depth", 20.0f) * 0.01 * 0.0015 * sampleRate);
    const auto duck = juce::jlimit(0.0f, 1.0f, value(state, "duck", 20.0f) * 0.01f);
    const auto width = value(state, "width", 120.0f) * 0.01f;
    const auto mix = juce::jlimit(0.0f, 1.0f, value(state, "mix", 25.0f) * 0.01f);
    // Equal-power crossfade: turning MIX up never dips the level.
    const auto spaceDryGain = std::cos(mix * juce::MathConstants<float>::halfPi);
    const auto spaceWetGain = std::sin(mix * juce::MathConstants<float>::halfPi);

    static constexpr std::array<double, spaceLineCount> lineSeconds { 0.0297, 0.0371, 0.0411, 0.0437, 0.0533, 0.0599, 0.0677, 0.0731 };
    static constexpr std::array<std::array<double, 4>, 2> diffuserSeconds {{ { 0.00477, 0.00359, 0.01273, 0.00931 },
                                                                            { 0.00503, 0.00391, 0.01337, 0.00887 } }};
    static constexpr std::array<double, 6> earlySeconds { 0.0071, 0.0113, 0.0179, 0.0233, 0.0311, 0.0413 };
    static constexpr std::array<float, 6> earlyGains { 0.80f, 0.68f, 0.55f, 0.46f, 0.37f, 0.30f };
    static constexpr std::array<float, spaceLineCount> signLeft { 1, -1, 1, -1, 1, -1, 1, -1 };
    static constexpr std::array<float, spaceLineCount> signRight { 1, 1, -1, -1, 1, 1, -1, -1 };
    constexpr float inputGain = 0.3f;

    // High damping: a one-pole low-pass in every line. Low damping below 1
    // drains the lows inside the loop; above 1 lifts them at the output, which
    // cannot destabilise the network.
    const auto dampCutoff = juce::jmin(2500.0 * std::pow(2.0, (highDamp - 0.1) / 1.9 * 3.8), sampleRate * 0.45);
    const auto dampCoefficient = freeze ? 1.0f : static_cast<float>(1.0 - std::exp(-juce::MathConstants<double>::twoPi * dampCutoff / sampleRate));
    const auto lowCoefficient = static_cast<float>(1.0 - std::exp(-juce::MathConstants<double>::twoPi * 200.0 / sampleRate));
    const auto lowDrain = freeze ? 0.0f : juce::jlimit(0.0f, 0.9f, 1.0f - lowDamp) * 0.3f;
    for (int c = 0; c < channels; ++c)
        plateToneFilters[static_cast<size_t>(c)][0].setLowShelf(sampleRate, 180.0f, lowDamp > 1.0f ? 1.0f + (lowDamp - 1.0f) * 0.6f : 1.0f);
    orbitDuckEnvelopes[0].setAttackRelease(5.0f, 180.0f);

    if (spaceSizeSmooth <= 0.0f) spaceSizeSmooth = sizeTarget;
    const auto sizeGlide = static_cast<float>(1.0 - std::exp(-1.0 / (0.15 * sampleRate)));

    // Louder for short rooms, quieter for long halls, so MIX means the same
    // thing at any decay. Held while frozen, when the loop gain is 1.
    if (! freeze)
    {
        const auto reference = std::pow(10.0, -3.0 * 0.0507 * sizeTarget / decay);
        spaceOutScale = static_cast<float>(3.7 * std::pow(juce::jmax(1.0e-4, 1.0 - reference * reference), 0.35));
    }

    const auto readAt = [](const std::vector<float>& line, size_t writePosition, float delaySamples)
    {
        const auto size = line.size();
        const auto limited = juce::jlimit(1.0f, static_cast<float>(size) - 3.0f, delaySamples);
        const auto whole = static_cast<size_t>(limited);
        const auto fraction = limited - static_cast<float>(whole);
        const auto first = (writePosition + size - whole) % size;
        const auto second = (first + size - 1) % size;
        return line[first] + fraction * (line[second] - line[first]);
    };

    const auto phaseStep = juce::MathConstants<double>::twoPi * modRate / sampleRate;
    auto* left = buffer.getWritePointer(0);
    auto* right = channels > 1 ? buffer.getWritePointer(1) : nullptr;

    for (int i = 0; i < samples; ++i)
    {
        spaceSizeSmooth += sizeGlide * (sizeTarget - spaceSizeSmooth);
        const auto size = spaceSizeSmooth;
        const std::array<float, 2> dry { left[i], right != nullptr ? right[i] : left[i] };

        // ---- pre-delay and early reflections, crossing sides like a real room
        std::array<float, 2> delayed {}, early {};
        for (size_t c = 0; c < 2; ++c)
        {
            spacePre[c][spacePrePosition[c]] = dry[c];
            delayed[c] = readAt(spacePre[c], spacePrePosition[c], juce::jmax(1.0f, preSamples));
        }
        for (size_t k = 0; k < earlySeconds.size(); ++k)
        {
            const auto offset = preSamples + static_cast<float>(earlySeconds[k] * size * sampleRate);
            const auto source = k % 2;
            early[0] += earlyGains[k] * readAt(spacePre[source], spacePrePosition[source], offset);
            early[1] += earlyGains[k] * readAt(spacePre[1 - source], spacePrePosition[1 - source], offset);
        }
        for (size_t c = 0; c < 2; ++c) spacePrePosition[c] = (spacePrePosition[c] + 1) % spacePre[c].size();

        // ---- diffusion: DENSITY blends two stages into four
        std::array<float, 2> diffused {};
        for (size_t c = 0; c < 2; ++c)
        {
            auto x = freeze ? 0.0f : delayed[c];
            float afterTwo = 0.0f;
            for (size_t stage = 0; stage < 4; ++stage)
            {
                auto& line = spaceDiffusers[c][stage];
                auto& position = spaceDiffuserPositions[c][stage];
                const auto length = static_cast<float>(diffuserSeconds[c][stage] * (0.6 + 0.6 * (size - 0.5) / 0.9) * sampleRate);
                const auto stored = readAt(line, position, length);
                const auto y = stored - diffusion * x;
                line[position] = x + diffusion * y;
                position = (position + 1) % line.size();
                x = y;
                if (stage == 1) afterTwo = x;
            }
            diffused[c] = afterTwo + density * (x - afterTwo);
        }

        // ---- the network
        std::array<float, spaceLineCount> mixed {};
        float lateLeft = 0.0f, lateRight = 0.0f;
        for (size_t line = 0; line < spaceLineCount; ++line)
        {
            const auto seconds = lineSeconds[line] * size;
            const auto modulation = static_cast<float>(std::sin(spacePhase + static_cast<double>(line) * 0.785398));
            const auto length = static_cast<float>(seconds * sampleRate) + modSamples * modulation;
            auto tap = readAt(spaceLines[line], spacePositions[line], freeze ? std::round(length) : length);

            spaceDampState[line] += dampCoefficient * (tap - spaceDampState[line]);
            tap = spaceDampState[line];
            spaceLowState[line] += lowCoefficient * (tap - spaceLowState[line]);
            tap -= lowDrain * spaceLowState[line];

            lateLeft += signLeft[line] * tap;
            lateRight += signRight[line] * tap;
            mixed[line] = tap * (freeze ? 1.0f : static_cast<float>(std::pow(10.0, -3.0 * seconds / decay)));
        }

        // Fast Walsh-Hadamard transform: every line feeds every other, energy preserved.
        for (size_t span = 1; span < spaceLineCount; span <<= 1)
            for (size_t start = 0; start < spaceLineCount; start += span << 1)
                for (size_t k = start; k < start + span; ++k)
                {
                    const auto a = mixed[k], b = mixed[k + span];
                    mixed[k] = a + b;
                    mixed[k + span] = a - b;
                }
        for (size_t line = 0; line < spaceLineCount; ++line)
        {
            const auto write = diffused[line % 2] * inputGain + mixed[line] * 0.35355339f;
            spaceLines[line][spacePositions[line]] = juce::jlimit(-8.0f, 8.0f, write);
            spacePositions[line] = (spacePositions[line] + 1) % spaceLines[line].size();
        }
        spacePhase += phaseStep;

        // ---- output
        const auto scale = spaceOutScale * 0.35355339f;
        std::array<float, 2> wet { juce::jmap(lateMix, early[0] * 0.45f, lateLeft * scale),
                                   juce::jmap(lateMix, early[1] * 0.45f, lateRight * scale) };
        const auto middle = (wet[0] + wet[1]) * 0.5f, side = (wet[0] - wet[1]) * 0.5f * width;
        wet = { middle + side, middle - side };

        const auto envelope = orbitDuckEnvelopes[0].processSample(juce::jmax(std::abs(dry[0]), std::abs(dry[1])));
        const auto ducking = 1.0f - juce::jlimit(0.0f, 0.9f, duck * envelope * 2.5f);

        if (right != nullptr)
        {
            const auto wetLeft = plateToneFilters[0][0].process(wet[0]) * ducking;
            const auto wetRight = plateToneFilters[1][0].process(wet[1]) * ducking;
            left[i] = dry[0] * spaceDryGain + wetLeft * spaceWetGain;
            right[i] = dry[1] * spaceDryGain + wetRight * spaceWetGain;
        }
        else
        {
            const auto wetMono = plateToneFilters[0][0].process(middle) * ducking;
            left[i] = dry[0] * spaceDryGain + wetMono * spaceWetGain;
        }
    }
    spacePhase = std::fmod(spacePhase, juce::MathConstants<double>::twoPi);
}

void AnchorDSP::processImager(juce::AudioBuffer<float>& buffer,const juce::AudioProcessorValueTreeState& state)
{
    if(buffer.getNumChannels()<2){buffer.applyGain(gainFromDb(value(state,"output_gain")));return;}
    const auto samples=buffer.getNumSamples();
    const auto scratch=[this](int c,size_t slot){return spectraBuffer.data()+(static_cast<size_t>(c)*(spectraBands+2)+slot)*spectraStride;};
    for(int c=0;c<2;++c)juce::FloatVectorOperations::copy(scratch(c,spectraBands),buffer.getReadPointer(c),samples);
    double cross=0.0,leftEnergy=0.0,rightEnergy=0.0;
    for(int i=0;i<samples;++i){const auto l=buffer.getSample(0,i),r=buffer.getSample(1,i);cross+=l*r;leftEnergy+=l*l;rightEnergy+=r*r;}
    const auto correlation=static_cast<float>(cross/std::sqrt(juce::jmax(1.0e-12,leftEnergy*rightEnergy)));
    std::array<float,4>boundaries{};
    float previous=40;
    for(int x=0;x<4;++x){const auto maximum=static_cast<float>(sampleRate*.44);const auto lower=juce::jmin(maximum,previous*1.2f);const auto f=juce::jlimit(lower,maximum,value(state,"xover."+juce::String(x+1).paddedLeft('0',2)+".frequency",1000));boundaries[static_cast<size_t>(x)]=f;previous=f;for(int c=0;c<2;++c){const auto ss=spectraBands+static_cast<size_t>(x&1),ds=spectraBands+static_cast<size_t>((x+1)&1);const auto*src=scratch(c,ss);auto*lo=scratch(c,static_cast<size_t>(x));auto*hi=scratch(c,ds);auto&lp=spectraLowPass[static_cast<size_t>(c)][static_cast<size_t>(x)];auto&hp=spectraHighPass[static_cast<size_t>(c)][static_cast<size_t>(x)];for(auto&q:lp)q.setLowPass(sampleRate,f);for(auto&q:hp)q.setHighPass(sampleRate,f);for(int i=0;i<samples;++i){auto l=src[i],h=src[i];for(auto&q:lp)l=q.process(l);for(auto&q:hp)h=q.process(h);lo[i]=l;hi[i]=h;}}}
    for(int c=0;c<2;++c)juce::FloatVectorOperations::copy(scratch(c,4),scratch(c,spectraBands),samples);
    const auto focus=value(state,"focus",50)*.02f;
    const auto bassMono=value(state,"bass_mono",120);
    const auto safe=value(state,"safe_width",1)>.5f;
    const auto alarm=value(state,"correlation_alarm");
    for(int b=0;b<5;++b){auto*l=scratch(0,static_cast<size_t>(b));auto*r=scratch(1,static_cast<size_t>(b));const auto requested=value(state,"band."+juce::String(b+1).paddedLeft('0',2)+".width",100)*.01f*value(state,"global_width",100)*.01f;auto width=1.0f+(requested-1.0f)*focus;if(b<4&&boundaries[static_cast<size_t>(b)]<=bassMono*1.01f)width=0.0f;if(safe)width=juce::jmin(width,correlation<alarm?1.0f:2.0f);for(int i=0;i<samples;++i){const auto m=(l[i]+r[i])*.5f,s=(l[i]-r[i])*.5f*width;l[i]=m+s;r[i]=m-s;}}
    const auto balance=value(state,"ms_balance")*.01f,angle=value(state,"rotation")*juce::MathConstants<float>::pi/180.0f;auto*left=buffer.getWritePointer(0);auto*right=buffer.getWritePointer(1);for(int i=0;i<samples;++i){float l=0,r=0;for(int b=0;b<5;++b){l+=scratch(0,static_cast<size_t>(b))[i];r+=scratch(1,static_cast<size_t>(b))[i];}auto m=(l+r)*.5f*(1-balance*.5f),s=(l-r)*.5f*(1+balance*.5f);l=m+s;r=m-s;const auto rl=l*std::cos(angle)-r*std::sin(angle),rr=l*std::sin(angle)+r*std::cos(angle);left[i]=value(state,"mono_check")>.5f?(rl+rr)*.5f:rl;right[i]=value(state,"mono_check")>.5f?left[i]:rr;}buffer.applyGain(gainFromDb(value(state,"output_gain")));
}

void AnchorDSP::processGeneric(juce::AudioBuffer<float>& buffer, const juce::AudioProcessorValueTreeState& state)
{
    const auto input = value(state, "input_gain", value(state, "input_trim"));
    const auto output = value(state, "output_gain", value(state, "output_trim"));
    applyInputAndOutput(buffer, input, output);
}

void AnchorDSP::process(juce::AudioBuffer<float>& buffer,
                        const juce::AudioProcessorValueTreeState& state,
                        const juce::String& pluginId)
{
    juce::ScopedNoDenormals guard;
    if (pluginId == "D01") processPrism(buffer, state);
    else if (pluginId == "D02") processFlux(buffer, state);
    else if (pluginId == "D03") processSpectra(buffer, state);
    else if (pluginId == "D04") processLimiter(buffer, state);
    else if (pluginId == "D05") processDeesser(buffer, state);
    else if (pluginId == "D06") processResonance(buffer, state);
    else if (pluginId == "D07") processFrequencyShaper(buffer, state);
    else if (pluginId == "D08") processOrbit(buffer, state);
    else if (pluginId == "D09") processSpaceReverb(buffer, state);
    else if (pluginId == "D10") processImager(buffer, state);
    else if (pluginId == "A01") processHeritage(buffer, state);
    else if (pluginId == "A02") processIron(buffer, state);
    else if (pluginId == "A03") processConsole(buffer, state);
    else if (pluginId == "A04") processTape(buffer, state);
    else if (pluginId == "A05") processValve(buffer, state);
    else if (pluginId == "A06" || pluginId == "A07" || pluginId == "A08")
        processAnalogCompressor(buffer, state, pluginId);
    else if (pluginId == "A09") processPassiveEq(buffer, state);
    else if (pluginId == "A10") processPlate(buffer, state);
    else processGeneric(buffer, state);
}
}
