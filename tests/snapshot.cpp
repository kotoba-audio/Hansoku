#include "plugin/PluginEditor.h"

#include <cstdio>

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        std::printf("usage: HansokuSnapshot out.png [scale]\n");
        return 1;
    }
    juce::ScopedJuceInitialiser_GUI gui;
    kotoba::hansoku::HansokuProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
    const float scale = argc > 2 ? static_cast<float>(std::atof(argv[2])) : 2.0f;
    const auto image = editor->createComponentSnapshot(editor->getLocalBounds(), true, scale);
    juce::File out(juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]));
    out.deleteFile();
    juce::FileOutputStream stream(out);
    juce::PNGImageFormat().writeImageToStream(image, stream);
    return 0;
}
