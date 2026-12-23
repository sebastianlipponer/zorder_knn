// Copyright(c) 2010, 2021 Sebastian Lipponer
// SPDX-License-Identifier: MIT

#include <zorder_knn/less.hpp>

#include <gtest/gtest.h>
#include <vector>

namespace
{

struct Test { double p, q; int xor_msb; };

void
TestXorMsb(std::vector<Test> const& tests, bool only_double = false)
{
    using zorder_knn::detail::FloatXorMsb;

    for (auto const& t : tests)
    {
        EXPECT_EQ(FloatXorMsb(t.p, t.q), t.xor_msb);

        if (!only_double)
        {
            EXPECT_EQ(FloatXorMsb(
                static_cast<float>(t.p), static_cast<float>(t.q)),
                t.xor_msb);
        }
    }
}

}

TEST(FloatXorMsb, Equal)
{
    TestXorMsb({
        { 1.0,           1.0,           std::numeric_limits<int>::min() },
        { 42.6666641235, 42.6666641235, std::numeric_limits<int>::min() }
    });
}

TEST(FloatXorMsb, DifferingSign)
{
    TestXorMsb({
        { 1.0,           -1.0,           std::numeric_limits<int>::min() },
        { 42.6666641235, -42.6666641235, std::numeric_limits<int>::min() }
    });
}

TEST(FloatXorMsb, Zero)
{
    TestXorMsb({
        {  0.0,   0.25, -2 },
        {  0.0,   1.0,   0 },
        {  0.0,   1.5,   0 },
        {  0.0,   4.0,   2 },
        {  0.25,  0.0,  -2 },
        { -0.0,   0.25, -2 },
        {  0.0,  -1.5,   0 }
    });
}

TEST(FloatXorMsb, DifferingExponent)
{
    TestXorMsb({
        { 0.5,  1.0,    0 },
        { 0.5,  1.5,    0 },
        { 0.5,  0.125, -1 },
        { 0.25, 0.125, -2 },
        { 1.0,  2.0,    1 },
        { 2.0,  4.0,    2 }
    });
}

TEST(FloatXorMsb, DifferingSignificand)
{
    TestXorMsb({
        {  1.0,     1.5,              -1 },
        {  1.0,     1.75,             -1 },
        {  1.0,     1.875,            -1 },
        {  1.0,     1.375,            -2 },
        {  1.0,     1.125,            -3 },
        {  1.75,    1.875,            -3 },
        {  0.5,     0.5625,           -4 },
        {  0.21875, 0.234375,         -6 },
        {  16.0,    18.0,              1 },
        {  24.0,    26.0,              1 },
        {  28.0,    30.0,              1 },
        {  56.0,    60.0,              2 },
        {  112.0,   120.0,             3 },
        {  80.0,    88.0,              3 },
        {  160.0,   176.0,             4 },
        {  384.0,   448.0,             6 },
        {  1.0,     1.0 + 1.1921e-7, -23 },
        {  1.0,     1.0 + 3.5763e-7, -22 },
        {  1.0,     1.0 + 2.3842e-7, -22 },
        {  1.0,     1.0 + 4.7684e-7, -21 }
    });

    TestXorMsb({
        { 1.0, 1.0 + 2.2204460e-16, -52 },
        { 1.0, 1.0 + 4.4408921e-16, -51 }
    }, true);
}

TEST(FloatXorMsb, Subnormal)
{
    using zorder_knn::detail::FloatXorMsb;

    constexpr auto minf = std::numeric_limits<float>::min();
    EXPECT_EQ(FloatXorMsb(0.5f * minf, minf), -126);
    EXPECT_EQ(FloatXorMsb(0.0f, 1.5f * minf), -126);
    EXPECT_EQ(FloatXorMsb(0.25f * minf, 0.5f * minf), -127);

    constexpr auto mind = std::numeric_limits<double>::min();
    EXPECT_EQ(FloatXorMsb(0.5 * mind, mind), -1022);
    EXPECT_EQ(FloatXorMsb(0.0, 1.5 * mind), -1022);
    EXPECT_EQ(FloatXorMsb(0.25 * mind, 0.5 * mind), -1023);
}
