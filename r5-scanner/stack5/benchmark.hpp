#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct Stats {
    double min = 0.0;
    double max = 0.0;
    double median = 0.0;
    double mean = 0.0;
};

uint64_t read_cpu_ticks();
Stats compute_stats(std::vector<double> samples);

void run_benchmark(const std::string& method,
                   const std::vector<std::string>& signatures,
                   const std::string& data);
