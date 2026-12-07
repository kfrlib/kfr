/**
 * KFR (https://www.kfrlib.com)
 * Copyright (C) 2016-2026 Dan Casarin
 * See LICENSE.txt for details
 */

#include <array>
#include <kfr/base.hpp>
#include <kfr/meta/string.hpp>

int main()
{
    std::array<double, 6> input{ 100.0, -2.0, 1.0, 2.0, -3.0, 100.0 };
    auto view    = kfr::make_univector(input);
    auto segment = view.slice(1, 4); // Offset and count, not start and end indices.

    // The iterator constructor copies; both views still borrow input's storage.
    const kfr::univector<double> snapshot(segment.begin(), segment.end());
    segment[0] = 4.0;

    const double mean = kfr::mean(segment);
    const double rms  = kfr::rms(segment);
    const double peak = kfr::absmaxof(segment);
    kfr::println("First sample after edit: input=", input[1], ", snapshot=", snapshot[0], "\n",
                 "Slice mean=", mean, ", RMS=", rms, ", peak magnitude=", peak);

    // The edited slice is {4, 1, 2, -3}; the surrounding 100s are excluded.
    const bool aliases_input  = input[1] == 4.0 && view[1] == 4.0 && snapshot[0] == -2.0;
    const bool correct_levels = mean == 1.0 && kfr::abs(rms - kfr::sqrt(7.5)) < 1e-12 && peak == 4.0;
    return aliases_input && correct_levels ? 0 : 1;
}
