#include "dsp/HalfSpeed.h"

#include <cstdio>
#include <cstdlib>

using namespace kotoba::hansoku::dsp;

static int failures = 0;
static void check(bool ok, const char* what, double a = 0, double b = 0)
{
    if (!ok)
    {
        std::printf("FAIL: %s (%g vs %g)\n", what, a, b);
        ++failures;
    }
}

int main()
{
    // 1. Ramp input x[n] = n: the slowed output must be x[n - kLatency - cyclePos * (1 - ratio)].
    {
        Channel c;
        c.prepare(8000);
        const double loop = 1000, ratio = 0.5;
        for (int n = 0; n < 5000; ++n)
        {
            const double pos = n % 1000;
            const auto o = c.process(static_cast<float>(n), pos, ratio, 0);
            if (n < 10)
                continue;
            check(std::abs(o.dry - (n - kLatency)) < 1e-3, "dry is the input delayed by kLatency", o.dry, n - kLatency);
            const double expected = n - kLatency - pos * (1.0 - ratio);
            check(std::abs(o.wet - expected) < 1e-2, "wet follows half-speed read head", o.wet, expected);
        }
        (void) loop;
    }

    // 2. Cycle restart with a crossfade: first sample still reads the old head, then it fades to the new one.
    {
        Channel c;
        c.prepare(8000);
        const double ratio = 0.5;
        for (int n = 0; n < 3000; ++n)
        {
            const double pos = n % 1000;
            const auto o = c.process(static_cast<float>(n), pos, ratio, 50, Smooth::Sustain);
            if (n == 2000) // pos = 0 right after a restart: still the old head, which continues at pos 1000
                check(std::abs(o.wet - (n - kLatency - 1000 * 0.5)) < 1e-2, "old head continues at restart", o.wet);
            if (n == 2100) // fade is over
                check(std::abs(o.wet - (n - kLatency - 100 * 0.5)) < 1e-2, "new head after crossfade", o.wet);
            check(std::isfinite(o.wet), "wet is finite");
        }
    }

    // 4. Every Smooth mode: output stays finite and lands on the new head once its fade is over.
    for (auto mode : {Smooth::Percussive, Smooth::Sustain, Smooth::FX, Smooth::Swell})
    {
        Channel c;
        c.prepare(8000);
        for (int n = 0; n < 3000; ++n)
        {
            const double pos = n % 1000;
            const auto o = c.process(static_cast<float>(n), pos, 0.5, 50, mode);
            check(std::isfinite(o.wet), "wet is finite in every Smooth mode", static_cast<double>(mode));
            if (n == 2500) // longest fade is 8 x 50 = 400 samples
                check(std::abs(o.wet - (n - kLatency - 500 * 0.5)) < 1e-2, "new head after the fade", static_cast<double>(mode), o.wet);
        }
    }

    // 3. Band split: low + mid + high keeps the level of the input (LR4 allpass sum).
    for (double f : {100.0, 1000.0, 8000.0})
    {
        BandSplit s;
        s.set(48000.0, 200.0, 2500.0);
        double in = 0, sum = 0;
        for (int n = 0; n < 48000; ++n)
        {
            const float x = static_cast<float>(std::sin(2.0 * 3.14159265358979 * f * n / 48000.0));
            float l, m, h;
            s.process(x, l, m, h);
            if (n > 4800)
            {
                in += x * x;
                sum += (l + m + h) * (l + m + h);
            }
        }
        const double ratio = std::sqrt(sum / in);
        check(ratio > 0.8 && ratio < 1.25, "band split sums back to the input level", f, ratio);
    }

    std::printf(failures ? "%d failure(s)\n" : "ok\n", failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
