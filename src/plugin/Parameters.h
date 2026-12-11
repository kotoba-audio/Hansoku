#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace kotoba::hansoku
{
namespace id
{
inline constexpr auto power = "power", mode = "mode", loop = "loop", fade = "fade", mix = "mix",
                      band = "band", lowFreq = "lowfreq", highFreq = "highfreq", solo = "solo",
                      smooth = "smooth", smoothMode = "smoothmode";
}

/** Playback speed per Mode choice: 2x (half speed), 1.5x, 4x. */
inline constexpr double kModeRatio[] = {1.0 / 2.0, 1.0 / 1.5, 1.0 / 4.0};
/** Loop length in beats (quarter notes): 1/16 note ... 8 bars of 4/4. */
inline constexpr double kLoopBeats[] = {0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0, 32.0};
/** Fade length in bars (0 = instant). */
inline constexpr double kFadeBars[] = {0.0, 0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0};

enum Band
{
    bandFull = 0,
    bandLow,
    bandMid,
    bandHigh
};

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    using F = AudioParameterFloat;
    using C = AudioParameterChoice;
    AudioProcessorValueTreeState::ParameterLayout l;

    l.add(std::make_unique<AudioParameterBool>(ParameterID{id::power, 1}, "Power", true));
    l.add(std::make_unique<C>(ParameterID{id::mode, 1}, "Mode", StringArray{"2x", "1.5x", "4x"}, 0));
    l.add(std::make_unique<C>(ParameterID{id::loop, 1}, "Loop length",
                              StringArray{"1/16", "1/8", "1/4", "1/2", "1 bar", "2 bars", "4 bars", "8 bars"}, 4));
    l.add(std::make_unique<C>(ParameterID{id::fade, 1}, "Fade (bars)",
                              StringArray{"Off", "1/4", "1/2", "1", "2", "4", "8", "16"}, 0));
    l.add(std::make_unique<F>(ParameterID{id::mix, 1}, "Mix", NormalisableRange<float>(0.0f, 1.0f), 1.0f,
                              AudioParameterFloatAttributes().withStringFromValueFunction(
                                  [](float v, int) { return String(roundToInt(v * 100.0f)) + " %"; })));
    l.add(std::make_unique<C>(ParameterID{id::band, 1}, "Band", StringArray{"Full", "Low", "Mid", "High"}, 0));

    auto hz = AudioParameterFloatAttributes().withStringFromValueFunction(
        [](float v, int) { return v >= 1000.0f ? String(v / 1000.0f, 1) + " kHz" : String(roundToInt(v)) + " Hz"; });
    l.add(std::make_unique<F>(ParameterID{id::lowFreq, 1}, "Low crossover",
                              NormalisableRange<float>(60.0f, 1000.0f, 0.0f, 0.4f), 200.0f, hz));
    l.add(std::make_unique<F>(ParameterID{id::highFreq, 1}, "High crossover",
                              NormalisableRange<float>(1000.0f, 12000.0f, 0.0f, 0.4f), 2500.0f, hz));
    l.add(std::make_unique<AudioParameterBool>(ParameterID{id::solo, 1}, "Band solo", false));
    l.add(std::make_unique<F>(ParameterID{id::smooth, 1}, "Smooth", NormalisableRange<float>(1.0f, 50.0f, 0.0f, 0.5f),
                              8.0f,
                              AudioParameterFloatAttributes().withStringFromValueFunction(
                                  [](float v, int) { return String(v, 1) + " ms"; })));
    l.add(std::make_unique<C>(ParameterID{id::smoothMode, 1}, "Smooth mode",
                              StringArray{"Percussive", "Sustain", "FX", "Swell"}, 0));
    return l;
}
} // namespace kotoba::hansoku
