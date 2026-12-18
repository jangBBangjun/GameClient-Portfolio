#pragma once

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <vector>

struct Statistics
{
    double mean;
    double median;
    double p95;
};

inline Statistics Summarize(std::vector<double> values)
{
    if (values.empty())
        throw std::invalid_argument("No valid GPU samples to summarize.");

    std::sort(values.begin(), values.end());
    const size_t n = values.size();
    const size_t rank95 = static_cast<size_t>(std::ceil(0.95 * static_cast<double>(n)));
    const double median = (values[(n - 1) / 2] + values[n / 2]) / 2.0;
    return {std::accumulate(values.begin(), values.end(), 0.0) / static_cast<double>(n),
            median, values[rank95 - 1]};
}
