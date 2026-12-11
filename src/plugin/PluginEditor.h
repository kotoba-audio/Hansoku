#pragma once

#include "plugin/PluginProcessor.h"
#include "ui/Controls.h"
#include "ui/HansokuLookAndFeel.h"

namespace kotoba::hansoku
{
/** The editor: everything is laid out on a fixed design canvas (theme::kDesignWidth x kDesignHeight)
    and scaled with one transform, so the window resizes from 75 % to 200 % at a fixed aspect ratio.
    Website look: black, a giant outlined kanji ghost, one frosted-glass card holding the controls. */
class HansokuEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HansokuEditor(HansokuProcessor&);
    ~HansokuEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

    /** Design canvas, for the snapshot tool. */
    juce::Component& getCanvas() noexcept { return canvas; }

private:
    void timerCallback() override;

    struct Canvas final : juce::Component
    {
        Canvas();
        void paint(juce::Graphics&) override;
        juce::Path ghost;
        juce::Image sharp, soft; ///< backdrop (black + kanji) and its blurred copy, shown through the glass
    };

    ui::HansokuLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltips{this, 600};

    Canvas canvas;
    juce::TextButton power{"Power"}, solo{"Solo"};
    juce::AudioProcessorValueTreeState::ButtonAttachment powerAttachment, soloAttachment;
    ui::Segmented mode, loop, fade, band, smoothMode;
    ui::Knob lowKnob{"Low"}, highKnob{"High"}, mixKnob{"Mix"}, smoothKnob{"Smooth"};
    juce::AudioProcessorValueTreeState::SliderAttachment lowAttachment, highAttachment, mixAttachment,
        smoothAttachment;
    bool lastBandOn = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HansokuEditor)
};
} // namespace kotoba::hansoku
