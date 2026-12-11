add_executable(benchmark
    benchmark.cpp
)

add_executable(compareBenchmarks
    compareBenchmarks.cpp
)

target_compile_features(benchmark PRIVATE cxx_std_20)
target_compile_features(compareBenchmarks PRIVATE cxx_std_20)

target_link_libraries(benchmark
    PRIVATE
        adolc
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/benchmark_config.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/benchmark_config.h
)

file(MAKE_DIRECTORY "${BENCHMARK_RESULTS_DIR}")

target_include_directories(benchmark
    PRIVATE
        ${CMAKE_CURRENT_BINARY_DIR}
)
target_include_directories(compareBenchmarks
    PRIVATE
        ${CMAKE_CURRENT_BINARY_DIR}
)

set_target_properties(
    benchmark
    compareBenchmarks
    PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/benchmark"
)