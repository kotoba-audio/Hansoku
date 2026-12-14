#include "plugin/PluginEditor.h"

namespace kotoba::hansoku
{
using namespace ui;
using namespace ui::theme;

namespace
{
constexpr int kW = kDesignWidth, kH = kDesignHeight;
const juce::Rectangle<float> kCard{16.0f, 92.0f, 728.0f, 304.0f};

juce::AudioParameterChoice& choice(HansokuProcessor& p, const char* paramId)
{
    auto* c = dynamic_cast<juce::AudioParameterChoice*>(p.getState().getParameter(paramId));
    jassert(c != nullptr);
    return *c;
}
} // namespace

HansokuEditor::Canvas::Canvas()
{
    // The two kanji of the name, outlined, scaled to the canvas (computed once).
    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText(font(Face::Ghost, 300.0f), juce::CharPointer_UTF8("\xe5\x8d\x8a\xe9\x80\x9f"), 0.0f, 0.0f); // 半速
    glyphs.createPath(ghost);
    const auto b = ghost.getBounds();
    if (!b.isEmpty())
        ghost.applyTransform(
            juce::AffineTransform::translation(-b.getCentreX(), -b.getCentreY()).translated(kW * 0.5f, 112.0f));
}

void HansokuEditor::Canvas::paint(juce::Graphics& g)
{
    // Backdrop rendered once at 2x; the card shows a blurred copy of it, like the website's backdrop-filter.
    if (sharp.isNull())
    {
        sharp = juce::Image(juce::Image::ARGB, kW * 2, kH * 2, true);
        {
            // Closed before the copy: Direct2D images are only complete once their context is gone.
            juce::Graphics bg(sharp);
            bg.addTransform(juce::AffineTransform::scale(2.0f));
            bg.fillAll(colour::black);
            bg.setColour(colour::ghost);
            bg.strokePath(ghost, juce::PathStrokeType(2.0f));
        }
        soft = sharp.createCopy();
        soft.getPixelData()->applyGaussianBlurEffect(24.0f);
    }
    juce::Path cardShape;
    cardShape.addRoundedRectangle(kCard, kCardRadius);
    {
        juce::Graphics::ScopedSaveState s(g);
        g.excludeClipRegion(kCard.toNearestInt().reduced(static_cast<int>(kCardRadius * 0.3f)));
        g.drawImage(sharp, 0, 0, kW, kH, 0, 0, sharp.getWidth(), sharp.getHeight());
    }
    {
        juce::Graphics::ScopedSaveState s(g);
        g.reduceClipRegion(cardShape);
        g.drawImage(soft, 0, 0, kW, kH, 0, 0, soft.getWidth(), soft.getHeight());
    }

    // Wordmark: lowercase, light, like the site's headings.
    g.setColour(colour::white);
    g.setFont(font(Face::Light, 42.0f).withExtraKerningFactor(-0.02f));
    g.drawText("hansoku", juce::Rectangle<float>(30.0f, 14.0f, 300.0f, 50.0f), juce::Justification::centredLeft, false);
    drawCaption(g, "Kotoba Audio", {32.0f, 62.0f, 300.0f, 16.0f}, juce::Justification::centredLeft);

    // Frosted glass card: translucent white, 1 px border, brighter top edge.
    juce::Path card;
    card.addRoundedRectangle(kCard, kCardRadius);
    g.setGradientFill(juce::ColourGradient(colour::white.withAlpha(0.10f), 0.0f, kCard.getY(),
                                           colour::white.withAlpha(0.05f), 0.0f, kCard.getBottom(), false));
    g.fillPath(card);
    g.setColour(colour::glassBorder);
    g.strokePath(card, juce::PathStrokeType(1.0f));
    g.setColour(colour::glassSheen);
    g.drawLine(kCard.getX() + kCardRadius, kCard.getY() + 1.5f, kCard.getRight() - kCardRadius, kCard.getY() + 1.5f, 1.0f);

    drawCaption(g, "Mode", {40.0f, 108.0f, 200.0f, 14.0f}, juce::Justification::centredLeft);
    drawCaption(g, "Band", {264.0f, 108.0f, 100.0f, 14.0f}, juce::Justification::centredLeft);
    drawCaption(g, "Loop length", {40.0f, 178.0f, 200.0f, 14.0f}, juce::Justification::centredLeft);
    drawCaption(g, "Fade in / out (bars)", {40.0f, 248.0f, 300.0f, 14.0f}, juce::Justification::centredLeft);
    drawCaption(g, "Smooth mode", {40.0f, 318.0f, 300.0f, 14.0f}, juce::Justification::centredLeft);
}

HansokuEditor::HansokuEditor(HansokuProcessor& p)
    : AudioProcessorEditor(p),
      powerAttachment(p.getState(), id::power, power),
      soloAttachment(p.getState(), id::solo, solo),
      mode(choice(p, id::mode), "Mode"),
      loop(choice(p, id::loop), "Loop length"),
      fade(choice(p, id::fade), "Fade"),
      band(choice(p, id::band), "Band"),
      smoothMode(choice(p, id::smoothMode), "Smooth mode"),
      lowAttachment(p.getState(), id::lowFreq, lowKnob),
      highAttachment(p.getState(), id::highFreq, highKnob),
      mixAttachment(p.getState(), id::mix, mixKnob),
      smoothAttachment(p.getState(), id::smooth, smoothKnob)
{
    setLookAndFeel(&lookAndFeel);
    setTitle("Hansoku");
    addAndMakeVisible(canvas);
    canvas.setSize(kW, kH);
    canvas.setOpaque(true);

    for (auto* b : {&power, &solo})
    {
        b->setClickingTogglesState(true);
        canvas.addAndMakeVisible(*b);
    }
    power.setTooltip("Half-speed on / off (automatable)");
    solo.setTooltip("Hear only the slowed band");

    mode.setTooltip("Playback speed: 2x classic half-speed, 1.5x fifth and triplets, 4x quad-time");
    loop.setTooltip("Length of the slowed loop, locked to the host tempo");
    fade.setTooltip("Length of the fade when switching Power, in bars");
    band.setTooltip("Slow the whole signal or only the lows, mids or highs");
    lowKnob.setTooltip("Crossover between low and mid");
    highKnob.setTooltip("Crossover between mid and high");
    mixKnob.setTooltip("Blend between the original and the slowed audio");
    smoothKnob.setTooltip("Base length of the crossfade at each loop restart (each Smooth mode scales it)");
    smoothMode.setTooltip("Percussive: sharp attacks. Sustain: smooth notes. FX: reverse swish. Swell: slow fade-in");
    for (auto* c : std::initializer_list<juce::Component*>{&mode, &loop, &fade, &band, &smoothMode, &lowKnob, &highKnob, &mixKnob, &smoothKnob})
        canvas.addAndMakeVisible(*c);

    // Layout, in design canvas coordinates.
    power.setBounds(kW - 16 - 140, 22, 140, 44);
    mode.setBounds(40, 128, 204, 38);
    band.setBounds(264, 128, 206, 38);
    solo.setBounds(420, 104, 50, 22);
    loop.setBounds(40, 198, 430, 38);
    fade.setBounds(40, 268, 430, 38);
    smoothMode.setBounds(40, 338, 430, 38);
    const int kx = 508, kw = 108, kh = 128;
    lowKnob.setBounds(kx, 108, kw, kh);
    highKnob.setBounds(kx + kw, 108, kw, kh);
    mixKnob.setBounds(kx, 108 + kh + 4, kw, kh);
    smoothKnob.setBounds(kx + kw, 108 + kh + 4, kw, kh);

    timerCallback();
    setResizable(true, true);
    setResizeLimits(juce::roundToInt(kW * kMinScale), juce::roundToInt(kH * kMinScale), juce::roundToInt(kW * kMaxScale),
                    juce::roundToInt(kH * kMaxScale));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio(static_cast<double>(kW) / kH);
    setSize(kW, kH);
    startTimerHz(30);
}

HansokuEditor::~HansokuEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void HansokuEditor::timerCallback()
{
    // The crossovers only matter when a band is selected.
    const bool bandOn = band.getIndex() != bandFull;
    if (bandOn == lastBandOn)
        return;
    lastBandOn = bandOn;
    for (auto* c : std::initializer_list<juce::Component*>{&lowKnob, &highKnob, &solo})
        c->setEnabled(bandOn);
}

void HansokuEditor::paint(juce::Graphics& g)
{
    g.fillAll(colour::black);
}

void HansokuEditor::resized()
{
    // Some hosts ignore the fixed aspect ratio: fit both dimensions and centre.
    const float w = static_cast<float>(getWidth()), h = static_cast<float>(getHeight());
    const float scale = juce::jmin(w / kW, h / kH);
    canvas.setTransform(juce::AffineTransform::scale(scale).translated((w - kW * scale) * 0.5f, (h - kH * scale) * 0.5f));
}
} // namespace kotoba::hansoku
