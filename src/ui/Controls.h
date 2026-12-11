#pragma once

#include "ui/Theme.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace kotoba::hansoku::ui
{
/** Rotary knob: thin white ring, white value arc. Vertical drag, Shift = fine (JUCE slider),
    double-click resets, arrow keys step. The caption and the value are drawn under the dial. */
class Knob final : public juce::Slider
{
public:
    explicit Knob(const juce::String& caption);
    void paint(juce::Graphics&) override;
    void enablementChanged() override { repaint(); }

private:
    juce::String caption;
};

/** Pill-shaped segmented selector bound to a choice parameter: the chosen segment is a solid white pill.
    Click, mouse wheel, Left / Right arrows. */
class Segmented final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Segmented(juce::AudioParameterChoice& parameter, const juce::String& title);

    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent& e) override { setHover(segmentAt(e.x)); }
    void mouseExit(const juce::MouseEvent&) override { setHover(-1); }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed(const juce::KeyPress&) override;
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }

    int getIndex() const noexcept { return index; }

private:
    int segmentAt(int x) const;
    void setHover(int i);
    void select(int i);

    juce::ParameterAttachment attachment;
    juce::StringArray choices;
    int index = 0, hover = -1;
    float wheelAccumulator = 0.0f;
};

/** Tracked, uppercase caption (website "eyebrow" style). */
void drawCaption(juce::Graphics&, const juce::String& text, juce::Rectangle<float> area,
                 juce::Justification just, float alpha = 1.0f);
} // namespace kotoba::hansoku::ui
