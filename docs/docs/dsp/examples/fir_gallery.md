# FIR filters code & examples

The examples below use [expression handles](../../expressions/handle.md) (`expression_handle` / `to_handle`)
to pass window functions to the FIR design routines.

## Bandpass, 127, Kaiser 

Code
```c++ linenums="1"
|||#include <kfr/dsp.hpp>
|||#include <kfr/io/svg_plot.hpp>
|||using namespace kfr;
|||
svg::FrequencyResponseOptions response_options = [] {
    svg::FrequencyResponseOptions options;
    options.fft_size = 1024;
    options.logarithmic_frequency = true;
    options.include_phase = true;
    options.phase_argument_auto = true;
    options.magnitude_min = -160.0;
    options.magnitude_max = 10.0;
    return options;
}();
|||
|||TEST_CASE("dsp/examples/fir_gallery.md/bandpass Kaiser")
|||{
univector<fbase, 127> taps127;
expression_handle<fbase> kaiser = to_handle(window_kaiser(taps127.size(), 3.0));

// Fill taps127 with the band pass FIR filter coefficients using kaiser window and cutoff=0.2 and 0.4
fir_bandpass(taps127, 0.2, 0.4, kaiser, true);
|||CHECK(taps127.size() == 127);
|||CHECK(taps127[63] > fbase(0));
||||||||||||
svg::save_plot("fir_bandpass_kaiser.svg", "127-point bandpass FIR, Kaiser window (alpha=3.0)", taps127,
               response_options);
||||||||||||
|||}
```
Result

![fir_bandpass_kaiser.svg](../../img/fir_bandpass_kaiser.svg)

## Bandstop, 127, Kaiser

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/fir_gallery.md/bandstop Kaiser")
|||{
univector<fbase, 127> taps127;
expression_handle<fbase> kaiser = to_handle(window_kaiser(taps127.size(), 3.0));

// Fill taps127 with the band stop FIR filter coefficients using kaiser window and cutoff=0.2 and 0.4
fir_bandstop(taps127, 0.2, 0.4, kaiser, true);
|||CHECK(taps127.size() == 127);
|||CHECK(taps127[63] > fbase(0));
||||||||||||
svg::save_plot("fir_bandstop_kaiser.svg", "127-point bandstop FIR, Kaiser window (alpha=3.0)", taps127,
               response_options);
||||||||||||
|||}
```
Result

![fir_bandstop_kaiser.svg](../../img/fir_bandstop_kaiser.svg)

## Highpass, 127, Kaiser

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/fir_gallery.md/highpass Kaiser")
|||{
univector<fbase, 127> taps127;
expression_handle<fbase> kaiser = to_handle(window_kaiser(taps127.size(), 3.0));

// Fill taps127 with the high pass FIR filter coefficients using kaiser window and cutoff=0.2
fir_highpass(taps127, 0.2, kaiser, true);
|||CHECK(taps127.size() == 127);
|||CHECK(taps127[63] > fbase(0));
||||||||||||
svg::save_plot("fir_highpass_kaiser.svg", "127-point highpass FIR, Kaiser window (alpha=3.0)", taps127,
               response_options);
||||||||||||
|||}
```
Result

![fir_highpass_kaiser.svg](../../img/fir_highpass_kaiser.svg)

## Lowpass, 8192, Blackman-Harris

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/fir_gallery.md/long lowpass Blackman-Harris")
|||{
univector<fbase, 8191> taps8191;
expression_handle<fbase> blackman_harris = to_handle(window_blackman_harris(taps8191.size()));

// Fill taps8191 with the low pass FIR filter coefficients using blackman harris window and cutoff=0.15
fir_lowpass(taps8191, 0.15, blackman_harris, true);

// Plot filter, frequency and impulse response (phase_argument_auto compensates the (N-1)/2 delay)
response_options.fft_size = 16384;
|||CHECK(taps8191.size() == 8191);
|||CHECK(taps8191[4095] > fbase(0));
||||||||||||
svg::save_plot("fir_lowpass_blackman.svg", "8191-point lowpass FIR, Blackman-Harris window", taps8191,
               response_options);
||||||||||||
|||}
```
Result

![fir_lowpass_blackman.svg](../../img/fir_lowpass_blackman.svg)

## Lowpass, 15, Hann

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/fir_gallery.md/short lowpass Hann")
|||{
univector<fbase, 15> taps15;
expression_handle<fbase> hann = to_handle(window_hann(taps15.size()));

// Fill taps15 with the low pass FIR filter coefficients using hann window and cutoff=0.15
fir_lowpass(taps15, 0.15, hann, true);
|||CHECK(taps15.size() == 15);
|||CHECK(taps15[7] > fbase(0));
||||||||||||
svg::save_plot("fir_lowpass_hann.svg", "15-point lowpass FIR, Hann window", taps15, response_options);
||||||||||||
|||}
```
Result
![fir_lowpass_hann.svg](../../img/fir_lowpass_hann.svg)

## Lowpass, 127, Kaiser

Code

```c++ linenums="1"
|||TEST_CASE("dsp/examples/fir_gallery.md/lowpass Kaiser")
|||{
univector<fbase, 127> taps127;
expression_handle<fbase> kaiser = to_handle(window_kaiser(taps127.size(), 3.0));

// Fill taps127 with the low pass FIR filter coefficients using kaiser window and cutoff=0.2
fir_lowpass(taps127, 0.2, kaiser, true);
|||CHECK(taps127.size() == 127);
|||CHECK(taps127[63] > fbase(0));
||||||||||||
svg::save_plot("fir_lowpass_kaiser.svg", "127-point lowpass FIR, Kaiser window (alpha=3.0)", taps127,
               response_options);
||||||||||||
|||}
```
Result
![fir_lowpass_kaiser.svg](../../img/fir_lowpass_kaiser.svg)

## Bandstop, 127, Kaiser (using `filter_fir<>`)

```c++ linenums="1"
|||TEST_CASE("dsp/examples/fir_gallery.md/bandstop filter_fir")
|||{
univector<fbase, 127> taps127;
expression_handle<fbase> kaiser = to_handle(window_kaiser(taps127.size(), 3.0));
fir_bandstop(taps127, 0.2, 0.4, kaiser, true);
// Initialize FIR filter with float input/output and fbase taps
filter_fir<fbase, float> fir_filter(taps127);

// Apply to univector, static array, data by pointer or anything
|||univector<float> noise = truncate(gen_random_range<float>(-1.0f, 1.0f), 512);
univector<float> filtered_noise;
fir_filter.apply(filtered_noise, noise);

// Plot results
svg::FrequencyResponseOptions response_options;
response_options.fft_size = 512;
response_options.divide_by_input_size = true;
|||CHECK(filtered_noise.size() == noise.size());
||||||||||||
svg::save_plot("filtered_noise.svg", "Filtered noise", filtered_noise, response_options);
||||||||||||
|||}
```

Result
![filtered_noise.svg](../../img/filtered_noise.svg)

## Bandpass, 127, Kaiser (using `filter_fir<>`)

```c++ linenums="1"
|||TEST_CASE("dsp/examples/fir_gallery.md/bandpass filter_fir")
|||{
univector<fbase, 127> taps127;
expression_handle<fbase> kaiser = to_handle(window_kaiser(taps127.size(), 3.0));
fir_bandpass(taps127, 0.2, 0.4, kaiser, true);
// Initialize FIR filter with float input/output and fbase taps
filter_fir<fbase, float> fir_filter(taps127);

// Apply to univector, static array, data by pointer or anything
|||univector<float> noise = truncate(gen_random_range<float>(-1.0f, 1.0f), 512);
univector<float> filtered_noise2;
fir_filter.apply(filtered_noise2, noise);

// Plot results
svg::FrequencyResponseOptions response_options;
response_options.fft_size = 512;
response_options.divide_by_input_size = true;
|||CHECK(filtered_noise2.size() == noise.size());
||||||||||||
svg::save_plot("filtered_noise2.svg", "Filtered noise 2", filtered_noise2, response_options);
||||||||||||
|||}
```

Result
![filtered_noise.svg](../../img/filtered_noise2.svg)
