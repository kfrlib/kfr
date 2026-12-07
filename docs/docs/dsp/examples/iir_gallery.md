# IIR filters code & examples

## Table of Contents

* [24th-order Bessel filter, lowpass 1khz](#24th-order-bessel-filter-lowpass-1khz)
* [12th-order Bessel filter, lowpass 1khz](#12th-order-bessel-filter-lowpass-1khz)
* [6th-order Bessel filter, lowpass 1khz](#6th-order-bessel-filter-lowpass-1khz)
* [24th-order Butterworth filter, lowpass 1khz](#24th-order-butterworth-filter-lowpass-1khz)
* [12th-order Butterworth filter, lowpass 1khz](#12th-order-butterworth-filter-lowpass-1khz)
* [12th-order Butterworth filter, highpass 1khz](#12th-order-butterworth-filter-highpass-1khz)
* [12th-order Butterworth filter, bandpass](#12th-order-butterworth-filter-bandpass)
* [12th-order Butterworth filter, bandstop](#12th-order-butterworth-filter-bandstop)
* [4th-order Butterworth filter, bandpass](#4th-order-butterworth-filter-bandpass)
* [8th-order Chebyshev type I filter, lowpass](#8th-order-chebyshev-type-i-filter-lowpass)
* [8th-order Chebyshev type II filter, lowpass](#8th-order-chebyshev-type-ii-filter-lowpass)
* [10th-order Elliptic filter, lowpass](#10th-order-elliptic-filter-lowpass)

## 24th-order Bessel filter, lowpass 1khz

Code
```c++ linenums="1"
|||#include <kfr/dsp.hpp>
|||#include <kfr/io/svg_plot.hpp>
|||using namespace kfr;
|||
svg::FrequencyResponseOptions response_options = [] {
    svg::FrequencyResponseOptions options;
    options.fft_size = 8192;
    options.logarithmic_frequency = true;
    options.include_phase = true;
    options.magnitude_min = -160.0;
    options.magnitude_max = 10.0;
    return options;
}();
|||
|||TEST_CASE("dsp/examples/iir_gallery.md/24th-order Bessel lowpass")
|||{
univector<fbase, 1024> output;

zpk filt              = iir_lowpass(bessel(24), 1000, 48000);
iir_params<fbase> bqs = to_sos<fbase>(filt);
output                = iir(unitimpulse(), bqs);
|||CHECK(output.size() == 1024);
|||CHECK(output[0] != fbase(0));
||||||||||
svg::save_plot("bessel_lowpass24.svg", "24th-order Bessel filter, lowpass 1 kHz", output, response_options);
||||||||||
|||}
```
Result

![bessel_lowpass24](../../img/bessel_lowpass24.svg)


## 12th-order Bessel filter, lowpass 1khz

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/iir_gallery.md/12th-order Bessel lowpass")
|||{
constexpr size_t maxorder = 32;
univector<fbase, 1024> output;

zpk filt              = iir_lowpass(bessel(12), 1000, 48000);
iir_params<fbase> bqs = to_sos<fbase>(filt);
output                = iir(unitimpulse(), bqs);
|||CHECK(output.size() == 1024);
|||CHECK(output[0] != fbase(0));
||||||||||
svg::save_plot("bessel_lowpass12.svg", "12th-order Bessel filter, lowpass 1 kHz", output, response_options);
||||||||||
|||}
```
Result

![bessel_lowpass12](../../img/bessel_lowpass12.svg)

## 6th-order Bessel filter, lowpass 1khz

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/iir_gallery.md/6th-order Bessel lowpass")
|||{
constexpr size_t maxorder = 32;
univector<fbase, 1024> output;

zpk filt              = iir_lowpass(bessel(6), 1000, 48000);
iir_params<fbase> bqs = to_sos<fbase>(filt);
output                = iir(unitimpulse(), bqs);
|||CHECK(output.size() == 1024);
|||CHECK(output[0] != fbase(0));
||||||||||
svg::save_plot("bessel_lowpass6.svg", "6th-order Bessel filter, lowpass 1 kHz", output, response_options);
||||||||||
|||}
```
Result

![bessel_lowpass6](../../img/bessel_lowpass6.svg)

## 24th-order Butterworth filter, lowpass 1khz

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/iir_gallery.md/24th-order Butterworth lowpass")
|||{
constexpr size_t maxorder = 32;
univector<fbase, 1024> output;

zpk filt              = iir_lowpass(butterworth(24), 1000, 48000);
iir_params<fbase> bqs = to_sos<fbase>(filt);
output                = iir(unitimpulse(), bqs);
|||CHECK(output.size() == 1024);
|||CHECK(output[0] != fbase(0));
||||||||||
svg::save_plot("butterworth_lowpass24.svg", "24th-order Butterworth filter, lowpass 1 kHz", output,
               response_options);
||||||||||
|||}
```
Result

![butterworth_lowpass24](../../img/butterworth_lowpass24.svg)


## 12th-order Butterworth filter, lowpass 1khz

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/iir_gallery.md/12th-order Butterworth lowpass")
|||{
constexpr size_t maxorder = 32;
univector<fbase, 1024> output;

zpk filt              = iir_lowpass(butterworth(12), 1000, 48000);
iir_params<fbase> bqs = to_sos<fbase>(filt);
output                = iir(unitimpulse(), bqs);
|||CHECK(output.size() == 1024);
|||CHECK(output[0] != fbase(0));
||||||||||
svg::save_plot("butterworth_lowpass12.svg", "12th-order Butterworth filter, lowpass 1 kHz", output,
               response_options);
||||||||||
|||}
```
Result 

![butterworth_lowpass12](../../img/butterworth_lowpass12.svg)

## 12th-order Butterworth filter, highpass 1khz

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/iir_gallery.md/12th-order Butterworth highpass")
|||{
constexpr size_t maxorder = 32;
univector<fbase, 1024> output;

zpk filt              = iir_highpass(butterworth(12), 1000, 48000);
iir_params<fbase> bqs = to_sos<fbase>(filt);
output                = iir(unitimpulse(), bqs);
|||CHECK(output.size() == 1024);
|||CHECK(output[0] != fbase(0));
||||||||||
svg::save_plot("butterworth_highpass12.svg", "12th-order Butterworth filter, highpass 1 kHz", output,
               response_options);
||||||||||
|||}
```
Result

![butterworth_highpass12](../../img/butterworth_highpass12.svg)

## 12th-order Butterworth filter, bandpass

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/iir_gallery.md/12th-order Butterworth bandpass")
|||{
constexpr size_t maxorder = 32;
univector<fbase, 1024> output;

zpk filt              = iir_bandpass(butterworth(12), 0.1, 0.2);
iir_params<fbase> bqs = to_sos<fbase>(filt);
output                = iir(unitimpulse(), bqs);
|||CHECK(output.size() == 1024);
|||CHECK(output[0] != fbase(0));
||||||||||
svg::save_plot("butterworth_bandpass12.svg", "12th-order Butterworth filter, bandpass", output,
               response_options);
||||||||||
|||}
```
Result

![butterworth_bandpass12](../../img/butterworth_bandpass12.svg)

## 12th-order Butterworth filter, bandstop

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/iir_gallery.md/12th-order Butterworth bandstop")
|||{
constexpr size_t maxorder = 32;
univector<fbase, 1024> output;

zpk filt              = iir_bandstop(butterworth(12), 0.1, 0.2);
iir_params<fbase> bqs = to_sos<fbase>(filt);
output                = iir(unitimpulse(), bqs);
|||CHECK(output.size() == 1024);
|||CHECK(output[0] != fbase(0));
||||||||||
svg::save_plot("butterworth_bandstop12.svg", "12th-order Butterworth filter, bandstop", output,
               response_options);
||||||||||
|||}
```
Result

![butterworth_bandstop12](../../img/butterworth_bandstop12.svg)

## 4th-order Butterworth filter, bandpass

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/iir_gallery.md/4th-order Butterworth bandpass")
|||{
constexpr size_t maxorder = 32;
univector<fbase, 1024> output;

zpk filt              = iir_bandpass(butterworth(4), 0.005, 0.9);
iir_params<fbase> bqs = to_sos<fbase>(filt);
output                = iir(unitimpulse(), bqs);
|||CHECK(output.size() == 1024);
|||CHECK(output[0] != fbase(0));
||||||||||
svg::save_plot("butterworth_bandpass4.svg", "4th-order Butterworth filter, bandpass", output,
               response_options);
||||||||||
|||}
```
Result

![butterworth_bandpass4](../../img/butterworth_bandpass4.svg)

## 8th-order Chebyshev type I filter, lowpass

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/iir_gallery.md/8th-order Chebyshev type I lowpass")
|||{
constexpr size_t maxorder = 32;
univector<fbase, 1024> output;

zpk filt              = iir_lowpass(chebyshev1(8, 2), 0.09);
iir_params<fbase> bqs = to_sos<fbase>(filt);
output                = iir(unitimpulse(), bqs);
|||CHECK(output.size() == 1024);
|||CHECK(output[0] != fbase(0));
||||||||||
svg::save_plot("chebyshev1_lowpass8.svg", "8th-order Chebyshev type I filter, lowpass", output,
               response_options);
||||||||||
|||}
```
Result

![chebyshev1_lowpass8](../../img/chebyshev1_lowpass8.svg)

## 8th-order Chebyshev type II filter, lowpass

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/iir_gallery.md/8th-order Chebyshev type II lowpass")
|||{
constexpr size_t maxorder = 32;
univector<fbase, 1024> output;

zpk filt              = iir_lowpass(chebyshev2(8, 80), 0.09);
iir_params<fbase> bqs = to_sos<fbase>(filt);
output                = iir(unitimpulse(), bqs);
|||CHECK(output.size() == 1024);
|||CHECK(output[0] != fbase(0));
||||||||||
svg::save_plot("chebyshev2_lowpass8.svg", "8th-order Chebyshev type II filter, lowpass", output,
               response_options);
||||||||||
|||}
```
Result

![chebyshev2_lowpass8](../../img/chebyshev2_lowpass8.svg)

## 10th-order Elliptic filter, lowpass

Code
```c++ linenums="1"
|||TEST_CASE("dsp/examples/iir_gallery.md/10th-order elliptic lowpass")
|||{
constexpr size_t maxorder = 32;
univector<fbase, 1024> output;

zpk filt              = iir_lowpass(elliptic(10, 2, 60), 1000, 48000);
iir_params<fbase> bqs = to_sos(filt);
output                = iir(unitimpulse(), bqs);
|||CHECK(output.size() == 1024);
|||CHECK(output[0] != fbase(0));
||||||||||
svg::save_plot("elliptic_lowpass10.svg", "10th-order Elliptic filter, lowpass", output, response_options);
||||||||||
|||}
```
Result

![elliptic_lowpass10](../../img/elliptic_lowpass10.svg)
