/*
  Copyright (C) 2016-2026 Dan Casarin (https://www.kfrlib.com)
  This file is part of KFR

  KFR is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 2 of the License, or
  (at your option) any later version.

  KFR is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with KFR.

  If GPL is not suitable for your project, you must purchase a commercial license to use KFR.
  Buying a commercial license is mandatory as soon as you develop commercial activities without
  disclosing the source code of your own applications.
  See https://www.kfrlib.com for details.
 */
#pragma once
#include "../../math/log_exp.hpp"
#include "../../simd/impl/function.hpp"

KFR_PRAGMA_GNU(GCC diagnostic push)
#if KFR_HAS_WARNING("-Wc99-extensions")
KFR_PRAGMA_GNU(GCC diagnostic ignored "-Wc99-extensions")
#endif

namespace kfr
{
inline namespace KFR_ARCH_NAME
{

namespace intr
{
template <typename T>
constexpr T gamma_precalc[] = {
    T(0x2.81b263fec4e08p+0),  T(0x3.07b4100e04448p+16), T(-0xa.a0da01d4d4e2p+16), T(0xf.05ccb27bb9dbp+16),
    T(-0xa.fa79616b7c6ep+16), T(0x4.6dd6c10d4df5p+16),  T(-0xf.a2304199eb4ap+12), T(0x1.c21dd4aade3dp+12),
    T(-0x1.62f981f01cf84p+8), T(0x5.a937aa5c48d98p+0),  T(-0x3.c640bf82e2104p-8), T(0xc.914c540f959cp-24),
};

template <typename T, size_t N>
KFR_INTRINSIC vec<T, N> gamma(const vec<T, N>& z)
{
    constexpr size_t Count = std::size(gamma_precalc<T>);
    vec<T, N> accm         = gamma_precalc<T>[0];
    KFR_LOOP_UNROLL
    for (size_t k = 1; k < Count; k++)
        accm += gamma_precalc<T>[k] / (z + broadcastto<utype<T>>(k));
    const auto base  = z + T(Count);
    const auto shift = z + T(0.5);
    const auto power = shift * log(base);
    // Combine the exponents before the power term can overflow on its own.
    const auto combine = power > T(80);
    const auto scale   = exp(select(combine, power - base, -base)) * exp(select(combine, T(0), power));
    return (accm * scale) / z;
}

template <typename T, size_t N>
KFR_INTRINSIC vec<T, N> factorial_approx(const vec<T, N>& x)
{
    return gamma(x + T(1));
}
KFR_HANDLE_SCALAR(gamma)
KFR_HANDLE_SCALAR(factorial_approx)
} // namespace intr
KFR_I_FN(gamma)
KFR_I_FN(factorial_approx)
} // namespace KFR_ARCH_NAME
} // namespace kfr

KFR_PRAGMA_GNU(GCC diagnostic pop)
