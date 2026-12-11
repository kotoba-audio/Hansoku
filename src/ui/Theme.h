#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/** Design tokens of the Kotoba Audio website (theme.json / kotoba.css): pure black,
    white on frosted glass, Outfit for text, a giant outlined kanji ghost behind the content.
    Coordinates are logical pixels of the design canvas; the editor scales everything with one transform. */
namespace kotoba::hansoku::ui::theme
{
namespace colour
{
inline const juce::Colour black{0xff000000};
inline const juce::Colour ink{0xff141414};   ///< solid fallback of the glass (tooltips, menus)
inline const juce::Colour line{0xff4d4d4d};
inline const juce::Colour muted{0xffd4d4d4}; ///< captions
inline const juce::Colour white{0xffffffff};

inline const juce::Colour glass = white.withAlpha(0.07f);       ///< card fill
inline const juce::Colour glassBorder = white.withAlpha(0.28f); ///< card and pill outline
inline const juce::Colour glassSheen = white.withAlpha(0.22f);  ///< 1 px highlight on the top edge
inline const juce::Colour ghost = white.withAlpha(0.28f);       ///< outlined kanji
} // namespace colour

inline constexpr int kDesignWidth = 760;
inline constexpr int kDesignHeight = 420;
inline constexpr float kMinScale = 0.75f, kMaxScale = 2.0f;
inline constexpr float kCardRadius = 24.0f;

enum class Face
{
    Light,  ///< Outfit 300: wordmark
    Medium, ///< Outfit 500: labels, values, buttons
    Bold,   ///< Outfit 700
    Ghost   ///< Noto Sans JP Black, subset to the two kanji of the name
};

/** Fonts are embedded (SIL OFL) so the UI looks identical on every OS. */
juce::Font font(Face face, float height);
} // namespace kotoba::hansoku::ui::theme
