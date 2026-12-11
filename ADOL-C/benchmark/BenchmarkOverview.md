@page benchmark Benchmark

# ADOL-C Benchmark

## Compilation

benchmark.cpp and compareBenchmarks.cpp are supposed to be compiled with
ADOL-C using CMake by building with '-DENABLE_BENCH=1'. By default results
of this file are save to 'benchmark-results' in the build directory.
Alternatively, one can provide CMake with a file path, using
' -BENCHMARK_RESULTS_DIR="path" '. This is especially recommended, if one
wishes to compare benchmark results for different ADOL-C version, when
locally switching between branches.

## ADOL-C's personal benchmark suite is divided into four parts

 1. benchmark.cpp: The main file that runs the benchmark.
 2. benchmark.h: The file that defines the general structure of the
     benchmark.
 3. functionlib.h: The file that contains the test functions and their
    derivatives.
 4. compareBenchmarks.cpp: The second main file which compares two benchmark
    runs.

## General Benchmark design

In theory, the benchmark is supposed to be run in two steps:
 1. Run 'benchmark' to actually do the benchmarking and save the results.
 2. Compare two 'benchmark_results.txt' type files, produced by the above, using 
    'compareBenchmarks'.

The comparison categories for the benchmark are:
 * Timings for single forward, single reverse and 9x forward followed by one reverse run.
 * Tape stats: Number of Taylor values, Number of Operations and Number of Locations.
 * Calculation Error.

We do a 9xforward followed by one reverse run, as a default higher order derivative run of 
order ten. Note that, this calculates a jacobian after 9 forward runs in the hard-coded 
direction ' input-dimension divided by two without rest '.

## Running a Benchmark

After compilation using CMake, you can find the benchmark executable in the build folder under benchmark.
Running it will produce an output file in the during building specified output folder. Usually this will be
in the same folder under benchmark-results. It will be a Text-file.

## Comparing Benchmark results

We use 'compareBenchmarks.cpp' to compare different output.txt files, when two benchmarks have been run. The
executable can once again be found under build/benchmark. <br>
Running the to be compared files with -baseline for the baseline and -update for the (hopefully) improved version, 
a Markdown-file is created, which compares the two benchmark runs. 

The two files have to be comparable, otherwise the program will raise an error. This means, that must have the 
same categories seen as above for each functions, as well as the same functions, which are supposed to be compared.

Upon completion 'compareBenchmarks' will give out a message on the result of the comparison, respectively, whether
improvements were made or not. The update file is anticipated to be the improved version. <br>
We calculate the sum of the quotients of each category for each function between the two files. To ensure, overly 
positive improvements do not overshadow overly negative there is an improvement threshold, which caps the individual 
quotients. By default it is set to 0.05 so each quotient is either an improvement of 1.05 or a decline of 0.95. 
You can also specify it by running with -imp, followed by your desired threshold. <br>
Finally this sum is divied by the number of quotients and the comparison is deemed to be an improvement, if that
value exceeds 1.