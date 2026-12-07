/**
 * KFR (https://www.kfrlib.com)
 * Copyright (C) 2016-2026 Dan Casarin
 * See LICENSE.txt for details
 */

#include <array>
#include <functional>
#include <kfr/base.hpp>
#include <kfr/meta/string.hpp>
#include <kfr/dsp/dcremove.hpp>
#include <kfr/dsp/delay.hpp>
#include <kfr/dsp/oscillators.hpp>
#include <kfr/dsp/special.hpp>

template <std::size_t DelayFrames>
class delay_dc_processor
{
public:
    delay_dc_processor(double cutoff_hz, double sample_rate_hz)
        : dc_state(kfr::dcremove_params<double>(cutoff_hz, sample_rate_hz))
    {
    }

    template <typename Input, typename Output>
    void process_block(const Input& input, Output& output)
    {
        // The expressions borrow persistent delay and filter histories across calls.
        output = kfr::iir(kfr::delay(input, std::ref(delay_state)), std::ref(dc_state));
    }

private:
    kfr::delay_state<double, DelayFrames> delay_state;
    kfr::iir_state<double, 1> dc_state;
};

int main()
{
    constexpr std::size_t delay_frames       = 7;
    const kfr::univector<double, 16> impulse = kfr::delay<delay_frames>(kfr::unitimpulse());
    for (std::size_t i = 0; i < impulse.size(); ++i)
    {
        if (impulse[i] != (i == delay_frames ? 1.0 : 0.0))
        {
            kfr::errorln("Unexpected delayed impulse sample at frame ", i);
            return 1;
        }
    }

    constexpr int sample_rate_hz = 48000;
    constexpr double tone_hz     = 1000.0;
    constexpr double cutoff_hz   = 10.0;
    constexpr double dc_bias     = 0.25;
    kfr::univector<double> input(sample_rate_hz);
    input = dc_bias + 0.5 * kfr::sinenorm(kfr::phasor<double>(tone_hz, sample_rate_hz));
    const kfr::univector<double> whole =
        kfr::dcremove(kfr::delay<delay_frames>(input), cutoff_hz, sample_rate_hz);

    // Allocate the output and initialize the processor before streaming begins.
    kfr::univector<double> output(input.size());
    delay_dc_processor<delay_frames> processor(cutoff_hz, sample_rate_hz);
    constexpr std::array<std::size_t, 4> block_sizes{ 3, 1, 128, 73 };
    for (std::size_t offset = 0, block = 0; offset < input.size(); ++block)
    {
        const std::size_t count = std::min(block_sizes[block % block_sizes.size()], input.size() - offset);
        const auto source       = input.slice(offset, count);
        auto destination        = output.slice(offset, count);
        processor.process_block(source, destination);
        offset += count;
    }
    const double block_error = kfr::absmaxof(output - whole);

    // Ignore startup; the remaining half-second spans a whole number of tone cycles.
    const auto settled       = output.slice(input.size() / 2);
    const double residual_dc = kfr::mean(settled);
    const double tone_rms    = kfr::rms(settled);
    kfr::println("Impulse delay: ", delay_frames, " frames; DC: ", kfr::mean(input), " -> ", residual_dc,
                 "; settled RMS: ", tone_rms, "; block error: ", block_error);
    return kfr::abs(residual_dc) < 1e-6 && kfr::abs(tone_rms - 0.5 / kfr::sqrt(2.0)) < 1e-4 &&
                   block_error < 1e-10
               ? 0
               : 1;
}
