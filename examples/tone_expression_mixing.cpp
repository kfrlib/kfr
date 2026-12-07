/**
 * KFR (https://www.kfrlib.com)
 * Copyright (C) 2016-2026 Dan Casarin
 * See LICENSE.txt for details
 */

#include <cmath>
#include <kfr/base.hpp>
#include <kfr/dsp/oscillators.hpp>
#include <kfr/meta/string.hpp>

class tone_mixer
{
public:
    tone_mixer(double sample_rate, double tone_a, double tone_b, double gain)
        : frequency_a(tone_a), frequency_b(tone_b), sample_rate(sample_rate), gain(gain)
    {
    }

    template <typename Output>
    void process_block(Output& output)
    {
        // The expressions are temporary; phase and destination storage persist between callbacks.
        // sinenorm's absolute error is about 1.12e-6 (-119 dB relative to unit amplitude) per tone.
        const auto tone_a = kfr::sinenorm(kfr::phasor<double>(frequency_a, sample_rate, phase_a));
        const auto tone_b = kfr::sinenorm(kfr::phasor<double>(frequency_b, sample_rate, phase_b));
        output            = gain * (tone_a + tone_b);
        phase_a           = kfr::phasor_step<double>(phase_a, frequency_a, sample_rate, output.size());
        phase_b           = kfr::phasor_step<double>(phase_b, frequency_b, sample_rate, output.size());
    }

private:
    double frequency_a, frequency_b, sample_rate, gain;
    double phase_a = 0.0, phase_b = 0.0; // Phase of the next sample, in cycles.
};

int main()
{
    constexpr double sample_rate_hz   = 48000.0;
    constexpr double tone_a_hz        = 440.0;
    constexpr double tone_b_hz        = 660.0;
    constexpr double gain             = 0.5;
    constexpr std::size_t frames      = 257;
    constexpr double rad_per_sample_a = kfr::c_pi<double, 2> * tone_a_hz / sample_rate_hz;
    constexpr double rad_per_sample_b = kfr::c_pi<double, 2> * tone_b_hz / sample_rate_hz;

    // Allocate the destination and initialize the mixer before processing.
    kfr::univector<double> samples(frames);
    tone_mixer mixer(sample_rate_hz, tone_a_hz, tone_b_hz, gain);
    constexpr std::size_t block_size = 61;
    for (std::size_t offset = 0; offset < frames; offset += block_size)
    {
        auto block = samples.slice(offset, std::min(block_size, frames - offset));
        mixer.process_block(block);
    }

    double max_error = 0.0;
    for (std::size_t i = 0; i < samples.size(); ++i)
    {
        const double expected = gain * (std::sin(i * rad_per_sample_a) + std::sin(i * rad_per_sample_b));
        const double error    = kfr::abs(samples[i] - expected);
        if (!(kfr::abs(error) < kfr::c_infinity<double>))
        {
            kfr::errorln("Non-finite error at frame ", i);
            return 1;
        }
        max_error = kfr::max(max_error, error);
    }

    kfr::println("Rendered ", samples.size(), " frames; maximum absolute error: ", max_error);
    return samples.size() == frames && max_error < 1.2e-6 ? 0 : 1;
}
