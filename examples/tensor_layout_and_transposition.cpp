/**
 * KFR (https://www.kfrlib.com)
 * Copyright (C) 2016-2026 Dan Casarin
 * See LICENSE.txt for details
 */

#include <kfr/base.hpp>
#include <kfr/meta/string.hpp>

int main()
{
    // A 3D grid with unequal axis lengths: two layers, three rows, four columns.
    constexpr int layers = 2, rows = 3, columns = 4;
    kfr::tensor<int, 3> grid(kfr::shape{ layers, rows, columns });
    for (int layer = 0; layer < layers; ++layer)
        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < columns; ++column)
                grid(layer, row, column) = 100 * layer + 10 * row + column;

    // Transpose reverses all axes and shares the original storage.
    const auto transposed = grid.transpose();
    // Reshape changes rank and dimensions while preserving linear order.
    const auto matrix = grid.reshape(kfr::shape{ layers * rows, columns });
    // A copy of the transposed view has independent, contiguous storage.
    const auto contiguous = transposed.copy();

    if (grid.shape() != kfr::shape{ layers, rows, columns } ||
        transposed.shape() != kfr::shape{ columns, rows, layers } || transposed.data() != grid.data() ||
        transposed.is_contiguous() || matrix.shape() != kfr::shape{ layers * rows, columns } ||
        matrix.data() != grid.data() || contiguous.shape() != transposed.shape() ||
        !contiguous.is_contiguous() || contiguous.data() == grid.data())
    {
        kfr::error("Unexpected tensor shape or storage layout\n");
        return 1;
    }

    for (int layer = 0; layer < layers; ++layer)
        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < columns; ++column)
            {
                const int value = grid(layer, row, column);
                if (matrix(layer * rows + row, column) != value || transposed(column, row, layer) != value ||
                    contiguous(column, row, layer) != value ||
                    contiguous.data()[(column * rows + row) * layers + layer] != value)
                {
                    kfr::errorln("Unexpected value at ", layer, ", ", row, ", ", column);
                    return 1;
                }
            }
    kfr::println("Reshaped 2x3x4 grid to 6x4; transposed and copied to 4x3x2.");
    return 0;
}
