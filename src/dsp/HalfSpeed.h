#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

/** Half-speed engine. Plain C++ (no JUCE) so it can be unit-tested on its own.

    Principle: the input is written into a ring buffer. Inside each loop cycle
    (aligned on the host beat grid) the read head starts on the live input and
    moves at `ratio` x the input speed, so it lags further behind the input as
    the cycle goes on (delay = cyclePos * (1 - ratio)). When the cycle restarts
    the delay snaps back to zero; the old head is faded out over a few ms. */
namespace kotoba::hansoku::dsp
{
/** Fixed latency (samples): lets the 4-point Hermite read see "future" samples at the start of a cycle. */
inline constexpr int kLatency = 2;

/** How the old and the new read head are blended when a loop cycle restarts.
    The Smooth knob sets the base fade length; each mode derives its own length and shape from it. */
enum class Smooth
{
    Percussive, ///< very short linear fade: attacks at the start of the loop stay sharp
    Sustain,    ///< linear fade of the full length: sustained notes do not dip at the join
    FX,         ///< long equal-power fade while the old head plays backwards (reverse swish)
    Swell       ///< the new loop eases in slowly (squared ramp) while the old one fades out
};

class Channel
{
public:
    struct Out
    {
        float dry, wet;
    };

    /** shortcut: loops longer than maxLoopSamples are clamped by the read delay, not rejected. */
    void prepare(double maxLoopSamples)
    {
        size_t size = 16;
        while (size < static_cast<size_t>(maxLoopSamples) + 16)
            size <<= 1;
        buf.assign(size, 0.0f);
        mask = static_cast<int64_t>(size) - 1;
        reset();
    }

    void reset()
    {
        std::fill(buf.begin(), buf.end(), 0.0f);
        n = 0;
        prevPos = 0.0;
        fadeLeft = fadeTotal = 0;
    }

    /** cyclePos: samples since the loop cycle started. ratio: playback speed (0.5 = half speed). */
    Out process(float in, double cyclePos, double ratio, int xfadeSamples, Smooth smooth = Smooth::Sustain)
    {
        buf[static_cast<size_t>(n & mask)] = in;

        if (cyclePos + 0.5 < prevPos && xfadeSamples > 0) // cycle restarted (or transport jumped)
        {
            fadeTotal = fadeLeft = fadeLength(xfadeSamples, smooth);
            fadeMode = smooth;
            oldPos = prevPos + 1.0;
        }

        float wet = read(cyclePos * (1.0 - ratio));
        if (fadeLeft > 0)
        {
            const float g = static_cast<float>(fadeTotal - fadeLeft) / static_cast<float>(fadeTotal);
            const float old = read(oldPos * (1.0 - ratio));
            float gainOld, gainNew;
            fadeGains(fadeMode, g, gainOld, gainNew);
            wet = old * gainOld + wet * gainNew;
            oldPos += fadeMode == Smooth::FX ? 3.0 : 1.0; // 3: the old head runs backwards at half speed

            --fadeLeft;
        }

        const float dry = buf[static_cast<size_t>((n - kLatency) & mask)];
        prevPos = cyclePos;
        ++n;
        return {dry, wet};
    }

private:
    static int fadeLength(int base, Smooth s)
    {
        switch (s)
        {
        case Smooth::Percussive:
            return std::max(8, base / 8);
        case Smooth::FX:
            return base * 4;
        case Smooth::Swell:
            return base * 8;
        case Smooth::Sustain:
            break;
        }
        return base;
    }

    /** g runs 0 -> 1 over the fade. */
    static void fadeGains(Smooth s, float g, float& gainOld, float& gainNew)
    {
        switch (s)
        {
        case Smooth::FX:
            gainOld = std::cos(g * 1.5707963f);
            gainNew = std::sin(g * 1.5707963f);
            return;
        case Smooth::Swell:
            gainOld = 1.0f - g;
            gainNew = g * g;
            return;
        case Smooth::Percussive:
        case Smooth::Sustain:
            break;
        }
        gainOld = 1.0f - g;
        gainNew = g;
    }

    float at(int64_t i) const { return buf[static_cast<size_t>(i & mask)]; }

    float read(double delay) const
    {
        delay = std::clamp(delay, 0.0, static_cast<double>(mask - 8));
        const double p = static_cast<double>(n - kLatency) - delay;
        const auto i = static_cast<int64_t>(std::floor(p));
        const float f = static_cast<float>(p - static_cast<double>(i));
        const float y0 = at(i - 1), y1 = at(i), y2 = at(i + 1), y3 = at(i + 2);
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }

    std::vector<float> buf;
    int64_t mask = 15, n = 0;
    double prevPos = 0.0, oldPos = 0.0;
    int fadeLeft = 0, fadeTotal = 0;
    Smooth fadeMode = Smooth::Sustain;
};

/** Delays a signal by exactly kLatency samples (keeps the unprocessed band aligned with the ring buffer). */
struct LatencyDelay
{
    static_assert(kLatency == 2);
    float z0 = 0, z1 = 0;
    float push(float x)
    {
        const float y = z0;
        z0 = z1;
        z1 = x;
        return y;
    }
    void reset() { z0 = z1 = 0; }
};

/** Two-pole Butterworth section; two in series make a Linkwitz-Riley 4 filter. */
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    void set(double sr, double freq, bool highpass)
    {
        const double w = 2.0 * 3.14159265358979323846 * std::min(freq, sr * 0.45) / sr;
        const double cw = std::cos(w), alpha = std::sin(w) / (2.0 * 0.70710678118654752);
        const double a0 = 1.0 + alpha;
        const double s = highpass ? 1.0 : -1.0; // highpass: (1+cw)/2, lowpass: (1-cw)/2
        b0 = static_cast<float>((1.0 + s * cw) / 2.0 / a0);
        b1 = static_cast<float>(-s * (1.0 + s * cw) / a0);
        b2 = b0;
        a1 = static_cast<float>(-2.0 * cw / a0);
        a2 = static_cast<float>((1.0 - alpha) / a0);
    }
    float process(float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0.0f; }
};

/** Splits a signal into low / mid / high with two LR4 crossovers. */
class BandSplit
{
public:
    void set(double sr, double lowFreq, double highFreq)
    {
        for (auto* f : {&lp1[0], &lp1[1]})
            f->set(sr, lowFreq, false);
        for (auto* f : {&hp1[0], &hp1[1]})
            f->set(sr, lowFreq, true);
        for (auto* f : {&lp2[0], &lp2[1]})
            f->set(sr, highFreq, false);
        for (auto* f : {&hp2[0], &hp2[1]})
            f->set(sr, highFreq, true);
    }
    void reset()
    {
        for (auto* f : {&lp1[0], &lp1[1], &hp1[0], &hp1[1], &lp2[0], &lp2[1], &hp2[0], &hp2[1]})
            f->reset();
    }
    void process(float x, float& low, float& mid, float& high)
    {
        low = lp1[1].process(lp1[0].process(x));
        const float up = hp1[1].process(hp1[0].process(x));
        mid = lp2[1].process(lp2[0].process(up));
        high = hp2[1].process(hp2[0].process(up));
    }

private:
    Biquad lp1[2], hp1[2], lp2[2], hp2[2];
};
} // namespace kotoba::hansoku::dsp
