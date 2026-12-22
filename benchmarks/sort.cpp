// Copyright(c) 2026 Sebastian Lipponer
// SPDX-License-Identifier: MIT

#include <zorder_knn/less.hpp>

#include <benchmark/benchmark.h>
#include <algorithm>
#include <array>
#include <functional>
#include <random>
#include <vector>

namespace
{

template <typename Point>
std::vector<Point>
GenerateRandomPoints(std::size_t n, std::mt19937& generator)
{
    using Scalar = typename Point::value_type;

    std::uniform_real_distribution<Scalar> dist(Scalar(-1.0), Scalar(1.0));

    std::vector<Point> points(n);
    for (auto& p: points)
    {
        for (auto& xj: p) { xj = dist(generator); }
    }

    return points;
}

template <typename Point, typename Compare>
void
Sort(benchmark::State& state)
{
    auto const n = static_cast<std::size_t>(state.range(0));

    // The default seed is fixed, so every run uses the same points.
    std::mt19937 generator;
    auto points = GenerateRandomPoints<Point>(n, generator);

    for (auto _: state)
    {
        // Use a new order in each iteration. Otherwise, the branch
        // predictor learns the order if there are only a few points.
        state.PauseTiming();
        std::shuffle(points.begin(), points.end(), generator);
        state.ResumeTiming();

        std::sort(points.begin(), points.end(), Compare());
        benchmark::DoNotOptimize(points.data());
        benchmark::ClobberMemory();
    }

    state.SetItemsProcessed(state.iterations() * state.range(0));
}

template <typename Scalar, std::size_t d>
void
SortZOrder(benchmark::State& state)
{
    using Point = std::array<Scalar, d>;
    Sort<Point, zorder_knn::Less<Point, d>>(state);
}

// The baseline: compares the coordinates one after the other.
template <typename Scalar, std::size_t d>
void
SortLexicographic(benchmark::State& state)
{
    using Point = std::array<Scalar, d>;
    Sort<Point, std::less<Point>>(state);
}

void
Sizes(benchmark::Benchmark* benchmark)
{
    benchmark->Arg(1000)->Arg(100000)->Arg(1000000);
    benchmark->Unit(benchmark::kMillisecond);
}

} // namespace

BENCHMARK_TEMPLATE(SortZOrder, float, 2)->Apply(Sizes);
BENCHMARK_TEMPLATE(SortZOrder, float, 3)->Apply(Sizes);
BENCHMARK_TEMPLATE(SortZOrder, double, 2)->Apply(Sizes);
BENCHMARK_TEMPLATE(SortZOrder, double, 3)->Apply(Sizes);

BENCHMARK_TEMPLATE(SortLexicographic, float, 2)->Apply(Sizes);
BENCHMARK_TEMPLATE(SortLexicographic, float, 3)->Apply(Sizes);
BENCHMARK_TEMPLATE(SortLexicographic, double, 2)->Apply(Sizes);
BENCHMARK_TEMPLATE(SortLexicographic, double, 3)->Apply(Sizes);
