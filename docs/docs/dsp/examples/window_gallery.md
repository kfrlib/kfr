# Window functions code & examples

## Table of Contents

* [Hann window](#hann-window)
* [Hamming window](#hamming-window)
* [Blackman window](#blackman-window)
* [Blackman-Harris window](#blackman-harris-window)
* [Gaussian window](#gaussian-window)
* [Triangular window](#triangular-window)
* [Bartlett window](#bartlett-window)
* [Cosine window](#cosine-window)
* [Cosine window (numpy compatible)](#cosine-window-numpy-compatible)
* [Bartlett-Hann window](#bartlett-hann-window)
* [Bohman window](#bohman-window)
* [Lanczos window](#lanczos-window)
* [Flat top window](#flat-top-window)
* [Kaiser window](#kaiser-window)

## Hann window

Code
```c++ linenums="1"
|||#include <kfr/dsp.hpp>
|||#include <kfr/io/svg_plot.hpp>
|||using namespace kfr;
|||
|||svg::FrequencyResponseOptions response_options = [] {
|||    svg::FrequencyResponseOptions options;
|||    options.fft_size = 1024;
|||    options.normalized_frequency = true;
|||    options.magnitude_min = -180.0;
|||    options.magnitude_max = 40.0;
|||    return options;
|||}();
|||
|||TEST_CASE("dsp/examples/window_gallery.md/Hann")
|||{
univector<fbase, 64> output;

output = window_hann(output.size());
|||CHECK(output[32] > output[0]);
||||||||||
svg::save_plot("window_hann.svg", "Hann window", output, response_options, true);
||||||||||
|||}
```
Result
![window_hann](../../img/window_hann.svg)

## Hamming window

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/window_gallery.md/Hamming")
|||{
univector<fbase, 64> output;

output = window_hamming(output.size());
|||CHECK(output[32] > output[0]);
||||||||||
svg::save_plot("window_hamming.svg", "Hamming window", output, response_options, true);
||||||||||
|||}
```
Result
![window_hamming](../../img/window_hamming.svg)

## Blackman window

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/window_gallery.md/Blackman")
|||{
univector<fbase, 64> output;

output = window_blackman(output.size());
|||CHECK(output[32] > output[0]);
||||||||||
svg::save_plot("window_blackman.svg", "Blackman window", output, response_options, true);
||||||||||
|||}
```
Result
![window_blackman](../../img/window_blackman.svg)

## Blackman-Harris window

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/window_gallery.md/Blackman-Harris")
|||{
univector<fbase, 64> output;

output = window_blackman_harris(output.size());
|||CHECK(output[32] > output[0]);
||||||||||
svg::save_plot("window_blackman_harris.svg", "Blackman-Harris window", output, response_options, true);
||||||||||
|||}
```
Result
![window_blackman_harris](../../img/window_blackman_harris.svg)

## Gaussian window

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/window_gallery.md/Gaussian")
|||{
univector<fbase, 64> output;

output = window_gaussian(output.size());
|||CHECK(output[32] > output[0]);
||||||||||
svg::save_plot("window_gaussian.svg", "Gaussian window", output, response_options, true);
||||||||||
|||}
```
Result
![window_gaussian](../../img/window_gaussian.svg)

## Triangular window

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/window_gallery.md/Triangular")
|||{
univector<fbase, 64> output;

output = window_triangular(output.size());
|||CHECK(output[32] > output[0]);
||||||||||
svg::save_plot("window_triangular.svg", "Triangular window", output, response_options, true);
||||||||||
|||}
```
Result
![window_triangular](../../img/window_triangular.svg)

## Bartlett window

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/window_gallery.md/Bartlett")
|||{
univector<fbase, 64> output;

output = window_bartlett(output.size());
|||CHECK(output[32] > output[0]);
||||||||||
svg::save_plot("window_bartlett.svg", "Bartlett window", output, response_options, true);
||||||||||
|||}
```
Result
![window_bartlett](../../img/window_bartlett.svg)

## Cosine window

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/window_gallery.md/Cosine")
|||{
univector<fbase, 64> output;

output = window_cosine(output.size());
|||CHECK(output[32] > output[0]);
||||||||||
svg::save_plot("window_cosine.svg", "Cosine window", output, response_options, true);
||||||||||
|||}
```
Result
![window_cosine](../../img/window_cosine.svg)

## Cosine window (numpy compatible)

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/window_gallery.md/Cosine NumPy")
|||{
univector<fbase, 64> output;

output = window_cosine_np(output.size());
|||CHECK(output[32] > output[0]);
||||||||||
svg::save_plot("window_cosine_np.svg", "Cosine window (numpy compatible)", output, response_options, true);
||||||||||
|||}
```
Result
![window_cosine_np](../../img/window_cosine_np.svg)

## Bartlett-Hann window

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/window_gallery.md/Bartlett-Hann")
|||{
univector<fbase, 64> output;

output = window_bartlett_hann(output.size());
|||CHECK(output[32] > output[0]);
||||||||||
svg::save_plot("window_bartlett_hann.svg", "Bartlett-Hann window", output, response_options, true);
||||||||||
|||}
```
Result
![window_bartlett_hann](../../img/window_bartlett_hann.svg)

## Bohman window

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/window_gallery.md/Bohman")
|||{
univector<fbase, 64> output;

output = window_bohman(output.size());
|||CHECK(output[32] > output[0]);
||||||||||
svg::save_plot("window_bohman.svg", "Bohman window", output, response_options, true);
||||||||||
|||}
```
Result
![window_bohman](../../img/window_bohman.svg)

## Lanczos window

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/window_gallery.md/Lanczos")
|||{
univector<fbase, 64> output;

output = window_lanczos(output.size());
|||CHECK(output[32] > output[0]);
||||||||||
svg::save_plot("window_lanczos.svg", "Lanczos window", output, response_options, true);
||||||||||
|||}
```
Result
![window_lanczos](../../img/window_lanczos.svg)

## Flat top window

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/window_gallery.md/Flat top")
|||{
univector<fbase, 64> output;

output = window_flattop(output.size());
|||CHECK(output[32] > output[0]);
||||||||||
svg::save_plot("window_flattop.svg", "Flat top window", output, response_options, true);
||||||||||
|||}
```
Result
![window_flattop](../../img/window_flattop.svg)

## Kaiser window

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/window_gallery.md/Kaiser")
|||{
univector<fbase, 64> output;

output = window_kaiser(output.size(), 2.5);
|||CHECK(output[32] > output[0]);
||||||||||
svg::save_plot("window_kaiser.svg", "Kaiser window", output, response_options, true);
||||||||||
|||}
```
Result
![window_kaiser](../../img/window_kaiser.svg)
