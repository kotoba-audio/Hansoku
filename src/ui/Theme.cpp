#include "ui/Theme.h"

#include <HansokuData.h>

namespace kotoba::hansoku::ui::theme
{
namespace
{
juce::Typeface::Ptr loadEmbedded(const char* originalName)
{
    for (int i = 0; i < HansokuData::namedResourceListSize; ++i)
        if (juce::String(HansokuData::originalFilenames[i]) == originalName)
        {
            int size = 0;
            if (const char* data = HansokuData::getNamedResource(HansokuData::namedResourceList[i], size))
                return juce::Typeface::createSystemTypefaceFor(data, static_cast<size_t>(size));
        }
    return nullptr;
}

juce::Typeface::Ptr typeface(Face face)
{
    static const juce::Typeface::Ptr light = loadEmbedded("Outfit-300.ttf");
    static const juce::Typeface::Ptr medium = loadEmbedded("Outfit-500.ttf");
    static const juce::Typeface::Ptr bold = loadEmbedded("Outfit-700.ttf");
    static const juce::Typeface::Ptr ghost = loadEmbedded("NotoSansJP-Black-Hansoku.ttf");
    switch (face)
    {
    case Face::Light:
        return light;
    case Face::Bold:
        return bold;
    case Face::Ghost:
        return ghost;
    case Face::Medium:
        return medium;
    }
}
} // namespace

juce::Font font(Face face, float height)
{
    if (auto tf = typeface(face))
        return juce::Font(juce::FontOptions(tf).withHeight(height));
    return juce::Font(juce::FontOptions(height)); // fallback: system sans
}
} // namespace kotoba::hansoku::ui::theme
