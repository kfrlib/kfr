/**
 * KFR (https://www.kfrlib.com)
 * Copyright (C) 2016-2026 Dan Casarin
 * See LICENSE.txt for details
 */

#include <array>
#include <kfr/base.hpp>
#include <kfr/meta/string.hpp>
#include <kfr/dsp/units.hpp>
#include <kfr/dsp/ebu.hpp>
#include <kfr/dsp/oscillators.hpp>
#include <kfr/dsp/weighting.hpp>

constexpr int sample_rate_hz           = 48000;
constexpr double tone_hz               = 1000.0;
constexpr std::size_t duration_seconds = 4;
constexpr std::array speakers{ kfr::speaker_type::Left, kfr::speaker_type::Right };

double measure(double peak_amplitude)
{
    // Use a separate meter for each program; construct it before processing packets.
    kfr::ebu_r128<double> meter(sample_rate_hz, speakers);
    kfr::univector<double> tone(sample_rate_hz * duration_seconds);
    tone                     = peak_amplitude * kfr::sinenorm(kfr::phasor<double>(tone_hz, sample_rate_hz));
    const auto packet_frames = meter.packet_size();
    // The meter keeps filter state and fixed-size histograms; packet processing does not allocate.
    // Read integrated and LRA values off the audio callback: they scan the histograms.
    for (std::size_t offset = 0; offset + packet_frames <= tone.size(); offset += packet_frames)
    {
        const auto packet = tone.slice(offset, packet_frames);
        meter.process_packet({ packet, packet });
    }

    double momentary, short_term, integrated, range_low, range_high;
    meter.get_values(momentary, short_term, integrated, range_low, range_high);
    kfr::print("Stereo tone peak: ", kfr::amp_to_dB(peak_amplitude),
               " dBFS; integrated loudness: ", integrated, " LUFS\n");
    return integrated;
}

int main()
{
    const double louder              = measure(0.5);
    const double quieter             = measure(0.25);
    const double expected_difference = kfr::amp_to_dB(2.0);

    // A-weighting here is a frequency-response gain, not the K-weighting filter inside R128.
    const double gain_100_hz = kfr::aweighting(100.0);
    const double gain_1khz   = kfr::aweighting(tone_hz);
    kfr::print("A-weighting gain: 100 Hz = ", kfr::amp_to_dB(gain_100_hz),
               " dB; 1 kHz = ", kfr::amp_to_dB(gain_1khz), " dB\n");

    return quieter > -70.0 && kfr::abs(louder - quieter - expected_difference) < 0.05 && gain_100_hz > 0.1 &&
                   gain_100_hz < 0.12 && kfr::abs(gain_1khz - 1.0) < 1e-3
               ? 0
               : 1;
}
