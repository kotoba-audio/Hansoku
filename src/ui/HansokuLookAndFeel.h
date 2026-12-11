#pragma once

#include "ui/Theme.h"

namespace kotoba::hansoku::ui
{
/** Pill buttons and tooltips in the Kotoba style. Knobs and segmented selectors paint themselves (Controls.h). */
class HansokuLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    HansokuLookAndFeel();

    /** Toggled = solid white pill with black text (like the website's highlighted nav item);
        off = white outline. Same focus ring as the website: 3 px white, 4 px offset. */
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted,
                              bool down) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;

    /** Draws a focus ring around a rounded shape (shared with the custom controls). */
    static void drawFocusRing(juce::Graphics&, juce::Rectangle<float> bounds, float corner);
};
} // namespace kotoba::hansoku::ui
