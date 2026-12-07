/**
 * KFR (https://www.kfrlib.com)
 * Copyright (C) 2016-2026 Dan Casarin
 * See LICENSE.txt for details
 */

#include <kfr/base.hpp>
#include <kfr/dsp.hpp>
#include <kfr/io.hpp>

#include <string>

using namespace kfr;

int main()
{
    // Print the version of the KFR library being used
    println(library_version());

    // Define an output univector with 1024 elements
    univector<fbase, 1024> output;
    svg::FrequencyResponseOptions response_options;
    response_options.fft_size              = 8192;
    response_options.logarithmic_frequency = true;
    response_options.include_phase         = true;
    response_options.magnitude_min         = -160.0;
    response_options.magnitude_max         = 10.0;

    // --------------------------------------------------------------------------------------
    // ---------------------------- 24th-Order Bessel Lowpass Filter ------------------------
    // --------------------------------------------------------------------------------------
    {
        // Create a 24th-order Bessel lowpass filter with a cutoff frequency of 1 kHz and a sample rate of
        // 48 kHz
        zpk filt = iir_lowpass(bessel(24), 1000, 48000);

        // Apply the filter to a unit impulse signal to get the filter's impulse response
        output = iir(unitimpulse(), filt);
    }
    svg::save_plot("bessel_lowpass24.svg", "24th-order Bessel filter, lowpass 1 kHz", output,
                   response_options);

    // --------------------------------------------------------------------------------------
    // ---------------------------- 12th-Order Bessel Lowpass Filter ------------------------
    // --------------------------------------------------------------------------------------
    {
        // Create a 12th-order Bessel lowpass filter with a cutoff frequency of 1 kHz and a sample rate of
        // 48 kHz
        zpk filt = iir_lowpass(bessel(12), 1000, 48000);

        // Apply the filter to a unit impulse signal to get the filter's impulse response
        output = iir(unitimpulse(), filt);
    }
    svg::save_plot("bessel_lowpass12.svg", "12th-order Bessel filter, lowpass 1 kHz", output,
                   response_options);

    // --------------------------------------------------------------------------------------
    // ----------------------------- 6th-Order Bessel Lowpass Filter ------------------------
    // --------------------------------------------------------------------------------------
    {
        // Create a 6th-order Bessel lowpass filter with a cutoff frequency of 1 kHz and a sample rate of
        // 48 kHz
        zpk filt = iir_lowpass(bessel(6), 1000, 48000);

        // Apply the filter to a unit impulse signal to get the filter's impulse response
        output = iir(unitimpulse(), filt);
    }
    svg::save_plot("bessel_lowpass6.svg", "6th-order Bessel filter, lowpass 1 kHz", output, response_options);

    // --------------------------------------------------------------------------------------
    // ------------------------ 24th-Order Butterworth Lowpass Filter -----------------------
    // --------------------------------------------------------------------------------------
    {
        // Create a 24th-order Butterworth lowpass filter with a cutoff frequency of 1 kHz and a sample rate
        // of 48 kHz
        zpk filt = iir_lowpass(butterworth(24), 1000, 48000);

        // Apply the filter to a unit impulse signal to get the filter's impulse response
        output = iir(unitimpulse(), filt);
    }
    svg::save_plot("butterworth_lowpass24.svg", "24th-order Butterworth filter, lowpass 1 kHz", output,
                   response_options);

    // --------------------------------------------------------------------------------------
    // ------------------------ 12th-Order Butterworth Lowpass Filter -----------------------
    // --------------------------------------------------------------------------------------
    {
        // Create a 12th-order Butterworth lowpass filter with a cutoff frequency of 1 kHz and a sample rate
        // of 48 kHz
        zpk filt = iir_lowpass(butterworth(12), 1000, 48000);

        // Apply the filter to a unit impulse signal to get the filter's impulse response
        output = iir(unitimpulse(), filt);
    }
    svg::save_plot("butterworth_lowpass12.svg", "12th-order Butterworth filter, lowpass 1 kHz", output,
                   response_options);

    // --------------------------------------------------------------------------------------
    // ------------------------ 12th-Order Butterworth Highpass Filter ----------------------
    // --------------------------------------------------------------------------------------
    {
        // Create a 12th-order Butterworth highpass filter with a cutoff frequency of 1 kHz and a sample rate
        // of 48 kHz
        zpk filt = iir_highpass(butterworth(12), 1000, 48000);

        // Convert the filter to second-order sections (SOS).
        // This is an expensive operation, so keep 'iir_params' if it is reused later
        iir_params<fbase> bqs = to_sos<fbase>(filt);

        // Apply the filter to a unit impulse signal to get the filter's impulse response
        output = iir(unitimpulse(), bqs);
    }
    svg::save_plot("butterworth_highpass12.svg", "12th-order Butterworth filter, highpass 1 kHz", output,
                   response_options);

    // --------------------------------------------------------------------------------------
    // ---------------------- 12th-Order Butterworth Bandpass Filter ------------------------
    // --------------------------------------------------------------------------------------
    {
        // Create a 12th-order Butterworth bandpass filter with a passband from 0.1 to 0.2 (normalized
        // frequency)
        zpk filt = iir_bandpass(butterworth(12), 0.1, 0.2);

        // Convert the filter to second-order sections (SOS).
        // This is an expensive operation, so keep 'iir_params' if it is reused later
        iir_params<fbase> bqs = to_sos<fbase>(filt);

        // Apply the filter to a unit impulse signal to get the filter's impulse response
        output = iir(unitimpulse(), bqs);
    }
    svg::save_plot("butterworth_bandpass12.svg", "12th-order Butterworth filter, bandpass", output,
                   response_options);

    // --------------------------------------------------------------------------------------
    // ---------------------- 12th-Order Butterworth Bandstop Filter ------------------------
    // --------------------------------------------------------------------------------------
    {
        // Create a 12th-order Butterworth bandstop filter with a stopband from 0.1 to 0.2 (normalized
        // frequency)
        zpk filt = iir_bandstop(butterworth(12), 0.1, 0.2);

        // Convert the filter to second-order sections (SOS).
        // This is an expensive operation, so keep 'iir_params' if it is reused later
        iir_params<fbase> bqs = to_sos<fbase>(filt);

        // Apply the filter to a unit impulse signal to get the filter's impulse response
        output = iir(unitimpulse(), bqs);
    }
    svg::save_plot("butterworth_bandstop12.svg", "12th-order Butterworth filter, bandstop", output,
                   response_options);

    // --------------------------------------------------------------------------------------
    // ------------------------ 4th-Order Butterworth Bandpass Filter -----------------------
    // --------------------------------------------------------------------------------------
    {
        // Create a 4th-order Butterworth bandpass filter with a passband from 0.005 to 0.9 (normalized
        // frequency)
        zpk filt = iir_bandpass(butterworth(4), 0.005, 0.9);

        // Convert the filter to second-order sections (SOS).
        // This is an expensive operation, so keep 'iir_params' if it is reused later
        iir_params<fbase> bqs = to_sos<fbase>(filt);

        // Apply the filter to a unit impulse signal to get the filter's impulse response
        output = iir(unitimpulse(), bqs);
    }
    svg::save_plot("butterworth_bandpass4.svg", "4th-order Butterworth filter, bandpass", output,
                   response_options);

    // --------------------------------------------------------------------------------------
    // ------------------- 8th-Order Chebyshev Type I Lowpass Filter ------------------------
    // --------------------------------------------------------------------------------------
    {
        // Create an 8th-order Chebyshev Type I lowpass filter with a cutoff frequency of 0.09 (normalized
        // frequency) and 2 dB ripple in the passband
        zpk filt = iir_lowpass(chebyshev1(8, 2), 0.09);

        // Convert the filter to second-order sections (SOS).
        // This is an expensive operation, so keep 'iir_params' if it is reused later
        iir_params<fbase> bqs = to_sos<fbase>(filt);

        // Apply the filter to a unit impulse signal to get the filter's impulse response
        output = iir(unitimpulse(), bqs);
    }
    svg::save_plot("chebyshev1_lowpass8.svg", "8th-order Chebyshev Type I filter, lowpass", output,
                   response_options);

    // --------------------------------------------------------------------------------------
    // ------------------- 8th-Order Chebyshev Type II Lowpass Filter -----------------------
    // --------------------------------------------------------------------------------------
    {
        // Create an 8th-order Chebyshev Type II lowpass filter with a cutoff frequency of 0.09 (normalized
        // frequency) and 80 dB attenuation in the stopband
        zpk filt = iir_lowpass(chebyshev2(8, 80), 0.09);

        // Convert the filter to second-order sections (SOS).
        // This is an expensive operation, so keep 'iir_params' if it is reused later
        iir_params<fbase> bqs = to_sos<fbase>(filt);

        // Apply the filter to a unit impulse signal to get the filter's impulse response
        output = iir(unitimpulse(), filt);
    }
    svg::save_plot("chebyshev2_lowpass8.svg", "8th-order Chebyshev type II filter, lowpass", output,
                   response_options);

#ifdef KFR_HAVE_ELLIPTIC
    // --------------------------------------------------------------------------------------
    // ---------------------------------- Elliptic filters ----------------------------------
    // --------------------------------------------------------------------------------------
    {
        // Create a 10th-order Elliptic lowpass filter with a cutoff frequency of 1000hz
        // 2 dB ripple in the passband and 60 dB attenuation in the stopband
        zpk filt = iir_lowpass(elliptic(10, 2, 60), 1000, 48000);
        // Convert the filter to second-order sections (SOS).
        // This is an expensive operation, so keep 'iir_params' if it is reused later
        iir_params<fbase> bqs = to_sos<fbase>(filt);

        // Apply the filter to a unit impulse signal to get the filter's impulse response
        output = iir(unitimpulse(), bqs);
    }
    svg::save_plot("elliptic_lowpass10.svg", "10th-order Elliptic filter, lowpass", output, response_options);
#else
    println("Boost library is required to use elliptic filters");
    println("Please install Boost and rebuild KFR with Elliptic filter support");
#endif

    // --------------------------------------------------------------------------------------
    // ----------------------------- Forward-Backward Filtering -----------------------------
    // --------------------------------------------------------------------------------------
    {
        // Create a 4th-order Butterworth lowpass filter with a cutoff frequency of 500 Hz and a sample rate
        // of 48 kHz
        zpk filt = iir_lowpass(butterworth(4), 500, 48000);

        output      = zeros();
        output[512] = 1;

        // Apply forward-backward filtering to a unit impulse signal to get zero-phase distortion
        filtfilt(output, to_sos<fbase>(filt));
    }
    svg::FrequencyResponseOptions filtfilt_options = response_options;
    filtfilt_options.phase_argument_auto           = true;
    svg::save_plot("butterworth_filtfilt4.svg", "4th-order Butterworth filter, lowpass, filtfilt", output,
                   filtfilt_options);

    println("SVG plots have been saved to the current directory");

    return 0;
}
