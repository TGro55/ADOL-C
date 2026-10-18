#include "benchmark.h"
#include "benchmark_config.h"
#include "functionlib.h"
#include <filesystem>
#include <string>

int main(int argc, char *argv[]) {
  // Parse command line arguments
  std::filesystem::path output;
  std::filesystem::path benchmarkResultsDir = BENCHMARK_RESULTS_DIR;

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

  output = benchmarkResultsDir / output;
  std::cout << "Benchmark results will be saved to: " << output << std::endl;

  // BenchmarkProblems
  BenchmarkProblem cosines = {100,
                              100,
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
  BenchmarkProblem rosenbrock = {10000,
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
      benchmarkFunctions::activeCubicLighthouse1<double>};
  BenchmarkProblem cubic2 = {
      1,
      1,
      10,
      "cubicLighthouse2",
      benchmarkFunctions::activeCubicLighthouse2<adouble>,
      benchmarkFunctions::activeCubicLighthouse2<double>};
  BenchmarkProblem trigger = {7, // must be 7 for this problem
                              7, // see functionlib.h
                              10,
                              "trigger",
                              benchmarkFunctions::trigger<adouble>,
                              benchmarkFunctions::trigger<double>};

  // Registering the Problems
  Benchmark::registerProblem(rosenbrock.functionName, rosenbrock, output);
  Benchmark::registerProblem(expsinlog.functionName, expsinlog);
  Benchmark::registerProblem(cosines.functionName, cosines);
  Benchmark::registerProblem(cubic1.functionName, cubic1);
  Benchmark::registerProblem(cubic2.functionName, cubic2);
  Benchmark::registerProblem(trigger.functionName, trigger);

  // Run tests
  Benchmark::runTests();

  return 0;
}