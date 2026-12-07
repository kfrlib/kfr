# Installation

This guide describes the four supported ways to acquire and integrate KFR:

1. download a prebuilt package from [GitHub Releases](https://github.com/kfrlib/kfr/releases),
2. build and install KFR from source, or
3. add the KFR source tree directly to an existing CMake project with `add_subdirectory`, or
4. download and configure KFR as part of the build with CMake `FetchContent`.

Downloaded packages and source-built installations are consumed with CMake
`find_package`. Use `add_subdirectory` or `FetchContent` when KFR should be
configured and built as part of your own project.

## Support

KFR is tested and supported on the following systems and architectures:

**OS** • Windows • Linux • macOS • iOS • Android • WebAssembly (Emscripten)

**CPU** • x86 • x86_64 • ARM • ARM64 (AArch64) • RISC-V (RV64)

**x86 extensions** • SSE2 • SSE3 • SSSE3 • SSE4.1 • SSE4.2 • AVX • AVX2 • FMA • AVX512

**ARM extensions** • NEON (a.k.a. AdvSIMD)

**RISC-V extensions** • RVV (Vector)

**Compiler** • GCC 11+ • Clang 16+ • MSVC 2022 (19.30+)+ • Xcode 13+

Since KFR 7.1, KFR supports Clang, GCC, and MSVC. DFT can be slower with MSVC
2022, while MSVC 2026 generally provides good performance. Use Clang or GCC
when maximum performance is required. GCC and Clang support the ARM, AArch64,
and RISC-V targets listed above; non-x86 builds use a single explicitly
selected architecture rather than runtime multiarchitecture dispatch.

KFR itself and applications using it require C++20. Other operating systems,
compilers, and CPUs may work but are not part of the regular test matrix.

Emscripten builds support WebAssembly (`wasm` and `wasm64`), but do not use
multiarchitecture runtime dispatch.

## Prerequisites

* CMake 3.16 or newer
* A C++20-capable compiler
* Ninja is recommended when building KFR from source

Clang is recommended for the best KFR performance. See [Clang](clang.md) for
setup guidance.

## Choose an acquisition route

| Route | Choose it when | How the application consumes KFR |
| --- | --- | --- |
| [GitHub Releases package](#download-a-github-releases-package) | You need a tested binary for a supported platform and architecture. | `find_package(KFR CONFIG REQUIRED)` |
| [Build from source](#build-and-install-from-source) | You need a different compiler, architecture, feature set, build type, or local modifications. | `find_package(KFR CONFIG REQUIRED)` |
| [Include the source tree](#include-kfr-with-add_subdirectory) | KFR is part of the same CMake build and should use that build's configuration. | `add_subdirectory`, then link KFR targets |
| [Fetch KFR with FetchContent](#fetch-kfr-with-fetchcontent) | KFR is not checked out locally and should be downloaded and configured as part of the build. | `FetchContent_MakeAvailable`, then link KFR targets |

Prebuilt release packages are produced for the architectures exercised by the
release workflow, including Windows x86/x86_64/ARM64, Linux x86_64/ARM/ARM64/
RISC-V, macOS x86_64/ARM64/universal, and Android ABIs. Choose the package that
matches both the target operating system and architecture. A package built for
one platform, ABI, compiler runtime, or CPU architecture cannot be reused for
another.

For x86 prebuilt packages, the AVX-512 runtime-dispatch variant is included only
in 64-bit builds. Due to the 32-bit architectural limit of eight ZMM registers,
AVX-512 has limited practical value there, so 32-bit x86 builds include
runtime-dispatch variants only through AVX2.

## Download a GitHub Releases package

1. Open [GitHub Releases](https://github.com/kfrlib/kfr/releases) and download
   the archive for the required platform and architecture.
2. Extract it to a stable directory, referred to below as `<kfr-prefix>`.
3. Configure your application with `CMAKE_PREFIX_PATH` set to that directory.

For example, given this layout:

```text
<kfr-prefix>
├── include/kfr/
├── lib/
│   ├── cmake/kfr/KFRConfig.cmake
│   ├── kfr_dsp...
│   ├── kfr_dft...
│   ├── kfr_io...
│   └── kfr_audio...
└── lib/debug/                 # present when debug libraries are packaged
```

configure an application as follows:

```shell
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/kfr-prefix
cmake --build build
```

On Windows, pass a quoted native path when it contains spaces, for example
`-DCMAKE_PREFIX_PATH="C:/Libraries/kfr"`.

> [!note]
> `CMAKE_PREFIX_PATH` is the **installation prefix**, not the `lib/cmake/kfr`
> subdirectory. If setting it is inconvenient, set `KFR_DIR` directly to
> `<kfr-prefix>/lib/cmake/kfr`, the directory containing `KFRConfig.cmake`.

Release packages contain headers, CMake package metadata, and the libraries
that were enabled for that release build. They are intended for use with a
matching target platform; they are not a substitute for a cross-compilation
toolchain.

### iOS: `kfr-xcframework-*` package

iOS releases additionally include a `kfr.xcframework`, combining arm64 device
and arm64/x86_64 simulator slices of `kfr_dsp`, `kfr_dft`, `kfr_io`, and
`kfr_audio` merged into a single static `libkfr.a` per platform with
`libtool -static`. Use it directly from Xcode (add it under **Frameworks,
Libraries, and Embedded Content**) or from CMake with a multi-config Xcode
generator:

```cmake
add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE /path/to/kfr.xcframework)
```

This only works with `-GXcode`; other generators do not understand
`.xcframework` paths passed to `target_link_libraries`.

> [!warning]
> Because `libtool -static` merges the module libraries into a single
> archive, the result is a plain file path, not a CMake (imported) target. It
> therefore carries none of the usage requirements (include directories,
> transitive link libraries) that `find_package(KFR CONFIG)` provides. In
> particular, `kfr_audio` requires `AudioToolbox.framework` on Apple
> platforms (see `src/audio/CMakeLists.txt`), but that requirement is **not**
> propagated by the xcframework. If your application uses `kfr_audio`
> functionality, add the framework yourself:
>
> ```cmake
> target_link_libraries(my_app PRIVATE /path/to/kfr.xcframework "-framework AudioToolbox")
> ```
>
> The `kfr-xcframework-*` package also only contains a Release build (no
> Debug slice), and does not include FLAC/ALAC codec support, since those are
> not currently enabled for the iOS release builds. For Debug libraries, or
> for a package that preserves `find_package(KFR CONFIG)` usage requirements
> (including the `AudioToolbox.framework` dependency), use the separate
> `kfr-ios-iphoneos-*`/`kfr-ios-iphonesimulator-*` packages or build from
> source for iOS instead, as described below.

## Build and install from source

Building from source is the right choice for custom CPU targets, cross builds,
different compilers, optional modules, or changes to KFR itself. Clone the
repository, then configure separate Release and Debug build directories into a
single installation prefix:

```shell
git clone https://github.com/kfrlib/kfr.git
cd kfr

cmake -S . -B build-release -GNinja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/path/to/kfr-prefix \
  -DCMAKE_CXX_COMPILER=path/to/clang++
cmake --build build-release
cmake --install build-release

cmake -S . -B build-debug -GNinja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_INSTALL_PREFIX=/path/to/kfr-prefix \
  -DCMAKE_CXX_COMPILER=path/to/clang++
cmake --build build-debug
cmake --install build-debug
```

On multi-configuration generators such as Visual Studio or Xcode, configure
once and select the configuration while building and installing:

```shell
cmake -S . -B build -G "Visual Studio 17 2022" \
  -DCMAKE_INSTALL_PREFIX=C:/Libraries/kfr
cmake --build build --config Release
cmake --install build --config Release
cmake --build build --config Debug
cmake --install build --config Debug
```

Installing both configurations places Release libraries in `lib` and Debug
libraries in `lib/debug`. This lets CMake select the appropriate library when
your project is built in either configuration.

### Configure modules and dependencies

KFR's header-only core is always available. The following CMake options control
the optional compiled modules:

| Option | Default | Target when enabled | Purpose |
| --- | --- | --- | --- |
| `KFR_ENABLE_DSP` | `ON` | `kfr_dsp` | Filters, resampling, and other DSP algorithms. |
| `KFR_ENABLE_DFT` | `ON` | `kfr_dft` | DFT, FFT, convolution, and related algorithms. Supported with Clang, GCC, and MSVC since KFR 7.1. |
| `KFR_ENABLE_IO` | `ON` | `kfr_io` | File and data I/O facilities. |
| `KFR_ENABLE_AUDIO` | `ON` | `kfr_audio` | Audio file and audio-processing support. Requires both DSP and I/O. |
| `KFR_ENABLE_CAPI_BUILD` | `OFF` | `kfr_capi` | Build the C API shared library; this also requires DFT. |

Pass options while configuring, for example:

```shell
cmake -S . -B build-release -GNinja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/path/to/kfr-prefix \
  -DKFR_ENABLE_DFT=ON \
  -DKFR_ENABLE_AUDIO=OFF
```

`kfr_audio` enables FLAC and ALAC support when the corresponding libraries are
discoverable at configure time. The release workflows install FLAC through
vcpkg and pass its installed directory through `CMAKE_PREFIX_PATH`; use the
same pattern for source builds that need FLAC. The installed package records
enabled audio-codec support and links the bundled codec libraries from its
prefix where applicable.

The DSP module enables elliptic filter support through standalone Boost.Math by
default and obtains it with CMake `FetchContent`. For an offline or restricted
build, disable it with `-DKFR_USE_BOOST_MATH=OFF`, or provide Boost yourself and
enable `-DKFR_USE_BOOST=ON`.

KFR selects a CPU architecture through `KFR_ARCH`. `target` uses the target
machine's native/default settings; values such as `sse2`, `avx2`, and `avx512`
are useful for controlled x86 deployments. Cross-compilation additionally
requires the appropriate CMake toolchain file. The project CI contains working
examples for ARM, AArch64, RISC-V, Android, iOS, Windows ARM64, and macOS
universal builds.

## Consume an installed KFR package with `find_package`

Both downloaded packages and source-built prefixes export a CMake config
package. Its configuration file is:

```text
<kfr-prefix>/lib/cmake/kfr/KFRConfig.cmake
```

In your application's `CMakeLists.txt`, locate KFR in config mode and link only
the targets that provide the headers and functionality you use:

```cmake
cmake_minimum_required(VERSION 3.16)
project(my_app LANGUAGES CXX)

find_package(KFR CONFIG REQUIRED)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE kfr kfr_dsp kfr_dft)
```

`find_package` imports the following targets when the corresponding module was
enabled in the installation:

* `kfr` — the header-only core target. It supplies KFR's public include path
  (`<kfr-prefix>/include`), requests C++20, and carries required platform
  compile/link settings.
* `kfr_dsp` — DSP algorithms. Link it for `<kfr/dsp.hpp>`.
* `kfr_dft` — DFT, FFT, and convolution algorithms. Link it for
  `<kfr/dft.hpp>`.
* `kfr_io` — file/data I/O. Link it for `<kfr/io.hpp>`.
* `kfr_audio` — audio support. Link it for `<kfr/audio.hpp>`; its dependency on
  `kfr_io` and `kfr_dsp` is transitive.
* `kfr_capi` — the optional shared C API library, when it was built and
  installed.

Do not add KFR's include directory manually and do not write library file paths
by hand. Linking the imported targets supplies the correct include directories,
compiler requirements, transitive libraries, and Debug/Release library choice.
For example, an application that only needs container and math facilities can
link `kfr` alone:

```cmake
target_link_libraries(my_app PRIVATE kfr)
```

> [!important]
> The optional modules are selected when **KFR is built**. They are not CMake
> `find_package` components, so `find_package(KFR COMPONENTS dft)` does not
> enable or download them. Ensure the required target exists in the package you
> installed, then link that target. Rebuild KFR with the relevant
> `KFR_ENABLE_*` option when it does not.

To verify integration, configure a small project with
`-DCMAKE_PREFIX_PATH=<kfr-prefix>`. The KFR repository also includes complete
consumer examples in `tests/usage-config` and `tests/usage-manual`.

## Include KFR with `add_subdirectory`

Use this route when the KFR checkout is present inside your source tree (for
example as a Git submodule) or next to it. KFR is configured in the same CMake
run as your project, so the targets are immediately available and no install
step or `find_package` call is needed.

```cmake
cmake_minimum_required(VERSION 3.16)
project(my_app LANGUAGES CXX)

# Configure KFR before adding it when non-default modules are needed.
set(KFR_ENABLE_DFT ON CACHE BOOL "" FORCE)
set(KFR_ENABLE_AUDIO OFF CACHE BOOL "" FORCE)

add_subdirectory(external/kfr)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE kfr kfr_dsp kfr_dft)
```

The target names, module relationships, and header conventions are the same as
for an installed package. Link `kfr` for the core headers and the optional
targets required by the public headers used by your application. CMake
propagates KFR's source-tree include path and C++20 requirement automatically.

Set KFR options before `add_subdirectory`; cache entries created afterward may
be too late because KFR has already configured its targets. Usually KFR tests
are disabled in a parent build. If you enable them, examples are enabled by
default; set `-DENABLE_EXAMPLES=OFF` when they are not wanted.

These standalone examples use only KFR core headers and the C++ standard
library. Each prints its results and exits nonzero if a check fails:

| Build target | What it shows |
| --- | --- |
| [`tone_expression_mixing`](https://github.com/kfrlib/kfr/blob/main/examples/tone_expression_mixing.cpp) | Mix two lazy tone expressions into one output buffer and compare with a scalar reference. |
| [`buffer_slices_and_level_statistics`](https://github.com/kfrlib/kfr/blob/main/examples/buffer_slices_and_level_statistics.cpp) | Compare a borrowed slice with an owning copy, then measure mean, RMS, and peak. |
| [`tensor_layout_and_transposition`](https://github.com/kfrlib/kfr/blob/main/examples/tensor_layout_and_transposition.cpp) | Reshape a 3D grid, transpose its axes as a view, and copy it to contiguous storage. |
| [`pcm_gain_and_peak`](https://github.com/kfrlib/kfr/blob/main/examples/pcm_gain_and_peak.cpp) | Apply gain with PCM16 saturation, handle a partial SIMD block, and check peak magnitude against a scalar reference. |

The signal generation and stateful DSP examples also synthesize their own input;
no audio files, plotting tools, or FFT library are required.

| Build target | What it shows |
| --- | --- |
| [`oscillator_phase_continuity`](https://github.com/kfrlib/kfr/blob/main/examples/oscillator_phase_continuity.cpp) | Carry oscillator phase across uneven blocks with changing frequencies. |
| [`goertzel_tone_detection`](https://github.com/kfrlib/kfr/blob/main/examples/goertzel_tone_detection.cpp) | Measure the target bin for a matching tone and an off-target control. |
| [`audio_delay_and_dc_removal`](https://github.com/kfrlib/kfr/blob/main/examples/audio_delay_and_dc_removal.cpp) | Verify an exact sample delay and measure DC after filter startup. |
| [`blockwise_filter_state`](https://github.com/kfrlib/kfr/blob/main/examples/blockwise_filter_state.cpp) | Initialize FIR and IIR state before processing blocks, then compare impulse responses and tone gains. |
| [`audio_mixdown_and_soft_clipping`](https://github.com/kfrlib/kfr/blob/main/examples/audio_mixdown_and_soft_clipping.cpp) | Compare stereo summing, averaging, phase cancellation, and soft clipping. |
| [`loudness_and_weighting`](https://github.com/kfrlib/kfr/blob/main/examples/loudness_and_weighting.cpp) | Compare peak dBFS and integrated LUFS, then calculate A-weighting gains separately. |

Build the targets by name, or run their `example_`-prefixed tests through CTest.
The streaming examples initialize persistent state and buffers before processing blocks.

The `spectrogram` tool is available when audio and DFT support are enabled:

```sh
spectrogram "input.wav" 1200x600 4096 hann
```

It writes `input.tga` next to the input file, replacing any existing output.
Time runs left to right, and frequency runs from DC at the bottom to Nyquist
at the top on a linear axis. Each bin uses the strongest channel. Magnitudes
from −120 to 0 dBFS map from black through red and yellow to white. Supported
windows are `rectangular`, `hann`, `hamming`, `blackman`, `blackman_harris`, and
`flattop`.

## Fetch KFR with `FetchContent`

Use CMake's `FetchContent` module when KFR is not already present in your
source tree. CMake downloads KFR while configuring your project, then adds it
to the same build in the same way as `add_subdirectory`.

```cmake
cmake_minimum_required(VERSION 3.16)
project(your_app LANGUAGES CXX)

include(FetchContent)

FetchContent_Declare(
  kfr
  GIT_REPOSITORY https://github.com/kfrlib/kfr.git
  GIT_TAG        main
  GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(kfr)

add_executable(your_app main.cpp)
target_compile_features(your_app PRIVATE cxx_std_20)
target_link_libraries(your_app PRIVATE kfr)
```

The example tracks the latest development version on `main`. For reproducible
builds, use a released version tag instead, such as `GIT_TAG 7.0.1`.

`FetchContent_MakeAvailable` makes the same KFR targets available as
`add_subdirectory`. Link optional targets such as `kfr_dsp` or `kfr_dft` when
your application uses their corresponding public headers. Set any KFR options
before `FetchContent_MakeAvailable`, since it configures KFR immediately.

## Next steps

* [Introduction](../index.md) provides an overview and first examples.
* [Basics](basics.md) explains `univector`, `vec`, and the core
  API.
* [How to apply Fast Fourier Transform](../dft/dft.md) covers the DFT module.
* [FIR filters](../dsp/fir.md) and
  [Biquad filters](../dsp/bq.md) introduce common DSP workflows.
