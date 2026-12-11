#include "plugin/PluginProcessor.h"
#include "plugin/PluginEditor.h"

namespace kotoba::hansoku
{
HansokuProcessor::HansokuProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", createLayout())
{
}

bool HansokuProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() &&
           l.getMainInputChannelSet() == juce::AudioChannelSet::stereo();
}

void HansokuProcessor::prepareToPlay(double sr, int)
{
    sampleRate = sr;
    for (auto& c : channels)
        c.prepare(32.0 * 60.0 / kMinBpm * sr);
    setLatencySamples(dsp::kLatency);
    reset();
}

void HansokuProcessor::reset()
{
    for (auto& c : channels)
        c.reset();
    for (auto& s : splits)
        s.reset();
    for (auto& d : restDelay)
        d.reset();
    freeBeats = 0.0;
    powerGain = param(id::power) >= 0.5f ? 1.0f : 0.0f;
    lastLow = lastHigh = -1.0f;
}

void HansokuProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2)
        return;

    // Host tempo and position (free-running at 120 bpm when the host gives none).
    double bpm = kDefaultBpm, ppq = freeBeats;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            bpm = std::max(pos->getBpm().orFallback(kDefaultBpm), kMinBpm);
            if (pos->getIsPlaying() && pos->getPpqPosition().hasValue())
                ppq = *pos->getPpqPosition();
        }
    const double spb = sampleRate * 60.0 / bpm; // samples per beat
    freeBeats = ppq + numSamples / spb;

    const auto modeIdx = juce::jlimit(0, 2, juce::roundToInt(param(id::mode)));
    const auto loopIdx = juce::jlimit(0, 7, juce::roundToInt(param(id::loop)));
    const auto fadeIdx = juce::jlimit(0, 7, juce::roundToInt(param(id::fade)));
    const auto band = juce::jlimit(0, 3, juce::roundToInt(param(id::band)));
    const double ratio = kModeRatio[modeIdx];
    const double loopBeats = kLoopBeats[loopIdx];
    const double loopSamples = loopBeats * spb;
    const float mix = param(id::mix);
    const auto smoothMode = static_cast<dsp::Smooth>(juce::jlimit(0, 3, juce::roundToInt(param(id::smoothMode))));
    const bool solo = param(id::solo) >= 0.5f && band != bandFull;
    const int xfade = juce::roundToInt(param(id::smooth) * 0.001 * sampleRate);

    const float low = param(id::lowFreq), high = std::max(param(id::highFreq), low * 1.5f);
    if (! juce::exactlyEqual(low, lastLow) || ! juce::exactlyEqual(high, lastHigh))
    {
        for (auto& s : splits)
            s.set(sampleRate, low, high);
        lastLow = low;
        lastHigh = high;
    }

    // Power fade: linear ramp whose full length is the Fade setting (5 ms minimum to avoid clicks).
    const float target = param(id::power) >= 0.5f ? 1.0f : 0.0f;
    const double fadeSamples = std::max(kFadeBars[fadeIdx] * 4.0 * spb, 0.005 * sampleRate);
    const float step = static_cast<float>(1.0 / fadeSamples);

    double cyclePos = std::fmod(ppq, loopBeats) * spb;
    auto* ch0 = buffer.getWritePointer(0);
    auto* ch1 = buffer.getWritePointer(1);
    float* data[2] = {ch0, ch1};

    for (int i = 0; i < numSamples; ++i)
    {
        if (powerGain < target)
            powerGain = std::min(target, powerGain + step);
        else if (powerGain > target)
            powerGain = std::max(target, powerGain - step);
        const float m = mix * powerGain;

        for (int c = 0; c < 2; ++c)
        {
            const float x = data[c][i];
            float lo = 0, mi = 0, hi = 0, slowIn = x, rest = 0;
            if (band != bandFull)
            {
                splits[c].process(x, lo, mi, hi);
                slowIn = band == bandLow ? lo : band == bandMid ? mi : hi;
                rest = lo + mi + hi - slowIn;
            }
            const auto o = channels[c].process(slowIn, cyclePos, ratio, xfade, smoothMode);
            const float slowed = o.dry + (o.wet - o.dry) * m;
            // `rest` is not delayed by the ring buffer: compensate its kLatency samples.
            data[c][i] = solo ? slowed : restDelay[c].push(rest) + slowed;
        }

        cyclePos += 1.0;
        if (cyclePos >= loopSamples)
            cyclePos -= loopSamples;
    }
}

juce::AudioProcessorEditor* HansokuProcessor::createEditor()
{
    return new HansokuEditor(*this);
}

void HansokuProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary(*xml, dest);
}

void HansokuProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
}
} // namespace kotoba::hansoku

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new kotoba::hansoku::HansokuProcessor();
}
