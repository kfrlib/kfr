/**
 * KFR (https://www.kfrlib.com)
 * Copyright (C) 2016-2026 Dan Casarin
 * See LICENSE.txt for details
 */

#include <kfr/base.hpp>
#ifdef HAVE_DFT
#include <kfr/dft.hpp>
#endif
#include <kfr/dsp.hpp>
#include <kfr/io.hpp>

using namespace kfr;

int main()
{
    // Print the version of the KFR library being used
    println(library_version());

    // --------------------------------------------------------------------------------------
    // --------------------- FIR filter design (using window functions) ---------------------
    // --------------------------------------------------------------------------------------

    svg::FrequencyResponseOptions response_options;
    response_options.include_phase       = true;
    response_options.magnitude_min       = -160.0;
    response_options.magnitude_max       = 10.0;
    response_options.phase_argument_auto = true;

    // Define filter coefficient buffers of different sizes
    univector<fbase, 15> taps15;
    univector<fbase, 127> taps127;
    univector<fbase, 8191> taps8191;

    // Prepare window function expressions, data is not processed at this point
    // Hann window for 15-point filter
    expression_handle<fbase> hann = to_handle(window_hann(taps15.size()));
    // Kaiser window with alpha = 3.0 for 127-point filter
    expression_handle<fbase> kaiser = to_handle(window_kaiser(taps127.size(), 3.0));
    // Blackman-Harris window for 8191-point filter
    expression_handle<fbase> blackman_harris = to_handle(window_blackman_harris(taps8191.size()));

    // Design a 15-point lowpass FIR filter with a cutoff frequency of 0.15 using Hann window
    fir_lowpass(taps15, 0.15, hann, true);
    svg::save_plot("fir_lowpass_hann.svg", "15-point lowpass FIR, Hann window", taps15, response_options);

    // Design a 127-point lowpass FIR filter with a cutoff frequency of 0.2 using the Kaiser window
    // The resulting coefficients are in taps127
    fir_lowpass(taps127, 0.2, kaiser, true);
    svg::save_plot("fir_lowpass_kaiser.svg", "127-point lowpass FIR, Kaiser window (alpha=3.0)", taps127,
                   response_options);

    // Design a 127-point highpass FIR filter with a cutoff frequency of 0.2 using the Kaiser window
    // The resulting coefficients are in taps127
    fir_highpass(taps127, 0.2, kaiser, true);
    svg::save_plot("fir_highpass_kaiser.svg", "127-point highpass FIR, Kaiser window (alpha=3.0)", taps127,
                   response_options);

    // Design a 127-point bandpass FIR filter with cutoff frequencies of 0.2 and 0.4 using the Kaiser window
    fir_bandpass(taps127, 0.2, 0.4, kaiser, true);
    svg::save_plot("fir_bandpass_kaiser.svg", "127-point bandpass FIR, Kaiser window (alpha=3.0)", taps127,
                   response_options);

    // Design a 127-point bandstop FIR filter with cutoff frequencies of 0.2 and 0.4 using the Kaiser window
    fir_bandstop(taps127, 0.2, 0.4, kaiser, true);
    svg::save_plot("fir_bandstop_kaiser.svg", "127-point bandstop FIR, Kaiser window (alpha=3.0)", taps127,
                   response_options);

    // Design an 8191-point lowpass FIR filter with a cutoff frequency of 0.15 using the Blackman-Harris
    // window
    fir_lowpass(taps8191, 0.15, blackman_harris, true);
    // Initialize a buffer that is 8191+150 samples long and set it to zero
    univector<fbase, 8191 + 150> taps8191_150 = scalar(0);

    // Shift the filter coefficients by 150 samples
    taps8191_150.slice(150) = taps8191;

    // Auto phase would use the unshifted length, so the group delay is set manually
    svg::FrequencyResponseOptions blackman_options = response_options;
    blackman_options.phase_argument_auto           = false;
    blackman_options.phase_argument                = 4095.0 + 150.0;
    svg::save_plot("fir_lowpass_blackman.svg", "8191-point lowpass FIR, Blackman-Harris window", taps8191_150,
                   blackman_options);

    // --------------------------------------------------------------------------------------
    // -------------------------- Using FIR filter as an expression -------------------------
    // --------------------------------------------------------------------------------------

    // Generate 10,000 samples of white noise
    univector<float> noise = truncate(gen_random_range(random_init(1, 2, 3, 4), -1.f, +1.f), 10000);

    // Apply the bandstop filter designed earlier to the noise
    univector<float> filtered_noise = fir(noise, fir_params{ taps127 });

    svg::FrequencyResponseOptions noise_options;
    noise_options.fft_size             = 16384;
    noise_options.divide_by_input_size = true;
    svg::save_plot("noise.svg", "Original noise", noise, noise_options);
    svg::save_plot("filtered_noise.svg", "Filtered noise", filtered_noise, noise_options);

    // --------------------------------------------------------------------------------------
    // ------------------------------- FIR filter as a class --------------------------------
    // --------------------------------------------------------------------------------------

    // Redesign the 127-point bandpass FIR filter with cutoff frequencies of 0.2 and 0.4 using the Kaiser
    // window
    fir_bandpass(taps127, 0.2, 0.4, kaiser, true);
    // Initialize an FIR filter class with float input/output and fbase-typed taps
    filter_fir<fbase, float> fir_filter(taps127);

    // Apply the FIR filter to the noise data
    univector<float> filtered_noise2;
    fir_filter.apply(filtered_noise2, noise);

    svg::save_plot("filtered_noise2.svg", "Filtered noise 2", filtered_noise2, noise_options);

#ifdef HAVE_DFT
    // --------------------------------------------------------------------------------------
    // ---------------------- Convolution filter (optimized using DFT) ----------------------
    // --------------------------------------------------------------------------------------

    // Initialize a convolution filter with float input/output and fbase-typed taps
    convolve_filter<fbase> conv_filter(taps127);

    // Apply the convolution filter to the noise data
    univector<fbase> filtered_noise3(noise.size());
    conv_filter.apply(filtered_noise3, noise * fbase(1.0));

    svg::save_plot("filtered_noise3.svg", "Filtered noise 3", filtered_noise3, noise_options);
#endif

    println("SVG plots have been saved to the current directory");

    return 0;
}
