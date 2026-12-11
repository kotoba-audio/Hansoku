// Offline render: runs a WAV file through the plugin at a fixed 120 bpm (no host).
// usage: HansokuRender in.wav out.wav [mode 0-2] [loop 0-7] [band 0-3] [fade 0-7]
#include "plugin/PluginProcessor.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cstdio>

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        std::printf("usage: HansokuRender in.wav out.wav [mode] [loop] [band] [fade] [smooth]\n");
        return 1;
    }
    juce::ScopedJuceInitialiser_GUI gui;
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(
        formats.createReaderFor(juce::File::getCurrentWorkingDirectory().getChildFile(argv[1])));
    if (reader == nullptr)
        return std::printf("cannot read %s\n", argv[1]), 1;

    kotoba::hansoku::HansokuProcessor plugin;
    auto setChoice = [&](const char* id, int i)
    {
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(plugin.getState().getParameter(id)))
            *p = i;
    };
    if (argc > 3) setChoice(kotoba::hansoku::id::mode, std::atoi(argv[3]));
    if (argc > 4) setChoice(kotoba::hansoku::id::loop, std::atoi(argv[4]));
    if (argc > 5) setChoice(kotoba::hansoku::id::band, std::atoi(argv[5]));
    if (argc > 6) setChoice(kotoba::hansoku::id::fade, std::atoi(argv[6]));
    if (argc > 7) setChoice(kotoba::hansoku::id::smoothMode, std::atoi(argv[7]));

    const auto sr = reader->sampleRate;
    plugin.setPlayConfigDetails(2, 2, sr, 512);
    plugin.prepareToPlay(sr, 512);

    juce::AudioBuffer<float> in(2, static_cast<int>(reader->lengthInSamples));
    reader->read(&in, 0, in.getNumSamples(), 0, true, true);
    if (reader->numChannels == 1)
        in.copyFrom(1, 0, in, 0, 0, in.getNumSamples());

    juce::MidiBuffer midi;
    for (int pos = 0; pos < in.getNumSamples(); pos += 512)
    {
        const int n = std::min(512, in.getNumSamples() - pos);
        juce::AudioBuffer<float> block(in.getArrayOfWritePointers(), 2, pos, n);
        plugin.processBlock(block, midi);
    }

    juce::File out(juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]));
    out.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(new juce::FileOutputStream(out), sr, 2, 16, {}, 0));
    if (writer == nullptr)
        return std::printf("cannot write %s\n", argv[2]), 1;
    writer->writeFromAudioSampleBuffer(in, 0, in.getNumSamples());
    return 0;
}
