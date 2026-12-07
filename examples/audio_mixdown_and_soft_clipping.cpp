/**
 * KFR (https://www.kfrlib.com)
 * Copyright (C) 2016-2026 Dan Casarin
 * See LICENSE.txt for details
 */

#include <cmath>
#include <kfr/base.hpp>
#include <kfr/meta/string.hpp>
#include <kfr/dsp/mixdown.hpp>
#include <kfr/dsp/oscillators.hpp>
#include <kfr/dsp/waveshaper.hpp>

int main()
{
    constexpr double sample_rate_hz = 48000.0;
    constexpr double tone_hz        = 1000.0;
    constexpr double channel_peak   = 0.8;
    constexpr double drive          = 2.0;
    constexpr std::size_t frames    = 96;
    const kfr::univector<double, frames> left =
        channel_peak * kfr::sin(kfr::c_pi<double, 2> * kfr::phasor<double>(tone_hz, sample_rate_hz));
    const kfr::univector<double, frames> right_in_phase = left;
    const kfr::univector<double, frames> right_opposite = -left;

    // mixdown sums channels; averaging first leaves room for correlated signals.
    const kfr::univector<double, frames> mono      = kfr::mixdown(left, right_in_phase);
    const kfr::univector<double, frames> averaged  = 0.5 * kfr::mixdown(left, right_in_phase);
    const kfr::univector<double, frames> cancelled = kfr::mixdown(left, right_opposite);
    // Normalized tanh maps 1 to 1, but it is not a strict full-scale limiter.
    const kfr::univector<double, frames> shaped = kfr::waveshaper_tanh(mono, drive);

    const double sum_peak       = kfr::absmaxof(mono);
    const double average_peak   = kfr::absmaxof(averaged);
    const double cancelled_peak = kfr::absmaxof(cancelled);
    const double shaped_peak    = kfr::absmaxof(shaped);
    const double expected_peak  = std::tanh(drive * sum_peak) / std::tanh(drive);
    kfr::println("In-phase sum peak: ", sum_peak, "; average peak: ", average_peak,
                 "; shaped sum peak: ", shaped_peak, "\nOpposite-phase sum peak: ", cancelled_peak);
    return kfr::abs(sum_peak - 2 * channel_peak) < 1e-6 && kfr::abs(average_peak - channel_peak) < 1e-6 &&
                   cancelled_peak < 1e-12 && shaped_peak < sum_peak &&
                   kfr::abs(shaped_peak - expected_peak) < 1e-6
               ? 0
               : 1;
}
