// Copyright(c) 2010, 2021 Sebastian Lipponer
// SPDX-License-Identifier: MIT

#include <zorder_knn/less.hpp>

#include <gtest/gtest.h>

TEST(UIntLogBase2, PowerOfTwo)
{
    for (unsigned int i{0}; i < 64; ++i)
    {
        if (i < 32)
        {
            uint32_t x = 0x1u << i;
            EXPECT_EQ(zorder_knn::detail::UIntLogBase2(x), i);
            EXPECT_EQ(zorder_knn::detail::UIntLogBase2(2 * x - 1), i);
        }

        uint64_t x = 0x1ll << i;
        EXPECT_EQ(zorder_knn::detail::UIntLogBase2(x), i);
        EXPECT_EQ(zorder_knn::detail::UIntLogBase2(2 * x - 1), i);
    }
}
