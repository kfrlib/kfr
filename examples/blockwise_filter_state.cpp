/**
 * KFR (https://www.kfrlib.com)
 * Copyright (C) 2016-2026 Dan Casarin
 * See LICENSE.txt for details
 */

#include <array>
#include <functional>
#include <kfr/base.hpp>
#include <kfr/meta/string.hpp>
#include <kfr/dsp/units.hpp>
#include <kfr/dsp/biquad_design.hpp>
#include <kfr/dsp/fir.hpp>
#include <kfr/dsp/fir_design.hpp>
#include <kfr/dsp/oscillators.hpp>
#include <kfr/dsp/window.hpp>

class filter_processor
{
public:
    filter_processor(const kfr::univector<double>& taps, const kfr::iir_params<double, 1>& iir_params)
        : fir_state(taps), iir_state(iir_params)
    {
    }

    template <typename Input, typename FirOutput, typename IirOutput>
    void process_block(const Input& input, FirOutput& fir_output, IirOutput& iir_output)
    {
        // Expressions are cheap to create; the filter histories and FIR storage live across calls.
        fir_output = kfr::fir(input, std::ref(fir_state));
        iir_output = kfr::iir(input, std::ref(iir_state));
    }

private:
    kfr::fir_state<double> fir_state;
    kfr::iir_state<double, 1> iir_state;
};

bool compare(const kfr::univector<double>& input, const kfr::univector<double>& whole_fir,
             const kfr::univector<double>& whole_iir, const kfr::univector<double>& taps,
             const kfr::iir_params<double, 1>& iir_params, const std::array<std::size_t, 4>& block_sizes)
{
    // Allocate output and initialize filter state before entering the processing loop.
    kfr::univector<double> block_fir(input.size()), block_iir(input.size());
    filter_processor processor(taps, iir_params);

    // Slices borrow existing buffers; the processor preserves history across blocks.
    for (std::size_t offset = 0, block = 0; offset < input.size(); ++block)
    {
        const std::size_t count = std::min(block_sizes[block % block_sizes.size()], input.size() - offset);
        const auto source       = input.slice(offset, count);
        auto fir_output         = block_fir.slice(offset, count);
        auto iir_output         = block_iir.slice(offset, count);
        processor.process_block(source, fir_output, iir_output);
        offset += count;
    }

    const double fir_error = kfr::absmaxof(block_fir - whole_fir);
    const double iir_error = kfr::absmaxof(block_iir - whole_iir);
    kfr::println("  Block-vs-whole max error: FIR=", fir_error, ", IIR=", iir_error);
    return fir_error < 1e-10 && iir_error < 1e-10;
}

bool measure(double frequency_hz, const kfr::univector<double>& taps,
             const kfr::iir_params<double, 1>& iir_params, const std::array<std::size_t, 4>& block_sizes)
{
    constexpr double sample_rate_hz = 48000.0;
    constexpr std::size_t frames    = 960;
    constexpr double cutoff_hz      = 4000.0;
    kfr::univector<double> input(frames);
    input = kfr::sinenorm(kfr::phasor<double>(frequency_hz, sample_rate_hz));
    const kfr::univector<double> fir_output = kfr::fir(input, kfr::fir_params{ taps });
    const kfr::univector<double> iir_output = kfr::iir(input, iir_params);
    // Exclude startup; the second half contains an integral number of cycles for both tones.
    const double input_rms = kfr::rms(input.slice(frames / 2));
    const double fir_gain  = kfr::rms(fir_output.slice(frames / 2)) / input_rms;
    const double iir_gain  = kfr::rms(iir_output.slice(frames / 2)) / input_rms;
    kfr::println(frequency_hz, " Hz gain (dB): FIR=", kfr::amp_to_dB(fir_gain),
                 ", IIR=", kfr::amp_to_dB(iir_gain));
    return compare(input, fir_output, iir_output, taps, iir_params, block_sizes) &&
           (frequency_hz < cutoff_hz ? fir_gain > 0.95 && iir_gain > 0.95 : fir_gain < 0.1 && iir_gain < 0.1);
}

int main()
{
    constexpr double sample_rate_hz = 48000.0;
    constexpr double cutoff_hz      = 4000.0;
    constexpr std::size_t frames    = 960;
    constexpr std::size_t tap_count = 31;
    const std::array<std::size_t, 4> block_sizes{ 37, 1, 128, 73 };

    kfr::univector<double> taps(tap_count);
    kfr::fir_lowpass(taps, cutoff_hz / sample_rate_hz, kfr::to_handle(kfr::window_hann<double>(tap_count)));
    const auto biquad     = kfr::biquad_lowpass<double>(cutoff_hz / sample_rate_hz, 1.0 / kfr::sqrt(2.0));
    const auto iir_params = kfr::iir_params{ biquad };

    kfr::univector<double> impulse(80, 0.0);
    impulse[0]                               = 1.0;
    const kfr::univector<double> fir_impulse = kfr::fir(impulse, kfr::fir_params{ taps });
    const kfr::univector<double> iir_impulse = kfr::iir(impulse, iir_params);
    kfr::println("Impulse response at frame ", tap_count / 2, ": FIR=", fir_impulse[tap_count / 2],
                 ", IIR=", iir_impulse[tap_count / 2]);
    kfr::println("After the last FIR tap: FIR=", fir_impulse[tap_count], ", IIR=", iir_impulse[tap_count]);

    const bool passband = measure(1000.0, taps, iir_params, block_sizes);
    const bool stopband = measure(12000.0, taps, iir_params, block_sizes);
    return passband && stopband && fir_impulse[tap_count] == 0.0 && kfr::abs(iir_impulse[tap_count]) > 1e-9
               ? 0
               : 1;
}
