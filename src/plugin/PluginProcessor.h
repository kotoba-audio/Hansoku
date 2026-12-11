#pragma once

#include "dsp/HalfSpeed.h"
#include "plugin/Parameters.h"

namespace kotoba::hansoku
{
/** Hansoku: half-speed effect locked to the host tempo. Stereo in, stereo out. */
class HansokuProcessor final : public juce::AudioProcessor
{
public:
    static constexpr double kDefaultBpm = 120.0; ///< used when the host gives no tempo
    static constexpr double kMinBpm = 40.0;      ///< sizes the buffer: 32 beats at this tempo

    HansokuProcessor();

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Hansoku"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState& getState() noexcept { return apvts; }

private:
    float param(const char* paramId) const noexcept { return apvts.getRawParameterValue(paramId)->load(); }

    juce::AudioProcessorValueTreeState apvts;
    dsp::Channel channels[2];
    dsp::BandSplit splits[2];
    dsp::LatencyDelay restDelay[2];
    double sampleRate = 44100.0;
    double freeBeats = 0.0; ///< beat position when the host is stopped or gives none
    float powerGain = 1.0f; ///< 0..1, ramped by the Fade parameter
    float lastLow = -1.0f, lastHigh = -1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HansokuProcessor)
};
} // namespace kotoba::hansoku
