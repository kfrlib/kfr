/**
 * KFR (https://www.kfrlib.com)
 * Copyright (C) 2016-2026 Dan Casarin
 * See LICENSE.txt for details
 */

#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>
#include <kfr/simd.hpp>
#include <kfr/meta/string.hpp>

using sample           = kfr::i16;
using wide             = kfr::i32;
constexpr wide gain    = 2;
constexpr wide pcm_min = std::numeric_limits<sample>::min();
constexpr wide pcm_max = std::numeric_limits<sample>::max();

template <typename Block>
auto amplify_block(const Block& block)
{
    // Widen before applying gain so the multiplication cannot overflow PCM16.
    return kfr::clamp(kfr::cast<wide>(block) * gain, pcm_min, pcm_max);
}

int main()
{
    constexpr std::size_t lanes = 4;
    const std::array<sample, 7> input{ 1200, -8000, 20000, 0, -24000, 300, -400 };
    std::array<sample, input.size()> output{};

    wide peak          = 0;
    std::size_t offset = 0;
    for (; offset + lanes <= input.size(); offset += lanes)
    {
        const auto clipped = amplify_block(kfr::read<lanes>(input.data() + offset));
        kfr::write(output.data() + offset, kfr::cast<sample>(clipped));
        // The magnitude of -32768 also needs the wider type.
        peak = kfr::max(peak, kfr::hmax(kfr::abs(clipped)));
    }

    if (offset < input.size())
    {
        const auto remaining = static_cast<wide>(input.size() - offset);
        const auto clipped   = amplify_block(kfr::partial_read<lanes>(input.data() + offset, remaining));
        kfr::partial_write(output.data() + offset, kfr::cast<sample>(clipped), remaining);
        // The unused lanes of a partial load are unspecified: exclude them from the peak.
        const auto active = kfr::enumerate<wide, lanes>() < remaining;
        peak              = kfr::max(peak, kfr::hmax(kfr::select(active, kfr::abs(clipped), wide(0))));
    }

    // Alternatively, block_process handles the tail using smaller, fully populated blocks.
    std::array<sample, input.size()> block_output{};
    wide block_peak = 0;
    kfr::block_process(input.size(), kfr::csizes<lanes, 2, 1>,
                       [&](std::size_t index, auto width_tag)
                       {
                           constexpr std::size_t width = KFR_CVAL(width_tag);
                           const auto clipped = amplify_block(kfr::read<width>(input.data() + index));
                           kfr::write(block_output.data() + index, kfr::cast<sample>(clipped));
                           block_peak = kfr::max(block_peak, kfr::hmax(kfr::abs(clipped)));
                       });

    wide scalar_peak = 0;
    for (std::size_t i = 0; i < input.size(); ++i)
    {
        const wide expected = std::clamp(static_cast<wide>(input[i]) * gain, pcm_min, pcm_max);
        if (output[i] != expected || block_output[i] != expected)
        {
            kfr::errorln("PCM mismatch at sample ", i);
            return 1;
        }
        scalar_peak = std::max(scalar_peak, std::abs(expected));
    }

    kfr::print("PCM16 after gain:");
    for (sample value : output)
        kfr::print(" ", value);
    kfr::print("\nPeak magnitude: ", peak, " (block_process: ", block_peak,
               ", scalar reference: ", scalar_peak, ")\n");
    return peak == scalar_peak && block_peak == scalar_peak ? 0 : 1;
}
