// Copyright(c) 2010, 2021 Sebastian Lipponer
// SPDX-License-Identifier: MIT

#ifndef ZORDER_KNN_LESS_HPP
#define ZORDER_KNN_LESS_HPP

#include <cstdint>
#include <limits>
#include <algorithm>
#include <cassert>

#if defined(_MSC_VER)
#include <intrin.h>
#endif

namespace zorder_knn
{

namespace detail
{

inline uint32_t
FloatToUInt(float x)
{
    static_assert(
        sizeof(float) == sizeof(uint32_t),
        "sizeof(float) != sizeof(uint32_t)"
    );
    using uchar = unsigned char; // sizeof(unsigned char) is one byte

    uint32_t xi{0};
    auto const* i = reinterpret_cast<uchar const*>(&x);
    std::copy(i, i + 4, reinterpret_cast<uchar*>(&xi));

    return xi;
}

inline uint64_t
FloatToUInt(double x)
{
    static_assert(
        sizeof(double) == sizeof(uint64_t),
        "sizeof(double) != sizeof(uint64_t)"
    );
    using uchar = unsigned char; // sizeof(unsigned char) is one byte

    uint64_t xi{0};
    auto const* i = reinterpret_cast<uchar const*>(&x);
    std::copy(i, i + 8, reinterpret_cast<uchar*>(&xi));

    return xi;
}

inline int
FloatBiasedExp(uint32_t xi)
{
    return static_cast<int>((xi & 0x7f800000u) >> 23);
}

inline int
FloatBiasedExp(uint64_t xi)
{
    return static_cast<int>((xi & 0x7ff0000000000000ll) >> 52);
}

inline auto
FloatSig(uint32_t xi) -> decltype(xi)
{
    return xi & 0x007fffff;
}

inline auto
FloatSig(uint64_t xi) -> decltype(xi)
{
    return xi & 0x000fffffffffffffll;
}

inline int
UIntLogBase2(uint32_t x)
{
    assert(x > 0);

#if defined(__GNUC__)
    return 31 - __builtin_clz(x);
#elif defined(_MSC_VER)
    unsigned long log_base2{0};
    _BitScanReverse(&log_base2, x);
    return static_cast<int>(log_base2);
#else
    int log_base2{0};
    while (x >>= 1) { ++log_base2; }
    return log_base2;
#endif
}

inline int
UIntLogBase2(uint64_t x)
{
    assert(x > 0);

#if defined(__GNUC__)
    return 63 - __builtin_clzll(x);
#else
    auto x32 = static_cast<uint32_t>(x >> 32);
    return (x32) ? UIntLogBase2(x32) + 32
                 : UIntLogBase2(static_cast<uint32_t>(x));
#endif
}

template <typename T> struct significand;
template <> struct significand<float>  { static constexpr uint8_t nbits = 23; };
template <> struct significand<double> { static constexpr uint8_t nbits = 52; };

template <typename Scalar>
inline auto
FloatXorMsb(Scalar p, Scalar q) -> decltype(FloatBiasedExp(FloatToUInt(p)))
{
    auto pui = FloatToUInt(p);
    auto qui = FloatToUInt(q);

    auto p_exp = FloatBiasedExp(pui);
    auto q_exp = FloatBiasedExp(qui);

    // A biased exponent of 0 (zero and subnormals) stands for the
    // exponent 1 - bias, not 0 - bias. Hence, the maximum with 1.
    constexpr int bias = std::numeric_limits<Scalar>::max_exponent - 1;
    auto exp = std::max({p_exp, q_exp, 1}) - bias;

    // Equal biased exponents imply equal implicit bits, so only the
    // stored significand bits can differ.
    if (p_exp == q_exp)
    {
        auto xor_psig_qsig = FloatSig(pui) ^ FloatSig(qui);

        // p and q are equal or differ only in their sign.
        if (xor_psig_qsig == 0) { return std::numeric_limits<int>::min(); }

        return exp + UIntLogBase2(xor_psig_qsig) - significand<Scalar>::nbits;
    }

    return exp;
}

} // namespace detail

// The relative z-order of two points is determined by the pair of
// coordinates who have the first differing bit with the highest
// exponent.
template <typename Point, std::size_t d>
struct Less
{
    bool operator()(Point const& p, Point const& q) const
    {
        using Scalar = decltype(p[0]);
        constexpr auto zero = Scalar(0.0);

        auto x = std::numeric_limits<int>::min();
        std::size_t k{0};

        // Starting from j = 0 generates a N- instead of a Z-curve.
        for (std::size_t j{d}; j-- > 0;)
        {
            if ((p[j] < zero) != (q[j] < zero))
                return p[j] < q[j];

            auto y = detail::FloatXorMsb(p[j], q[j]);

            if (x < y)
            {
                x = y;
                k = j;
            }
        }

        return p[k] < q[k];
    }
};

} // namespace zorder_knn

#endif // ZORDER_KNN_LESS_HPP
