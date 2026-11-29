/* Main file used for running the benchmark
 *
 * To add a benchmarking problem:
 *   - Simply write a templated function in functionlib.h, as well as a
 *     hard-coded derivative for error calculation.
 *   - Next, use 'BenchmarkProblem' to define the problem, providing,
 *     input-dimension, output-dimension, highest derivative order, the test
 *     function templated with adouble, the test function templated with double,
 *     and finally the hard-coded derivative function.
 *   - Finally, register the problem to Benchmark using
 *     'Benchmark::registerProblem', providing the function name, the
 *     BenchmarkProblem.
 *   - The benchmark runs automatically for all registered problems.
 *
 * Hints:
 *  - The benchmark is designed to be run with provided a hard-coded derivative
 *    function. To simplify this, you may write a simple function that
 *    calculates the derivative only for a specific input. If so, make sure to
 *    set the input of the BenchmarkProblem to the specific input, using
 *    'setInput'. Be reminded, that Benchmark will calculate the derivative with
 *    respect to the direction 'InDim/2'.
 * -
 */

#include "benchmark.h"
#include "benchmark_config.h"
#include "functionlib.h"
#include <filesystem>
#include <string>

int main(int argc, char *argv[]) {
  // Parse command line arguments
  std::filesystem::path output;
  std::filesystem::path benchmark_results_dir = BENCHMARK_RESULTS_DIR;

  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];

    if ((arg == "-o" || arg == "-output") && i + 1 < argc) {
      output = std::filesystem::path(argv[++i]);
    }
  }

  if (output.empty()) {
    output = std::filesystem::path("benchmark_results.txt");
  }
  if (!output.filename().string().ends_with(".txt")) {
    output += ".txt";
  }

  output = benchmark_results_dir / output;
  std::cout << "Benchmark results will be saved to: " << output << std::endl;

  // Define BenchmarkProblems
  BenchmarkProblem cosines = {1000,
                              1000,
                              10,
                              "cosines",
                              benchmarkFunctions::Cosines<adouble>,
                              benchmarkFunctions::Cosines<double>,
                              benchmarkFunctions::CosinesDeriv};
  BenchmarkProblem expsinlog = {1,
                                1,
                                10,
                                "expsinlog",
                                benchmarkFunctions::expsinlog<adouble>,
                                benchmarkFunctions::expsinlog<double>,
                                benchmarkFunctions::expsinlogDeriv};
  BenchmarkProblem rosenbrock = {100000,
                                 1,
                                 4,
                                 "rosenbrock",
                                 benchmarkFunctions::rosenbrock<adouble>,
                                 benchmarkFunctions::rosenbrock<double>,
                                 benchmarkFunctions::rosenbrockDeriv};
  BenchmarkProblem cubic1 = {
      1,
      1,
      10,
      "cubicLighthouse1",
      benchmarkFunctions::activeCubicLighthouse1<adouble>,
      benchmarkFunctions::activeCubicLighthouse1<double>,
      benchmarkFunctions::activeCubicLighthouse1Deriv};
  cubic1.setInput(std::vector<double>{0.15});
  BenchmarkProblem trigger = {7, // must be 7 for this problem
                              7, // see functionlib.h
                              10,
                              "trigger",
                              benchmarkFunctions::trigger<adouble>,
                              benchmarkFunctions::trigger<double>,
                              benchmarkFunctions::triggerDeriv};
  trigger.setInput(std::vector<double>{5.155103392445, 5.808134401609,
                                       5.764511314735, 5.569172054801,
                                       5.786953999546, 1.1294023667, 0});

  // Register BenchmarkProblems to Benchmark
  Benchmark::registerProblem(rosenbrock.function_name_, rosenbrock, output);
  Benchmark::registerProblem(expsinlog.function_name_, expsinlog);
  Benchmark::registerProblem(cosines.function_name_, cosines);
  Benchmark::registerProblem(cubic1.function_name_, cubic1);
  Benchmark::registerProblem(trigger.function_name_, trigger);

  // Run Benchmark
  Benchmark::runTests();

  return 0;
}