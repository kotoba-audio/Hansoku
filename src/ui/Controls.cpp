#include "ui/Controls.h"
#include "ui/HansokuLookAndFeel.h"

namespace kotoba::hansoku::ui
{
using namespace theme;

void drawCaption(juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                 juce::Justification just, float alpha)
{
    g.setColour(colour::muted.withMultipliedAlpha(alpha));
    g.setFont(font(Face::Medium, 11.0f).withExtraKerningFactor(0.18f));
    g.drawText(text.toUpperCase(), area, just, false);
}

// ---------------------------------------------------------------------------------------------
Knob::Knob(const juce::String& c) : caption(c)
{
    setSliderStyle(juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    setRotaryParameters(-0.75f * juce::MathConstants<float>::pi, 0.75f * juce::MathConstants<float>::pi, true);
    setMouseDragSensitivity(240);
    setWantsKeyboardFocus(true);
    setTitle(c);
}

void Knob::paint(juce::Graphics& g)
{
    constexpr float labelH = 14.0f, valueH = 18.0f;
    const float alpha = isEnabled() ? 1.0f : 0.35f;
    auto b = getLocalBounds().toFloat();
    auto text = b.removeFromBottom(labelH + valueH);
    const float d = juce::jmin(b.getWidth(), b.getHeight()) - 10.0f;
    const auto c = b.getCentre();
    const float r = d * 0.5f;

    const float start = -0.75f * juce::MathConstants<float>::pi, end = -start;
    const float angle = start + static_cast<float>(valueToProportionOfLength(getValue())) * (end - start);
    const bool lit = isMouseOverOrDragging() || hasKeyboardFocus(true);

    // Disc: frosted glass, thin outline.
    g.setColour(colour::glass.withMultipliedAlpha(alpha));
    g.fillEllipse(c.x - r, c.y - r, d, d);
    g.setColour(colour::glassBorder.withMultipliedAlpha(alpha));
    g.drawEllipse(c.x - r, c.y - r, d, d, 1.0f);

    // Track and value arc just inside the outline.
    const float ar = r - 7.0f;
    juce::Path track, value;
    track.addCentredArc(c.x, c.y, ar, ar, 0.0f, start, end, true);
    value.addCentredArc(c.x, c.y, ar, ar, 0.0f, start, angle, true);
    const juce::PathStrokeType stroke(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour(colour::white.withAlpha(0.14f * alpha));
    g.strokePath(track, stroke);
    g.setColour((lit ? colour::white : colour::muted).withMultipliedAlpha(alpha));
    g.strokePath(value, stroke);

    // Pointer.
    const auto dir = juce::Point<float>(std::sin(angle), -std::cos(angle));
    g.setColour(colour::white.withMultipliedAlpha(alpha));
    g.drawLine({c + dir * (ar * 0.25f), c + dir * (ar * 0.62f)}, 2.0f);

    if (hasKeyboardFocus(true))
        HansokuLookAndFeel::drawFocusRing(g, {c.x - r, c.y - r, d, d}, r);

    drawCaption(g, caption, text.removeFromTop(labelH), juce::Justification::centred, alpha);
    g.setColour(colour::white.withMultipliedAlpha(alpha));
    g.setFont(font(Face::Medium, 13.0f));
    g.drawText(getTextFromValue(getValue()), text, juce::Justification::centred, false);
}

// ---------------------------------------------------------------------------------------------
Segmented::Segmented(juce::AudioParameterChoice& p, const juce::String& title)
    : attachment(p, [this](float v) { index = juce::roundToInt(v); repaint(); }), choices(p.choices)
{
    setTitle(title);
    setWantsKeyboardFocus(true);
    attachment.sendInitialUpdate();
}

int Segmented::segmentAt(int x) const
{
    return juce::jlimit(0, choices.size() - 1, x * choices.size() / juce::jmax(1, getWidth()));
}

void Segmented::setHover(int i)
{
    if (i != hover)
    {
        hover = i;
        repaint();
    }
}

void Segmented::select(int i)
{
    i = juce::jlimit(0, choices.size() - 1, i);
    if (i != index)
        attachment.setValueAsCompleteGesture(static_cast<float>(i));
}

void Segmented::mouseDown(const juce::MouseEvent& e)
{
    select(segmentAt(e.x));
}

void Segmented::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    wheelAccumulator += (std::abs(w.deltaY) > std::abs(w.deltaX) ? w.deltaY : -w.deltaX) * (w.isReversed ? -1.0f : 1.0f);
    const int steps = static_cast<int>(wheelAccumulator * 4.0f);
    if (steps != 0)
    {
        wheelAccumulator = 0.0f;
        select(index + (steps > 0 ? 1 : -1));
    }
}

bool Segmented::keyPressed(const juce::KeyPress& k)
{
    if (k == juce::KeyPress::leftKey || k == juce::KeyPress::downKey)
        return select(index - 1), true;
    if (k == juce::KeyPress::rightKey || k == juce::KeyPress::upKey)
        return select(index + 1), true;
    return false;
}

void Segmented::paint(juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced(1.0f);
    const float corner = r.getHeight() * 0.5f;
    const float alpha = isEnabled() ? 1.0f : 0.35f;

    g.setColour(colour::glass.withMultipliedAlpha(alpha));
    g.fillRoundedRectangle(r, corner);
    g.setColour(colour::glassBorder.withMultipliedAlpha(alpha));
    g.drawRoundedRectangle(r, corner, 1.0f);

    const float w = r.getWidth() / static_cast<float>(choices.size());
    for (int i = 0; i < choices.size(); ++i)
    {
        const auto cell = juce::Rectangle<float>(r.getX() + w * static_cast<float>(i), r.getY(), w, r.getHeight());
        const bool on = i == index;
        if (on)
        {
            g.setColour(colour::white.withMultipliedAlpha(alpha));
            g.fillRoundedRectangle(cell.reduced(3.0f), corner - 3.0f);
        }
        else if (i == hover)
        {
            g.setColour(colour::white.withAlpha(0.14f * alpha));
            g.fillRoundedRectangle(cell.reduced(3.0f), corner - 3.0f);
        }
        g.setColour((on ? colour::black : colour::white).withMultipliedAlpha(alpha));
        g.setFont(font(Face::Medium, 14.0f));
        g.drawText(choices[i], cell, juce::Justification::centred, false);
    }
    if (hasKeyboardFocus(true))
        HansokuLookAndFeel::drawFocusRing(g, r, corner);
}
} // namespace kotoba::hansoku::ui
