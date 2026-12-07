/**
 * KFR (https://www.kfrlib.com)
 * Copyright (C) 2016-2026 Dan Casarin
 * See LICENSE.txt for details
 */

#include <array>
#include <cmath>
#include <kfr/base.hpp>
#include <kfr/meta/string.hpp>
#include <kfr/dsp/oscillators.hpp>

class oscillator_processor
{
public:
    oscillator_processor(double frequency_hz, double sample_rate_hz, double initial_phase_cycles)
        : frequency_hz(frequency_hz), sample_rate_hz(sample_rate_hz), phase_cycles(initial_phase_cycles)
    {
    }

    // Change the frequency only between calls to process_block.
    void set_frequency(double new_frequency_hz) { frequency_hz = new_frequency_hz; }

    template <typename Output>
    void process_block(Output& output)
    {
        // Each block starts at local sample zero; retain the phase of the next sample.
        output       = kfr::sinenorm(kfr::phasor<double>(frequency_hz, sample_rate_hz, phase_cycles));
        phase_cycles = kfr::phasor_step<double>(phase_cycles, frequency_hz, sample_rate_hz, output.size());
    }

private:
    double frequency_hz;
    double sample_rate_hz;
    double phase_cycles;
};

int main()
{
    constexpr double sample_rate_hz       = 48000.0;
    constexpr double initial_phase_cycles = 0.2;
    constexpr std::array<std::size_t, 4> block_sizes{ 127, 1, 83, 46 };
    constexpr std::array<double, 4> frequencies_hz{ 440.0, 880.0, 220.0, 660.0 };
    constexpr std::size_t frames = 257;

    kfr::univector<double, frames> streamed;
    oscillator_processor oscillator(frequencies_hz[0], sample_rate_hz, initial_phase_cycles);
    double reference_phase = initial_phase_cycles;
    double max_error       = 0.0;
    std::size_t offset     = 0;
    for (std::size_t block = 0; block < block_sizes.size(); ++block)
    {
        // Frequency changes do not reset the phase carried from the previous block.
        oscillator.set_frequency(frequencies_hz[block]);
        auto output = streamed.slice(offset, block_sizes[block]);
        oscillator.process_block(output);

        // Advance a scalar reference sample by sample, including at block boundaries.
        for (std::size_t i = 0; i < block_sizes[block]; ++i)
        {
            const double expected = std::sin(kfr::c_pi<double, 2> * reference_phase);
            const double error    = std::abs(output[i] - expected);
            if (!std::isfinite(error))
                return 1;
            max_error       = kfr::max(max_error, error);
            reference_phase = std::fmod(reference_phase + frequencies_hz[block] / sample_rate_hz, 1.0);
        }
        offset += block_sizes[block];
    }

    // sinenorm's fast approximation has about 1.12e-6 maximum absolute error.
    kfr::println("Maximum error with blockwise frequency changes: ", max_error);
    return offset == frames && max_error < 1.2e-6 ? 0 : 1;
}
