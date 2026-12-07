/**
 * KFR (https://www.kfrlib.com)
 * Copyright (C) 2016-2026 Dan Casarin
 * See LICENSE.txt for details
 */

#include <kfr/base.hpp>
#include <kfr/dsp.hpp>
#include <kfr/io.hpp>

using namespace kfr;

// Define constants for input and output sample rates and the length of the signal
constexpr size_t input_sr  = 96000; // Input sample rate (96 kHz)
constexpr size_t output_sr = 44100; // Output sample rate (44.1 kHz)
constexpr size_t sweep_len = 96000 * 6; // Length of the signal (6 seconds at 96 kHz)
constexpr size_t len       = input_sr / 10;

// Saves a Hann-windowed STFT magnitude spectrogram in dB of the sweep resampled at the given quality
void save_spectrogram(resample_quality quality, univector<fbase>& sweep, const char* filename,
                      const char* title)
{
    auto r = resampler<fbase>(quality, output_sr, input_sr);
    univector<fbase> signal(r.output_size_for_input(sweep.size()));
    r.process_push(signal, sweep);

    constexpr size_t frame_size = 4096;
    constexpr size_t hop        = frame_size / 8;
    constexpr size_t bins       = frame_size / 2 + 1;
    const size_t frames         = signal.size() >= frame_size ? (signal.size() - frame_size) / hop + 1 : 0;

    const univector<fbase> window = window_kaiser(frame_size, 18.0);

    // Rows are frequency bins, columns are time frames
    std::vector<std::vector<double>> values(bins, std::vector<double>(frames));
    univector<fbase> frame_samples(frame_size);
    std::vector<complex<fbase>> spectrum(bins);
    for (size_t frame = 0; frame < frames; ++frame)
    {
        frame_samples = signal.slice(frame * hop, frame_size) * window;
        reference_dft(spectrum.data(), frame_samples.data(), frame_size);

        for (size_t bin = 0; bin < bins; ++bin)
        {
            const double magnitude = static_cast<double>(cabs(spectrum[bin])) / frame_size;
            values[bin][frame]     = amp_to_dB(magnitude);
        }
    }

    svg::SpectrogramOptions options;
    options.title     = title;
    options.x_max     = static_cast<double>(signal.size()) / output_sr;
    options.y_max     = static_cast<double>(output_sr) / 2.0;
    options.value_min = -160.0;
    options.value_max = 0.0;
    svg::Spectrogram spectrogram(std::move(values), options);
    spectrogram.save_svg(filename);
}

// Resamples the impulse at the given quality and saves its response plot and spectrogram
void resample_and_plot(resample_quality quality, const char* filename, const char* spectrogram_filename,
                       const char* title, univector<fbase>& impulse, double delay,
                       svg::FrequencyResponseOptions& response_options, univector<fbase>& sweep)
{
    auto r                          = resampler<fbase>(quality, output_sr, input_sr);
    response_options.phase_argument = r.get_fractional_delay() + delay - r.get_delay() * 2;

    // Allocate the output produced by consuming the entire input
    univector<fbase> resampled(r.output_size_for_input(impulse.size()));
    r.process_push(resampled, impulse);

    svg::save_plot(filename, title, resampled.slice(r.get_delay() * 2), response_options);
    save_spectrogram(quality, sweep, spectrogram_filename, title);
}

int main()
{
    // Print the version of the KFR library being used
    println(library_version());

    // Generate a unit impulse at the middle of a signal with a duration of 'len' samples
    univector<fbase> impulse(len, 0.0);
    const size_t mid   = len / 2;
    impulse[mid]       = static_cast<double>(input_sr) / output_sr;
    const double delay = static_cast<double>(mid) * output_sr / input_sr;

    // Swept sine of 6 seconds at the input sample rate for the spectrograms
    univector<fbase> sweep = swept<fbase>(1.0, sweep_len);

    svg::FrequencyResponseOptions response_options;
    response_options.sample_rate           = static_cast<double>(output_sr);
    response_options.logarithmic_frequency = false;
    response_options.include_phase         = true;

    // --------------------------------------------------------------------------------------
    // ----------------------------- High Quality Resampling --------------------------------
    // --------------------------------------------------------------------------------------
    resample_and_plot(resample_quality::high, "audio_high_quality.svg", "spectrogram_high_quality.svg",
                      "High quality resampling", impulse, delay, response_options, sweep);

    // --------------------------------------------------------------------------------------
    // ----------------------------- Normal Quality Resampling ------------------------------
    // --------------------------------------------------------------------------------------
    resample_and_plot(resample_quality::normal, "audio_normal_quality.svg", "spectrogram_normal_quality.svg",
                      "Normal quality resampling", impulse, delay, response_options, sweep);

    // --------------------------------------------------------------------------------------
    // ----------------------------- Low Quality Resampling ---------------------------------
    // --------------------------------------------------------------------------------------
    resample_and_plot(resample_quality::low, "audio_low_quality.svg", "spectrogram_low_quality.svg",
                      "Low quality resampling", impulse, delay, response_options, sweep);

    // --------------------------------------------------------------------------------------
    // ----------------------------- Draft Quality Resampling -------------------------------
    // --------------------------------------------------------------------------------------
    resample_and_plot(resample_quality::draft, "audio_draft_quality.svg", "spectrogram_draft_quality.svg",
                      "Draft quality resampling", impulse, delay, response_options, sweep);

    println("SVG plots have been saved to svg directory");

    return 0;
}
