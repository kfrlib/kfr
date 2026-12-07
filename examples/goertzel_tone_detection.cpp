/**
 * KFR (https://www.kfrlib.com)
 * Copyright (C) 2016-2026 Dan Casarin
 * See LICENSE.txt for details
 */

#include <array>
#include <kfr/base.hpp>
#include <kfr/meta/string.hpp>
#include <kfr/dsp/goertzel.hpp>
#include <kfr/dsp/oscillators.hpp>

constexpr double sample_rate_hz            = 48000.0;
constexpr std::size_t frames               = 480;
constexpr double target_hz                 = 1000.0;
constexpr double control_hz                = 1500.0;
constexpr double amplitude                 = 0.75;
constexpr double target_radians_per_sample = kfr::c_pi<double, 2> * target_hz / sample_rate_hz;
constexpr std::array<std::size_t, 4> block_sizes{ 37, 1, 128, 73 };

bool detect(double tone_hz)
{
    // Prepare input and initialize both detectors before processing any blocks.
    const kfr::univector<double, frames> input =
        amplitude * kfr::sinenorm(kfr::phasor<double>(tone_hz, sample_rate_hz));
    kfr::complex<double> whole_bin, block_bin;
    {
        auto whole_detector = kfr::goertzel(whole_bin, target_radians_per_sample);
        auto block_detector = kfr::goertzel(block_bin, target_radians_per_sample);
        kfr::process(whole_detector, input);

        // Slices borrow the input; reuse the same detector to retain its history.
        for (std::size_t offset = 0, block = 0; offset < frames; ++block)
        {
            const std::size_t count = kfr::min(block_sizes[block % block_sizes.size()], frames - offset);
            const auto source       = input.slice(offset, count);
            kfr::process(block_detector, source);
            offset += count;
        }
        // The result is published only when the detector is destroyed, not after each block.
    }

    // Both tones complete whole cycles in this window. The positive-frequency bin is N*A/2.
    const double measured  = 2.0 * kfr::cabs(block_bin) / frames;
    const double bin_error = kfr::cabs(block_bin - whole_bin);
    kfr::println(tone_hz, " Hz amplitude: ", measured, "; block-vs-whole bin error: ", bin_error);
    return bin_error < 1e-8 &&
           (tone_hz == target_hz ? kfr::abs(measured - amplitude) < 1e-5 : measured < 1e-5);
}

int main()
{
    kfr::println("Detector at ", target_hz, " Hz (", sample_rate_hz / frames, " Hz bin spacing)");
    const bool target  = detect(target_hz);
    const bool control = detect(control_hz);
    return target && control ? 0 : 1;
}
