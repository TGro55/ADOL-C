/* Benchmark comparison file */

#include "benchmark_config.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#if __linux__
static std::string OPERATING_SYSTEM = "Linux";
#elif _WIN32
static std::string OPERATING_SYSTEM = "Windows";
#elif __APPLE__
static std::string OPERATING_SYSTEM = "MacOS";
#else
static std::string OPERATING_SYSTEM = "unknown OS";
#endif

bool qualityControl(std::vector<double> &improvements,
                    double improvement_threshold) {
  double sum_improv{0.0};
  for (auto &improv : improvements) {
    sum_improv += improv;
  }
  sum_improv /= static_cast<double>(improvements.size());

  return sum_improv >= (1.0 - improvement_threshold);
}

void printTable(const std::filesystem::path &output_filepath) {
  std::ifstream file(output_filepath);
  if (!file.is_open()) {
    std::cerr << "Error: Could not open the output file: " << output_filepath
              << std::endl;
    return;
  }

  std::string line;
  while (std::getline(file, line)) {
    std::cout << line << std::endl;
  }
  file.close();
}

struct BenchmarkData {
  inline static double tolerance{1e-8};
  static constexpr std::string_view delimiter = "|";

  std::filesystem::path benchfile_;
  std::vector<std::string> categories_;
  std::unordered_map<std::string, std::vector<double>> function_data_map_;

  BenchmarkData(std::filesystem::path filepath)
      : benchfile_(std::move(filepath)) {
    if (!std::filesystem::exists(benchfile_)) {
      std::cerr << "Error: Benchmark file  '" << benchfile_
                << "' does not exist.";
    }

    std::ifstream benchmark(benchfile_);

    std::string line;
    std::getline(benchmark, line);
    std::stringstream ss(line);

    // Get categories
    std::string category;
    std::getline(ss, category, ','); // Skip first line
    while (std::getline(ss, category, ',')) {
      if (!category.empty()) {
        categories_.emplace_back(category);
      }
    }

    // Read the actual data
    while (std::getline(benchmark, line)) {
      std::stringstream ss(line);

      // Get function name
      std::string name;
      std::getline(ss, name, ',');

      // Get associated performance values
      std::string value;
      std::vector<double> data;
      while (std::getline(ss, value, ',')) {
        if (!value.empty()) {
          data.push_back(std::stod(value));
        }
      }
      function_data_map_[name] = data;
    }
  }
  void printData() const {
    std::cout << "Data scanned from file '" << benchfile_ << "\n";
    std::cout << "Functions, ";
    for (auto &cat : categories_) {
      std::cout << cat << ",";
    }
    std::cout << std::endl;

    for (const auto &[key, value] : function_data_map_) {
      std::cout << key << ",";
      for (size_t j = 0; j < value.size(); j++) {
        std::cout << value[j] << ",";
      }
      std::cout << std::endl;
    }
  }
  bool comparable(const BenchmarkData &other) const {
    for (size_t i = 0; i < categories_.size(); i++) {
      if (categories_[i] != other.categories_[i]) {
        return false;
      }
    }
    for (const auto &[key, value] : function_data_map_) {
      if (!other.function_data_map_.contains(key)) {
        return false;
      }
    }
    return (categories_.size() == other.categories_.size() &&
            function_data_map_.size() == other.function_data_map_.size());
  }
  static std::filesystem::path
  createComparisonFile(const std::filesystem::path &savedir,
                       const std::string &base_filename,
                       const std::string &update_filename) {
    if (!std::filesystem::exists(savedir)) {
      std::cerr << "Error: Saving directory " << savedir << " does not exist."
                << std::endl;
      return "";
    }
    if (!std::filesystem::is_directory(savedir)) {
      std::cerr << "Error: Saving directory " << savedir
                << " is not a directory." << std::endl;
      return "";
    }

    // Prepare outputfile
    std::string output_filename = base_filename;

    if (output_filename.ends_with(".txt")) {
      output_filename.erase(output_filename.size() - 4);
    }
    output_filename += "_compared_to_" + update_filename;
    if (output_filename.ends_with(".txt")) {
      output_filename.erase(output_filename.size() - 4);
    }
    if (!output_filename.ends_with(".md")) {
      output_filename += ".md";
    }

    auto output_filepath = savedir / output_filename;

    if (!std::filesystem::exists(output_filepath)) {
      std::ofstream file(output_filepath);
      if (file.is_open()) {
        file << "# Benchmark comparison on " << OPERATING_SYSTEM << std::endl;
        file.close();
      } else {
        std::cerr << "Error: Could not create the output file: "
                  << output_filename << " in " << savedir << std::endl;
      }
    }
    return output_filepath;
  }
  bool createTable(const std::filesystem::path &output_filepath) const {
    std::ofstream file(output_filepath, std::ios::app);
    // Check if there is data.
    if (categories_.size() == 0) {
      file << "No data to compare." << std::endl;
      file.close();
      return false;
    }
    // Setup table
    file << delimiter << "Function ";
    for (auto &cat : categories_) {
      file << delimiter << cat;
    }
    file << delimiter << std::endl;
    for (size_t i = 0; i < categories_.size() + 1; i++) {
      file << delimiter << "---";
    }
    file << delimiter << std::endl;
    file.close();

    return true;
  }
  static bool toleranceCheck(const BenchmarkData &base,
                             const BenchmarkData &update) {
    for (size_t i = 0; i < base.categories_.size(); i++) {
      if (base.categories_[i].find("Error") != std::string::npos) {
        for (const auto &[key, value] : base.function_data_map_) {
          if (i + 1 > value.size() ||
              i + 1 > update.function_data_map_.at(key).size()) {
            continue;
          }
          if (update.function_data_map_.at(key).at(i) > tolerance ||
              value[i] > tolerance) {
            return false;
          }
        }
      }
    }
    return true;
  }
  bool compare(
      const BenchmarkData &other,
      const std::filesystem::path &savedir = std::filesystem::current_path(),
      const double improvement_threshold = 0.15) const {
    if (!comparable(other)) {
      std::cerr << "The two datasets are not comparable." << std::endl;
      return false;
    }

    std::filesystem::path output_filepath =
        createComparisonFile(savedir, benchfile_.filename().string(),
                             other.benchfile_.filename().string());

    if (output_filepath.empty()) {
      std::cerr << "Error: Could not create output file for comparison."
                << std::endl;
      return false;
    }

    if (!createTable(output_filepath)) {
      return false;
    }

    // Compare data
    std::vector<double> improvements;
    for (const auto &[key, value] : function_data_map_) {
      std::ofstream file(output_filepath, std::ios::app);
      file << delimiter << key;
      for (size_t j = 0; j < function_data_map_.at(key).size(); j++) {
        file << delimiter;
        double quotient;

        double upd_data_pt = other.function_data_map_.at(key).at(j);
        double base_data_pt = value[j];
        if (upd_data_pt == 0.0) {
          quotient = 1.0;
        } else {
          quotient = base_data_pt / upd_data_pt;
        }

        // Improvement regulation
        if (quotient > 1.0 + improvement_threshold) {
          improvements.push_back(1.0 + improvement_threshold);
        } else {
          improvements.push_back(quotient);
        }

        // file output
        if (quotient >= 1.0) {
          file << std::setprecision(3) << quotient;
        } else {
          file << "$${\\color{red}{" << std::setprecision(3) << quotient
               << "}}$$";
        }
      }
      file << delimiter << std::endl;
      file.close();
    }

    if (!toleranceCheck(*this, other)) {
      std::cout << "Comparison tables failed tolerance check for errors."
                << std::endl;
      return false;
    }

    bool better = qualityControl(improvements, improvement_threshold);
    if (!better) {
      printTable(output_filepath);
    }

    return better;
  }
  static void setTolerance(double tol) { tolerance = tol; }
};

int main(int argc, char *argv[]) {
  std::filesystem::path baseline;
  std::filesystem::path update;
  std::filesystem::path savedir = std::filesystem::path(BENCHMARK_RESULTS_DIR);
  double tol{1e-8};
  double improvement_threshold{0.05};

  for (int i = 1; i < argc; ++i) {
    std::string_view arg = argv[i];

    if (arg == "-baseline" || arg == "-b") {
      if (i + 1 >= argc) {
        std::cerr << "Error: -baseline requires a filepath\n";
        return 1;
      }

      baseline = std::filesystem::path(argv[++i]);
      if (!std::filesystem::exists(baseline)) {
        std::cerr << "Error: -baseline " << baseline
                  << " file does not exist\n";
        return 1;
      }
    } else if (arg == "-update" || arg == "-u") {
      if (i + 1 >= argc) {
        std::cerr << "Error: -update requires a filepath\n";
        return 1;
      }

      update = std::filesystem::path(argv[++i]);
      if (!std::filesystem::exists(update)) {
        std::cerr << "Error: -update " << update << " file does not exist\n";
        return 1;
      }
    } else if (arg == "-savedir" || arg == "-sd") {
      if (i + 1 >= argc) {
        std::cerr << "Error: -savedir requires a filepath\n";
        return 1;
      }

      savedir = std::filesystem::path(argv[++i]);
      if (!std::filesystem::exists(savedir)) {
        std::cerr << "Error: -savedir " << savedir
                  << " directory does not exist\n";
        return 1;
      }
    } else if (arg == "-tol" || arg == "-t") {
      if (i + 1 >= argc) {
        std::cout << "Error: -tol requires a double value\n";
      }

      tol = std::stod(argv[++i]);
      if (tol > 1e-2) {
        std::cout << "Warning: -tol value " << tol
                  << " is too high. Proceeding with usual tolerance of 1e-8."
                  << std::endl;
      } else {
        BenchmarkData::setTolerance(tol);
      }
    } else if (arg == "-improvement" || arg == "-imp") {
      if (i + 1 >= argc) {
        std::cout << "Error: -improvement requires a double value\n";
      }

      improvement_threshold = std::stod(argv[++i]);
      if (improvement_threshold < 0.0) {
        std::cout << "Warning: given improvement value is negative."
                  << " Proceeding with default value of 0.05." << std::endl;
        improvement_threshold = 0.05;
      }
    } else {
      std::cerr << "Error: unknown argument: " << arg << '\n';
      return 1;
    }
  }

  if (baseline.empty()) {
    std::cerr << "No baseline given. Comparison not possible. Terminating.\n";
  }
  BenchmarkData basedata(baseline);
  if (update.empty()) {
    std::cerr << "No update given. Comparison not possible. Terminating.\n";
  }
  BenchmarkData updatedata(update);

  bool verdict = basedata.compare(updatedata, savedir, improvement_threshold);

  if (verdict) {
    std::cout << "Improvements were made." << std::endl;
  } else {
    std::cout << "Generally worse results." << std::endl;
  }

  // 0 Success, 1 Failure.
  return verdict ? 0 : 1;
}