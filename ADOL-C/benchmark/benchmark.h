#include <adolc/adalloc.h>
#include <adolc/adolc.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <random>
#include <string>
#include <vector>

double tolerance{1e-8};

static int factorial(int j) {
  if (j == 0) {
    return 1;
  }
  int result{1};
  for (size_t i = 1; i <= j; i++) {
    result *= i;
  }
  return result;
}

void killWarmUpEntry(std::vector<double> &timings) {
  std::reverse(timings.begin(), timings.end());
  timings.pop_back();
}

namespace Category {

enum TimingType { Taping, Forward, Reverse, HigherDeriv, TimingLength };

struct Timings {
  std::array<double, TimingType::TimingLength> times;

  double &operator[](size_t index) { return times[index]; }
  const double &operator[](size_t index) const { return times[index]; }
};

enum RelevantTapeNumType { NumTays, NumOps, NumLocs, NumTypeLength };

struct RelevantTapeNums {
  std::array<size_t, RelevantTapeNumType::NumTypeLength> nums;

  size_t &operator[](size_t index) { return nums[index]; }
  const size_t &operator[](size_t index) const { return nums[index]; }
};

enum ErrorType { Evaluation, Jacobian, HigherOrderDeriv, ErrorTypeLength };

struct Errors {
  std::array<double, ErrorType::ErrorTypeLength> errors;

  double &operator[](size_t index) { return errors[index]; }
  const double &operator[](size_t index) const { return errors[index]; }
};
} // namespace Category

Category::Timings
calculateMedian(const std::vector<Category::Timings> &timings) {
  Category::Timings median_timings{};
  for (size_t type = 0; type < Category::TimingType::TimingLength; type++) {
    std::vector<double> values(timings.size());
    for (size_t j = 0; j < timings.size(); j++) {
      values[j] = timings[j][type];
    }
    std::sort(values.begin(), values.end());
    if (values.size() % 2 != 0) {
      median_timings[type] = values[values.size() / 2];
    } else {
      median_timings[type] =
          values[values.size() / 2] + values[values.size() / 2 + 1] / 2.0;
    }
  }
  return median_timings;
}

double calculateMedian(std::vector<double> &values) {
  std::sort(values.begin(), values.end());
  if (values.size() % 2 != 0) {
    return values[values.size() / 2];
  } else {
    return values[values.size() / 2] + values[values.size() / 2 + 1] / 2.0;
  }
}

Category::RelevantTapeNums
calculateMin(const std::vector<Category::RelevantTapeNums> &values) {
  Category::RelevantTapeNums min_values{};
  for (size_t type = 0; type < Category::RelevantTapeNumType::NumTypeLength;
       type++) {
    std::vector<size_t> type_values(values.size());
    for (size_t j = 0; j < values.size(); j++) {
      type_values[j] = values[j][type];
    }
    min_values[type] =
        *std::min_element(type_values.begin(), type_values.end());
  }
  return min_values;
}

Category::RelevantTapeNums
calculateMax(const std::vector<Category::RelevantTapeNums> &values) {
  Category::RelevantTapeNums max_values{};
  for (size_t type = 0; type < Category::RelevantTapeNumType::NumTypeLength;
       type++) {
    std::vector<size_t> type_values(values.size());
    for (size_t j = 0; j < values.size(); j++) {
      type_values[j] = values[j][type];
    }
    max_values[type] =
        *std::max_element(type_values.begin(), type_values.end());
  }
  return max_values;
}

Category::Errors calculateMax(const std::vector<Category::Errors> &values) {
  Category::Errors max_values{};
  for (size_t type = 0; type < Category::ErrorType::ErrorTypeLength; type++) {
    std::vector<double> type_values(values.size());
    for (size_t j = 0; j < values.size(); j++) {
      type_values[j] = values[j][type];
    }
    max_values[type] =
        *std::max_element(type_values.begin(), type_values.end());
  }
  return max_values;
}

struct BenchmarkProblem {
  inline static size_t num_tries_;
  size_t in_dim_;
  size_t out_dim_;
  size_t highest_deriv_;
  std::string function_name_;
  std::function<std::vector<adouble>(const std::vector<adouble> &)>
      testfunc_adouble_;
  std::function<std::vector<double>(const std::vector<double> &)>
      testfunc_double_;
  std::function<std::vector<double>(const std::vector<double> &, std::size_t,
                                    std::size_t, std::size_t)>
      deriv_check_func_;
  std::vector<double> input_;
  size_t direction_;

  // Benchmark Data
  std::vector<Category::Timings> timings_;
  std::vector<Category::RelevantTapeNums> relevant_tape_nums_;
  std::vector<Category::Errors> errors_;

  BenchmarkProblem(
      const size_t in_dim, const size_t out_dim, const size_t deriv_order,
      const std::string &func_name,
      const std::function<std::vector<adouble>(const std::vector<adouble> &)>
          &func_adouble,
      const size_t num_tries = 10)
      : in_dim_(in_dim), out_dim_(out_dim), highest_deriv_(deriv_order),
        function_name_(std::move(func_name)),
        testfunc_adouble_(std::move(func_adouble)) {
    setNumTries(num_tries);
    setInput(in_dim, false);
    direction_ = in_dim_ / 2;
  }

  BenchmarkProblem(
      const size_t in_dim, const size_t out_dim, const size_t deriv_order,
      const std::string &func_name,
      const std::function<std::vector<adouble>(const std::vector<adouble> &)>
          &func_adouble,
      const std::function<std::vector<double>(const std::vector<double> &)>
          &func_double,
      const size_t num_tries = 10)
      : BenchmarkProblem(in_dim, out_dim, deriv_order, func_name,
                         func_adouble) {
    testfunc_double_ = func_double;
  }

  BenchmarkProblem(
      const size_t in_dim, const size_t out_dim, const size_t deriv_order,
      const std::string &func_name,
      const std::function<std::vector<adouble>(const std::vector<adouble> &)>
          &func_adouble,
      const std::function<std::vector<double>(const std::vector<double> &)>
          &func_double,
      const std::function<std::vector<double>(const std::vector<double> &,
                                              std::size_t, std::size_t,
                                              std::size_t)> &check_func,
      const size_t num_tries = 10)
      : BenchmarkProblem(in_dim, out_dim, deriv_order, func_name, func_adouble,
                         func_double) {
    deriv_check_func_ = check_func;
  }

  void setInput(size_t in_dim, bool random = false) {
    if (random) {
      input_.resize(in_dim);
      std::random_device rd;
      std::mt19937 gen(42);
      std::uniform_real_distribution<double> dist(-10.0, 10.0);
      std::generate(input_.begin(), input_.end(), [&]() { return dist(gen); });
    } else {
      input_ = std::vector<double>(in_dim, 0.5);
    }
  }

  void setInput(const std::vector<double> &input) { this->input_ = input; }

  static void setNumTries(size_t tries) { num_tries_ = tries; }
};

struct Benchmark {

  inline static std::filesystem::path filepath;
  inline static size_t runs{1};
  inline static std::unordered_map<std::string, BenchmarkProblem> problems;

  static void
  registerProblem(const std::string &func_name, const BenchmarkProblem &specs,
                  const std::filesystem::path &output_filepath = filepath,
                  const size_t num_runs = 1) {
    filepath = output_filepath;
    createOutputfile(output_filepath, specs);
    problems.insert_or_assign(func_name, specs);
    setRuns(num_runs);
  };

  short tapeId_{-1};
  std::string function_key_;
  Category::Timings times_{};
  Category::Errors errors_{};

  Benchmark(const std::string &func_key)
      : tapeId_(createNewTape()), function_key_(func_key) {
    assert(problems.find(func_key) != problems.end());
  };
  void taping() {
    auto &prob = problems.at(function_key_);
    std::vector<double> out(prob.out_dim_);
    std::vector<double> timings;

    for (size_t i = 0; i <= BenchmarkProblem::num_tries_; i++) {
      double time;
      setCurrentTape(tapeId_);
      {
        std::vector<adouble> indeps(prob.in_dim_);

        auto start = std::chrono::high_resolution_clock::now();

        trace_on(tapeId_);
        {
          indeps <<= prob.input_;

          std::vector<adouble> result = prob.testfunc_adouble_(indeps);

          result >>= out;
        }
        trace_off();
        time = std::chrono::duration<double>(
                   std::chrono::high_resolution_clock::now() - start)
                   .count();
      }
      timings.push_back(time);
    }
    killWarmUpEntry(timings);

    times_[Category::TimingType::Taping] = calculateMedian(timings);
  }
  double zosError(std::vector<double> &out) {
    auto &prob = problems.at(function_key_);
    std::vector<double> true_val = prob.testfunc_double_(prob.input_);
    double zos_error = std::abs(true_val[0] - out[0]);
    for (size_t i = 1; i < out.size(); i++) {
      zos_error = std::max(std::abs(true_val[i] - out[i]), zos_error);
    }
    return zos_error;
  }
  void forwardPass() {
    auto &prob = problems.at(function_key_);
    std::vector<double> out(prob.out_dim_);

    // Timing
    std::vector<double> timings;
    for (size_t i = 0; i <= BenchmarkProblem::num_tries_; i++) {
      auto start = std::chrono::high_resolution_clock::now();

      zos_forward(tapeId_, prob.out_dim_, prob.in_dim_, 1, prob.input_.data(),
                  out.data());

      double time = std::chrono::duration<double>(
                        std::chrono::high_resolution_clock::now() - start)
                        .count();
      timings.push_back(time);
    }
    killWarmUpEntry(timings);

    times_[Category::TimingType::Forward] = calculateMedian(timings);

    if (prob.testfunc_double_) {
      errors_[Category::ErrorType::Evaluation] = zosError(out);
    }
  }
  double revError(std::span<double *> grad) {
    auto &prob = problems.at(function_key_);
    double fov_rev_error{0.0};
    std::vector<double> true_val;

    // Find max error of jacobian
    for (size_t i = 0; i < prob.out_dim_; i++) {
      true_val = prob.deriv_check_func_(prob.input_, 1, 0, i);
      for (size_t j = 0; j < prob.in_dim_; j++) {
        fov_rev_error =
            std::max(std::abs(true_val[j] - grad[i][j]), fov_rev_error);
      }
    }

    return fov_rev_error;
  }
  void reversePass() {
    auto &prob = problems.at(function_key_);
    // Prepare gradient output
    ADOLC::Matrix<double> grad(prob.out_dim_, prob.in_dim_);

    // Identity matrix for reverse pass
    ADOLC::Identity<double> weights(prob.out_dim_);

    // Timing
    std::vector<double> timings;
    for (size_t i = 0; i <= BenchmarkProblem::num_tries_; i++) {
      auto start = std::chrono::high_resolution_clock::now();

      fov_reverse(tapeId_, prob.out_dim_, prob.in_dim_, prob.out_dim_,
                  weights.data(), grad.data());

      double time = std::chrono::duration<double>(
                        std::chrono::high_resolution_clock::now() - start)
                        .count();
      timings.push_back(time);
    }
    killWarmUpEntry(timings);

    times_[Category::TimingType::Reverse] = calculateMedian(timings);

    if (prob.deriv_check_func_) {
      errors_[Category::ErrorType::Jacobian] = revError(grad);
    }
  }
  double higherDerivError(const std::span<double **> jacobian) {
    auto &prob = problems.at(function_key_);
    size_t order = prob.highest_deriv_;
    double error{0.0};
    std::vector<double> true_val;

    // Find max error of jacobian
    for (size_t i = 0; i < prob.out_dim_; i++) {
      true_val = prob.deriv_check_func_(prob.input_, order, prob.direction_, i);
      for (size_t j = 0; j < true_val.size(); j++) {
        error = std::max(std::abs(true_val[j] - factorial(order - 1) *
                                                    jacobian[i][j][order - 1]),
                         error);
      }
    }
    return error;
  }
  void higherDerivPass() {
    auto &prob = problems.at(function_key_);
    size_t order = prob.highest_deriv_;
    assert(order > 1);
    size_t num_dir = 1;
    size_t num_weights = prob.out_dim_;

    // Normal function Output, that doesn't matter
    std::vector<double> buffer_output(prob.out_dim_);

    // Derivative direction
    ADOLC::Tensor<double> tangent_vector(prob.in_dim_, num_dir, order - 1);
    tangent_vector[prob.direction_][0][0] = 1.0;

    // Preparing the Taylor coefficient Outputs
    ADOLC::Tensor<double> forward_taylors(prob.out_dim_, num_dir, order - 1);
    ADOLC::Tensor<double> reverse_taylors(num_weights, prob.in_dim_, order);

    // Weights for Gradient (resp. Jacobian) Output
    ADOLC::Identity<double> reverse_weights(num_weights);

    // Nonzero output Matrix
    ADOLC::Matrix<short int> nz(num_weights, prob.in_dim_);

    // Timing
    std::vector<double> timings;
    for (size_t i = 0; i <= BenchmarkProblem::num_tries_; i++) {
      auto start = std::chrono::high_resolution_clock::now();

      hov_wk_forward(tapeId_, prob.out_dim_, prob.in_dim_, order - 1, order,
                     num_dir, prob.input_.data(), tangent_vector.data(),
                     buffer_output.data(), forward_taylors.data());

      hov_reverse(tapeId_, prob.out_dim_, prob.in_dim_, order - 1, num_weights,
                  reverse_weights.data(), reverse_taylors.data(), nz.data());

      auto time = std::chrono::duration<double>(
                      std::chrono::high_resolution_clock::now() - start)
                      .count();
      timings.push_back(time);
    }
    killWarmUpEntry(timings);
    times_[Category::TimingType::HigherDeriv] = calculateMedian(timings);

    if (prob.deriv_check_func_) {
      errors_[Category::ErrorType::HigherOrderDeriv] =
          higherDerivError(reverse_taylors);
    }
  }
  void recordTapeStats() {
    auto &prob = problems.at(function_key_);

    prob.timings_.push_back(times_);

    auto tape_stats = tapestats(tapeId_);
    prob.relevant_tape_nums_.push_back({tape_stats[TapeInfos::NUM_TAYS],
                                        tape_stats[TapeInfos::NUM_OPERATIONS],
                                        tape_stats[TapeInfos::NUM_LOCATIONS]});

    if (prob.testfunc_double_ && prob.deriv_check_func_) {
      prob.errors_.push_back(errors_);
    }
  }
  static void setRuns(size_t num_runs) { runs = num_runs; }
  static void createOutputfile(const std::filesystem::path &output_filepath,
                               const BenchmarkProblem &prob);
  static void documentMedian(const std::string &function_name);
  static void documentTapeStats(const std::string &function_name);
  static void documentErrors(const std::string &function_name);
  static void documentStats(const std::string &function_name) {
    documentMedian(function_name);
    documentTapeStats(function_name);
    documentErrors(function_name);
  }
  static void runTests() {
    for (const auto &[key, specs] : problems) {
      Benchmark problem(key);
      for (size_t i = 0; i < runs; i++) {
        problem.taping();
        problem.forwardPass();
        problem.reversePass();
        problem.higherDerivPass();
        problem.recordTapeStats();
      }
      documentStats(key);
    }
  }
};

/****************************************************************************/
/*                                    Outlined functions for easier reading */
/****************************************************************************/
void Benchmark::createOutputfile(const std::filesystem::path &output_filepath,
                                 const BenchmarkProblem &prob) {
  if (!std::filesystem::exists(filepath)) {
    std::ofstream file(filepath);
    if (file.is_open()) {
      file << "Function,"
           << "Med Taping Time,"
           << "Med Forward Time,"
           << "Med Reverse Time,"
           << "Med Higher Deriv Time,"
           << "NumTays,"
           << "NumOps,"
           << "NumLocs,";
      file.close();
    } else {
      std::cerr << "Error: Could not create output file: "
                << filepath.filename() << " in " << filepath.parent_path()
                << std::endl;
    }
  }

  if (!prob.testfunc_double_ && !prob.deriv_check_func_) {
    return;
  }

  // Check if Error line already exists.
  std::ifstream file_in(output_filepath);
  std::string categories;
  std::getline(file_in, categories);
  if (categories.find("(Max) For Error,(Max) Rev Error,(Max) High Error,") !=
      std::string::npos) {
    return;
  }
  file_in.close();

  std::ofstream file(output_filepath, std::ios::app);
  if (file.is_open()) {
    file << "(Max) For Error,"
         << "(Max) Rev Error,"
         << "(Max) High Error,";
    file.close();
  }
}
void Benchmark::documentMedian(const std::string &function_name) {
  auto med_times = calculateMedian(problems.at(function_name).timings_);

  std::ofstream file(filepath, std::ios::app);
  if (file.is_open()) {
    file << std::endl << function_name;
    for (size_t type = 0; type < Category::TimingType::TimingLength; type++) {
      file << "," << med_times[type];
    }
    file.close();
  }
}
void Benchmark::documentTapeStats(const std::string &function_name) {
  auto min_stats = calculateMin(problems.at(function_name).relevant_tape_nums_);
  auto max_stats = calculateMax(problems.at(function_name).relevant_tape_nums_);

  std::ofstream file(filepath, std::ios::app);
  if (file.is_open()) {
    for (size_t type = 0; type < Category::RelevantTapeNumType::NumTypeLength;
         type++) {
      if (min_stats[type] == max_stats[type]) {
        file << "," << min_stats[type];
      } else {
        std::cout << "Differing tape results for " << type << ":" << std::endl;
        std::cout << "Min: " << min_stats[type] << ". Max: " << max_stats[type]
                  << "." << std::endl;
        file << "," << -1;
      }
    }
    file.close();
  }
}
void Benchmark::documentErrors(const std::string &function_name) {
  std::ofstream file(filepath, std::ios::app);
  if (file.is_open()) {
    if (!problems.at(function_name).errors_.empty()) {
      auto max_errors = calculateMax(problems.at(function_name).errors_);
      for (size_t type = 0; type < Category::ErrorType::ErrorTypeLength;
           type++) {
        file << "," << max_errors[type];
      }
    }
    file.close();
  }
}