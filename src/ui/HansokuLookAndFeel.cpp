#include "ui/HansokuLookAndFeel.h"

namespace kotoba::hansoku::ui
{
using namespace theme;

HansokuLookAndFeel::HansokuLookAndFeel()
{
    setColour(juce::TooltipWindow::backgroundColourId, colour::ink);
    setColour(juce::TooltipWindow::textColourId, colour::white);
    setColour(juce::TooltipWindow::outlineColourId, colour::glassBorder);
}

void HansokuLookAndFeel::drawFocusRing(juce::Graphics& g, juce::Rectangle<float> bounds, float corner)
{
    g.setColour(colour::white);
    g.drawRoundedRectangle(bounds.expanded(4.0f), corner + 4.0f, 3.0f);
}

void HansokuLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                              bool highlighted, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced(1.0f);
    const float corner = r.getHeight() * 0.5f;
    const bool on = b.getToggleState();
    const float alpha = b.isEnabled() ? 1.0f : 0.35f;

    if (on)
    {
        g.setColour((down ? juce::Colour(0xffd9d9d9) : highlighted ? colour::muted : colour::white).withMultipliedAlpha(alpha));
        g.fillRoundedRectangle(r, corner);
    }
    else
    {
        g.setColour(colour::white.withAlpha(down ? 0.24f : highlighted ? 0.16f : 0.0f).withMultipliedAlpha(alpha));
        g.fillRoundedRectangle(r, corner);
        g.setColour(colour::white.withAlpha(0.5f * alpha));
        g.drawRoundedRectangle(r, corner, 1.0f);
    }
    if (b.hasKeyboardFocus(true))
        drawFocusRing(g, r, corner);
}

void HansokuLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont(font(Face::Medium, juce::jmin(15.0f, static_cast<float>(b.getHeight()) * 0.42f)));
    g.setColour((b.getToggleState() ? colour::black : colour::white).withMultipliedAlpha(b.isEnabled() ? 1.0f : 0.35f));
    g.drawText(b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, false);
}
} // namespace kotoba::hansoku::ui
