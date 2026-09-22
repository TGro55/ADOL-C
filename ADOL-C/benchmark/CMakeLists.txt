add_executable(benchmark
    benchmark.cpp
)

add_executable(compareBenchmarks
    compareBenchmarks
)

target_compile_features(benchmark PRIVATE cxx_std_20)

target_compile_features(compareBenchmarks PRIVATE cxx_std_20)

target_link_libraries(benchmark
    PRIVATE
        adolc
)

set_target_properties(
    benchmark
    compareBenchmarks
    PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/benchmark"
)