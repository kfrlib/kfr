/**
 * KFR (https://www.kfrlib.com)
 * Copyright (C) 2016-2026 Dan Casarin
 * See LICENSE.txt for details
 */

#include <algorithm>
#include <array>
#include <ctime>

#include <kfr/base/reduce.hpp>
#include <kfr/base/simd_expressions.hpp>
#include <kfr/base/univector.hpp>
#include <kfr/dsp/biquad.hpp>
#include <kfr/dsp/biquad_design.hpp>
#include <kfr/dsp/special.hpp>

KFR_PRAGMA_MSVC(warning(push))
KFR_PRAGMA_MSVC(warning(disable : 4305))

namespace kfr
{
inline namespace KFR_ARCH_NAME
{

TEST_CASE("biquad_allpass_design")
{
    const auto section = biquad_allpass<double>(0.25, 2.0);
    CHECK(std::abs(section.a0 - 1.0) < 1e-12);
    CHECK(std::abs(section.a1) < 1e-12);
    CHECK(std::abs(section.a2 - 0.6) < 1e-12);
    CHECK(std::abs(section.b0 - 0.6) < 1e-12);
    CHECK(std::abs(section.b1) < 1e-12);
    CHECK(std::abs(section.b2 - 1.0) < 1e-12);
}

template <typename T, typename... Ts, univector_tag Tag>
inline const univector<T, Tag>& choose_array(const univector<T, Tag>& array, const univector<Ts, Tag>&...)
{
    return array;
}

template <typename T, typename T2, typename... Ts, univector_tag Tag>
    requires(!std::is_same_v<T, T2>)
inline const univector<T, Tag>& choose_array(const univector<T2, Tag>&, const univector<Ts, Tag>&... arrays)
{
    return choose_array<T>(arrays...);
}

namespace
{
struct scalar_biquad
{
    float a1, a2, b0, b1, b2;
};

void scalar_apply(const scalar_biquad& f, float* data, size_t len)
{
    float z1 = 0, z2 = 0;
    for (size_t i = 0; i < len; ++i)
    {
        float out = f.b0 * data[i] + z1;
        z1        = f.b1 * data[i] - f.a1 * out + z2;
        z2        = f.b2 * data[i] - f.a2 * out;
        data[i]   = out;
    }
}

constexpr scalar_biquad scalar_params{ -1.407505f, 0.546649f, 0.738539f, -1.477077f, 0.738539f };
constexpr biquad_section<float> single_section{
    1.f, scalar_params.a1, scalar_params.a2, scalar_params.b0, scalar_params.b1, scalar_params.b2
};
} // namespace

TEST_CASE("iir_single_section_streaming")
{
    univector<float, 33> input;
    for (size_t i = 0; i < input.size(); ++i)
        input[i] = float(int(i % 17) - 8) / 8.f;
    auto expected = input;
    scalar_apply(scalar_params, expected.data(), expected.size());

    for (size_t chunk_size : { 1u, 3u, 16u, 17u, 33u })
    {
        INFO("chunk size = " << chunk_size);
        iir_filter<float> filter{ iir_params<float>{ single_section } };
        for (size_t pass = 0; pass < 2; ++pass)
        {
            filter.reset();
            auto actual = input;
            for (size_t offset = 0; offset < actual.size(); offset += chunk_size)
                filter.apply(actual.data() + offset, std::min(chunk_size, actual.size() - offset));
            CHECK(absmaxof(actual - expected) < 1e-6f);
        }
    }
}

TEST_CASE("iir dynamic cascade preserves initial response")
{
    const biquad_section<float> sections[] = { single_section, single_section, single_section,
                                               single_section };
    const iir_params<float> dynamic_params(sections, 4);
    const iir_params<float, 4> fixed_params(sections, 4);
    univector<float, 64> expected = unitimpulse<float>();
    for (size_t section = 0; section < 4; ++section)
        scalar_apply(scalar_params, expected.data(), expected.size());
    const univector<float, 64> fixed  = iir(unitimpulse<float>(), fixed_params);
    const univector<float, 64> actual = iir(unitimpulse<float>(), dynamic_params);
    CHECK(expected[0] != 0.f);
    CHECK(absmaxof(fixed - expected) < 1e-6f);
    CHECK(absmaxof(actual - expected) < 1e-6f);
}

TEST_CASE("iir_single_section_performance", "[.performance]")
{
    constexpr size_t size       = 100000;
    constexpr size_t iterations = 321;
    std::array<double, 3> scalar_times, iir_times;
    univector<float> input(size);
    for (size_t i = 0; i < input.size(); ++i)
        input[i] = float(int(i % 17) - 8) / 8.f;

    for (size_t run = 0; run < scalar_times.size(); ++run)
    {
        auto scalar_data        = input;
        const auto scalar_start = std::clock();
        for (size_t i = 0; i < iterations; ++i)
            scalar_apply(scalar_params, scalar_data.data(), scalar_data.size());
        scalar_times[run] = double(std::clock() - scalar_start) / CLOCKS_PER_SEC;

        auto iir_data = input;
        iir_state<float, 1> state{ iir_params<float, 1>{ single_section } };
        auto expression      = iir(iir_data, std::ref(state));
        const auto iir_start = std::clock();
        for (size_t i = 0; i < iterations; ++i)
        {
            reset(expression);
            iir_data = expression;
        }
        iir_times[run] = double(std::clock() - iir_start) / CLOCKS_PER_SEC;
        CHECK(absmaxof(iir_data - scalar_data) < 1e-5f);
    }

    std::sort(scalar_times.begin(), scalar_times.end());
    std::sort(iir_times.begin(), iir_times.end());
    INFO("scalar CPU seconds = " << scalar_times[1]);
    INFO("IIR CPU seconds = " << iir_times[1]);
    CHECK(iir_times[1] < scalar_times[1] * 1.5);
}

TEST_CASE("biquad_lowpass1")
{
    test_matrix(named("type") = ctypes_t<float, double>{},
                [](auto type)
                {
                    using T = typename decltype(type)::type;

                    const biquad_section<T> bq = biquad_lowpass<T>(0.1, 0.7);

                    constexpr size_t size = 32;

                    const univector<float, size> test_vector_f32{
                        +0x8.9bce2p-7,  +0xd.8383ep-6,  +0x8.f908dp-5,  +0xe.edc21p-6,  +0x9.ae104p-6,
                        +0x9.dcc24p-7,  +0xd.50584p-9,  -0xf.2668p-13,  -0xd.09ca1p-10, -0xe.15995p-10,
                        -0xa.b90d2p-10, -0xc.edea4p-11, -0xb.f14eap-12, -0xc.2cb44p-14, +0xb.4a4dep-15,
                        +0xb.685dap-14, +0xa.b181fp-14, +0xf.0cb2bp-15, +0x8.695d6p-15, +0xd.bedd4p-17,
                        +0xf.5474p-20,  -0xd.bb266p-19, -0x9.63ca1p-18, -0xf.ca567p-19, -0xa.5231p-19,
                        -0xa.9e934p-20, -0xe.ab52p-22,  +0xa.3c4cp-26,  +0xd.721ffp-23, +0xe.ccc1ap-23,
                        +0xb.5f248p-23, +0xd.d2c9ap-24,
                    };

                    const univector<double, size> test_vector_f64{
                        +0x8.9bce2bf3663e8p-7,  +0xd.8384010fdf1dp-6,   +0x8.f908e7a36df6p-5,
                        +0xe.edc2332a6d0bp-6,   +0x9.ae104af1da9ap-6,   +0x9.dcc235ef68e7p-7,
                        +0xd.5057ee425e05p-9,   -0xf.266e42a99aep-13,   -0xd.09cad73642208p-10,
                        -0xe.1599f32a83dp-10,   -0xa.b90d8910a117p-10,  -0xc.edeaabb890948p-11,
                        -0xb.f14edbb55383p-12,  -0xc.2cb39b86f2dap-14,  +0xb.4a506ecff055p-15,
                        +0xb.685edfdb55358p-14, +0xa.b182e32f8e298p-14, +0xf.0cb3dfd894b2p-15,
                        +0x8.695df725b4438p-15, +0xd.beddc3606b9p-17,   +0xf.547004d20874p-20,
                        -0xd.bb29b25b49b6p-19,  -0x9.63cb9187da1dp-18,  -0xf.ca588634fc618p-19,
                        -0xa.52322d320da78p-19, -0xa.9e9420154e4p-20,   -0xe.ab51f7b0335ap-22,
                        +0xa.3c6479980e1p-26,   +0xd.7223836599fp-23,   +0xe.ccc47ddd18678p-23,
                        +0xb.5f265b1be1728p-23, +0xd.d2cb83f8483f8p-24,
                    };

                    const univector<T, size> ir = iir(unitimpulse<T>(), iir_params{ bq });

                    CHECK(absmaxof(choose_array<T>(test_vector_f32, test_vector_f64) - ir) <
                          constants<T>::epsilon);
                });
}

TEST_CASE("biquad_lowpass2")
{
    test_matrix(named("type") = ctypes_t<float, double>{},
                [](auto type)
                {
                    using T = typename decltype(type)::type;

                    const biquad_section<T> bq = biquad_lowpass<T>(0.45, 0.2);

                    constexpr size_t size = 32;

                    const univector<float, size> test_vector_f32{
                        +0x8.ce416p-4,  +0x8.2979p-4,   -0x8.a9d04p-7,  +0xe.aeb3p-11,  +0x8.204f8p-13,
                        -0x8.20d78p-12, +0x8.3379p-12,  -0xf.83d81p-13, +0xe.8b5c4p-13, -0xd.9ddadp-13,
                        +0xc.bedfcp-13, -0xb.ee123p-13, +0xb.2a9e5p-13, -0xa.73ac4p-13, +0x9.c86f6p-13,
                        -0x9.2828p-13,  +0x8.92229p-13, -0x8.05b7p-13,  +0xf.048ffp-14, -0xe.0e849p-14,
                        +0xd.28384p-14, -0xc.50a9p-14,  +0xb.86e56p-14, -0xa.ca0b6p-14, +0xa.19476p-14,
                        -0x9.73d38p-14, +0x8.d8f64p-14, -0x8.48024p-14, +0xf.80aa2p-15, -0xe.82ad8p-15,
                        +0xd.94f22p-15, -0xc.b66d9p-15,
                    };

                    const univector<double, size> test_vector_f64{
                        +0x8.ce416c0d31e88p-4,  +0x8.2978efe51dafp-4,   -0x8.a9d088b81da6p-7,
                        +0xe.aeb56c029358p-11,  +0x8.20492639873ap-13,  -0x8.20d4e21aab538p-12,
                        +0x8.3376b2d53b4a8p-12, -0xf.83d3d1c17343p-13,  +0xe.8b584f0dd5ac8p-13,
                        -0xd.9dd740ceaacf8p-13, +0xc.bedc85e7a621p-13,  -0xb.ee0f472bf8968p-13,
                        +0xb.2a9baed1fe6cp-13,  -0xa.73a9d1670f4ep-13,  +0x9.c86d29d297798p-13,
                        -0x9.2825f4d894088p-13, +0x8.9220a956d651p-13,  -0x8.05b539fdd79e8p-13,
                        +0xf.048cb5194cfa8p-14, -0xe.0e819fa128938p-14, +0xd.2835957d684cp-14,
                        -0xc.50a69c2a8dc18p-14, +0xb.86e33bbaf3cbp-14,  -0xa.ca097058af2cp-14,
                        +0xa.1945ad1703dcp-14,  -0x9.73d1eef7d8b68p-14, +0x8.d8f4df1bb3efp-14,
                        -0x8.48010323c6f7p-14,  +0xf.80a7f5baeeb2p-15,  -0xe.82ab94bb68a8p-15,
                        +0xd.94f05f80af008p-15, -0xc.b66c0799b21a8p-15,
                    };

                    const univector<T, size> ir = iir(unitimpulse<T>(), iir_params{ bq });

                    CHECK(absmaxof(choose_array<T>(test_vector_f32, test_vector_f64) - ir) <
                          constants<T>::epsilon);
                });
}

TEST_CASE("iir_filter")
{
    biquad_section<float> params[16];
    auto f = iir_filter<float>(iir_params{ params });
    float buf[256];
    f.apply(buf);
}

TEST_CASE("filter_apply_zeros")
{
    const biquad_section<float> sections[] = { biquad_lowpass<float>(0.1f, 0.7f) };
    const iir_params<float> params{ sections, 1 };
    constexpr size_t tail_size = 2500;

    iir_filter<float> reference(params);
    float impulse[] = { 1.f };
    reference.apply(impulse);
    univector<float> expected(tail_size, 0.f);
    reference.apply(expected);

    iir_filter<float> filter(params);
    const auto prime_filter = [&]
    {
        float input[] = { 1.f };
        filter.apply(input);
    };

    prime_filter();
    univector<float> vector_tail(tail_size);
    filter.apply_zeros(vector_tail);
    CHECK(absmaxof(vector_tail - expected) < constants<float>::epsilon);

    filter.reset();
    prime_filter();
    univector<float> buffer_tail(tail_size);
    filter.apply_zeros(buffer_tail.data(), buffer_tail.size());
    CHECK(absmaxof(buffer_tail - expected) < constants<float>::epsilon);

    filter.reset();
    prime_filter();
    float array_tail[128];
    filter.apply_zeros(array_tail);
    CHECK(absmaxof(make_univector(array_tail) - expected.truncate(128)) < constants<float>::epsilon);
}

TEST_CASE("iir_reset")
{
    biquad_section<float> sections[2] = {
        biquad_lowpass<float>(0.1f, 0.7f),
        biquad_highpass<float>(0.2f, 0.6f),
    };
    iir_state<float, 2> state(iir_params<float, 2>{ sections, 2 });
    const auto expected_params = state.params;

    state.state.s1        = 1.f;
    state.state.s2        = 2.f;
    state.state.out       = 3.f;
    state.saved_state.s1  = 4.f;
    state.saved_state.s2  = 5.f;
    state.saved_state.out = 6.f;
    state.block_end       = 7;

    univector<float, 1> input{ 0.f };
    auto expression = iir(input, std::ref(state));
    state.reset();

    for (size_t i = 0; i < 2; ++i)
    {
        CHECK(state.state.s1[i] == 0.f);
        CHECK(state.state.s2[i] == 0.f);
        CHECK(state.state.out[i] == 0.f);
        CHECK(state.saved_state.s1[i] == 0.f);
        CHECK(state.saved_state.s2[i] == 0.f);
        CHECK(state.saved_state.out[i] == 0.f);

        CHECK(state.params.a1[i] == expected_params.a1[i]);
        CHECK(state.params.a2[i] == expected_params.a2[i]);
        CHECK(state.params.b0[i] == expected_params.b0[i]);
        CHECK(state.params.b1[i] == expected_params.b1[i]);
        CHECK(state.params.b2[i] == expected_params.b2[i]);
    }
    CHECK(state.block_end == 0);

    state.state.s1       = 1.f;
    state.saved_state.s2 = 2.f;
    state.block_end      = 7;
    reset(expression);
    CHECK(state.state.s1[0] == 0.f);
    CHECK(state.saved_state.s2[0] == 0.f);
    CHECK(state.block_end == 0);

    state.state.s1        = 1.f;
    state.state.s2        = 2.f;
    state.state.out       = 3.f;
    state.saved_state.s1  = 4.f;
    state.saved_state.s2  = 5.f;
    state.saved_state.out = 6.f;
    state.block_end       = 7;

    expression_iir_l<2, float, decltype(input)&, true> lookahead(input, std::ref(state));
    reset(lookahead);

    for (size_t i = 0; i < 2; ++i)
    {
        CHECK(state.state.s1[i] == 0.f);
        CHECK(state.state.s2[i] == 0.f);
        CHECK(state.state.out[i] == 0.f);
        CHECK(state.saved_state.s1[i] == 0.f);
        CHECK(state.saved_state.s2[i] == 0.f);
        CHECK(state.saved_state.out[i] == 0.f);
    }
    CHECK(state.block_end == 0);
}
} // namespace KFR_ARCH_NAME
} // namespace kfr

KFR_PRAGMA_MSVC(warning(pop))
