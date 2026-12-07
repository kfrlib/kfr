# Plotting DSP data

KFR provides a dependency-free C++ SVG renderer in `<kfr/io/svg_plot.hpp>`, also included by `<kfr/io.hpp>`. It writes SVG files directly without external rendering dependencies.

## Plot a sample sequence

Use `svg::Plot` for one or more numeric series. Each series contains `(x, y)` points, and the renderer chooses sensible axis limits and tick marks unless limits are set in `svg::PlotOptions`.

```c++
|||#include <kfr/dsp.hpp>
|||#include <kfr/io.hpp>
|||#include <vector>
|||using namespace kfr;
|||TEST_CASE("audio_io/plot.md/sample plot")
|||{
const std::vector<svg::Point> points = { { 0.0, 0.0 }, { 1.0, 1.0 }, { 2.0, 0.5 }, { 3.0, -0.5 } };
svg::PlotOptions options;
options.title = "Signal";
options.x_label = "Samples";
options.y_label = "Amplitude";
svg::Plot plot(options);
plot.add_series({ "", points, "#0072bd", true });
plot.save_svg("../svg/signal.svg");
|||CHECK(points.size() == 4);
|||}
```

`save_svg(path)` creates missing parent directories. `write_svg(stream)` is available when the output should be handled by the caller.

## Plot a frequency response

`svg::Figure::add_frequency_response` computes an FFT-based magnitude response from a sample container. Options control FFT size, sample rate, normalized or logarithmic frequency, phase, and magnitude limits.

```c++
|||#include <kfr/io.hpp>
|||#include <kfr/dsp.hpp>
|||using namespace kfr;
|||TEST_CASE("audio_io/plot.md/frequency response")
|||{
const auto sections = iir_params{ biquad_lowpass<float>(1000.0f / 48000.0f, 0.707f) };
univector<float, 1024> response = iir(unitimpulse(), sections);

svg::FrequencyResponseOptions options;
options.fft_size = 2048;
options.logarithmic_frequency = true;
options.include_phase = true;
options.magnitude_min = -160.0;
options.magnitude_max = 10.0;
svg::Figure figure;
figure.add_frequency_response(response, options);
figure.save_svg("../svg/lowpass_response.svg");
|||CHECK(response.size() == 1024);
|||}
```

For a compact version that includes the sample plot, use `svg::save_plot(path, title, samples, options)`. It accepts an optional `FrequencyResponseOptions` value and can mark the sample points:

```c++
|||#include <kfr/dsp.hpp>
|||#include <kfr/io.hpp>
|||using namespace kfr;
|||TEST_CASE("audio_io/plot.md/window sample plot")
|||{
univector<float, 64> window = window_hann(64);
svg::FrequencyResponseOptions options;
options.fft_size = 1024;
options.normalized_frequency = true;
svg::save_plot("../svg/window_hann.svg", "Hann window", window, options, true);
|||CHECK(window.size() == 64);
|||}
```

The `svg::Spectrogram` class writes a matrix of values with a color scale. Supply the matrix and its time, frequency, and value ranges with `svg::SpectrogramOptions`.

See the [window](../dsp/examples/window_gallery.md), [FIR](../dsp/examples/fir_gallery.md), and [IIR](../dsp/examples/iir_gallery.md) galleries for complete examples.
