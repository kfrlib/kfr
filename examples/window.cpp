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

    // Declare a univector of type fbase with a size of 64 to hold the window function output
    univector<fbase, 64> output;
    svg::FrequencyResponseOptions response_options;
    response_options.fft_size             = 1024;
    response_options.normalized_frequency = true;
    response_options.magnitude_min        = -180.0;
    response_options.magnitude_max        = 40.0;

    // Generate a Hann window function and save the plot
    output = window_hann(output.size());
    svg::save_plot("window_hann.svg", "Hann window", output, response_options, true);

    // Generate a Hamming window function and save the plot
    output = window_hamming(output.size());
    svg::save_plot("window_hamming.svg", "Hamming window", output, response_options, true);

    // Generate a Blackman window function and save the plot
    output = window_blackman(output.size());
    svg::save_plot("window_blackman.svg", "Blackman window", output, response_options, true);

    // Generate a Blackman-Harris window function and save the plot
    output = window_blackman_harris(output.size());
    svg::save_plot("window_blackman_harris.svg", "Blackman-Harris window", output, response_options, true);

    // Generate a Gaussian window function and save the plot
    output = window_gaussian(output.size());
    svg::save_plot("window_gaussian.svg", "Gaussian window", output, response_options, true);

    // Generate a Triangular window function and save the plot
    output = window_triangular(output.size());
    svg::save_plot("window_triangular.svg", "Triangular window", output, response_options, true);

    // Generate a Bartlett window function and save the plot
    output = window_bartlett(output.size());
    svg::save_plot("window_bartlett.svg", "Bartlett window", output, response_options, true);

    // Generate a Cosine window function and save the plot
    output = window_cosine(output.size());
    svg::save_plot("window_cosine.svg", "Cosine window", output, response_options, true);

    // Generate a Cosine window function compatible with numpy and save the plot
    output = window_cosine_np(output.size());
    svg::save_plot("window_cosine_np.svg", "Cosine window (numpy compatible)", output, response_options,
                   true);

    // Generate a Bartlett-Hann window function and save the plot
    output = window_bartlett_hann(output.size());
    svg::save_plot("window_bartlett_hann.svg", "Bartlett-Hann window", output, response_options, true);

    // Generate a Bohman window function and save the plot
    output = window_bohman(output.size());
    svg::save_plot("window_bohman.svg", "Bohman window", output, response_options, true);

    // Generate a Lanczos window function and save the plot
    output = window_lanczos(output.size());
    svg::save_plot("window_lanczos.svg", "Lanczos window", output, response_options, true);

    // Generate a Flat top window function and save the plot
    output = window_flattop(output.size());
    svg::save_plot("window_flattop.svg", "Flat top window", output, response_options, true);

    // Generate a Kaiser window function with a beta value of 2.5 and save the plot
    output = window_kaiser(output.size(), 2.5);
    svg::save_plot("window_kaiser.svg", "Kaiser window", output, response_options, true);

    // Generate a Planck-taper window function with an epsilon value of 0.1 and save the plot
    output = window_planck_taper(output.size(), 0.1);
    svg::save_plot("window_planck_taper.svg", "Planck-taper window", output, response_options, true);

    println("SVG plots have been saved to the current directory");

    return 0;
}
