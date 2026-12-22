find_package(benchmark REQUIRED CONFIG)

add_executable(benchmarks)
set_target_properties(benchmarks PROPERTIES FOLDER "Benchmarks")

target_sources(benchmarks PRIVATE
    sort.cpp
)

target_link_libraries(benchmarks
    benchmark::benchmark benchmark::benchmark_main zorder_knn
)
