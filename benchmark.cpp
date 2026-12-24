#include "simulation.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <thread>

int main() {
    using Clock = std::chrono::steady_clock;
    constexpr std::array workloads{100'000, 1'000'000, 10'000'000};
    constexpr std::array workerCounts{1, 2, 4, 8};
    constexpr std::array methods{SamplingMethod::Standard, SamplingMethod::Antithetic};
    constexpr unsigned seed = 42;
    const unsigned available = std::thread::hardware_concurrency();
    const MonteCarloPricer pricer{{100.0, 100.0, 0.05, 0.20, 1.0}};
    double checksum = 0.0;

    const auto medianSeconds = [&](auto price) {
        const auto warmup = price();
        checksum += warmup.prices.call + warmup.prices.put;
        std::array<double, 5> timings{};
        for (double& seconds : timings) {
            const auto start = Clock::now();
            const auto result = price();
            const auto end = Clock::now();
            seconds = std::chrono::duration<double>(end - start).count();
            checksum += result.prices.call + result.prices.put;
        }
        std::sort(timings.begin(), timings.end());
        return timings[timings.size() / 2];
    };

    std::cout << std::fixed << std::setprecision(6)
              << "method,payoff_evaluations,execution,workers,median_ms,"
                 "payoffs_per_second,speedup,efficiency_pct\n";
    for (const auto method : methods) {
        const char* name = method == SamplingMethod::Standard ? "standard" : "antithetic";
        for (const int count : workloads) {
            const double serial = medianSeconds([&] { return pricer.estimate(count, method, seed); });
            const auto report = [&](const char* execution, int workers, double seconds) {
                const double speedup = serial / seconds;
                std::cout << name << ',' << count << ',' << execution << ',' << workers << ','
                          << seconds * 1000.0 << ',' << count / seconds << ',' << speedup << ','
                          << 100.0 * speedup / workers << '\n';
            };
            report("serial", 1, serial);
            for (const int workers : workerCounts) {
                if (available != 0 && static_cast<unsigned>(workers) > available) {
                    continue;
                }
                const double parallel = medianSeconds([&] {
                    return pricer.estimateParallel(count, workers, method, seed);
                });
                report("parallel", workers, parallel);
            }
        }
    }
    std::cerr << "Reported logical CPUs " << available << ", price checksum " << checksum << '\n';
}
