#include "black_scholes.h"
#include "simulation.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
    constexpr OptionParameters parameters{100.0, 100.0, 0.05, 0.20, 1.0};
    constexpr unsigned seed = 42;
    constexpr std::array sides{&OptionPrices::call, &OptionPrices::put};
    constexpr std::array methods{SamplingMethod::Standard, SamplingMethod::Antithetic};

    void check(bool condition, const char* message) {
        // Fail when a test condition is false.
        if (!condition) {
            throw std::runtime_error(message);
        }
    }

    void rejects(auto action) {
        // Verify invalid input raises an exception.
        try {
            action();
        } catch (const std::invalid_argument&) {
            return;
        }
        throw std::runtime_error("Invalid input was accepted");
    }

    void checkUnevenReduction(const MonteCarloPricer& pricer, SamplingMethod method) {
        // Verify merged statistics across uneven workloads.
        constexpr std::array workerSizes{3, 2, 2};
        const bool antithetic = method == SamplingMethod::Antithetic;
        const auto result = pricer.estimateParallel(antithetic ? 14 : 7, 3, method, seed);
        const auto repeated = pricer.estimateParallel(antithetic ? 14 : 7, 3, method, seed);
        std::vector<OptionPrices> observations;
        for (unsigned worker = 0; worker < workerSizes.size(); ++worker) {
            std::seed_seq workerSeed{seed, worker};
            std::mt19937 generator{workerSeed};
            std::normal_distribution<double> normal;
            const double strike = 100.0 * std::exp(-0.05);
            const auto payoff = [strike](double z) {
                const double stock = 100.0 * std::exp(-0.02 + 0.20 * z);
                return OptionPrices{std::max(stock - strike, 0.0), std::max(strike - stock, 0.0)};
            };
            for (int i = 0; i < workerSizes[worker]; ++i) {
                const double z = normal(generator);
                auto value = payoff(z);
                if (antithetic) {
                    const auto paired = payoff(-z);
                    value = {(value.call + paired.call) / 2, (value.put + paired.put) / 2};
                }
                observations.push_back(value);
            }
        }

        for (const auto side : sides) {
            const double count = static_cast<double>(observations.size());
            const double mean = std::accumulate(observations.begin(), observations.end(), 0.0,
                [side](double sum, const OptionPrices& value) { return sum + value.*side; }) / count;
            double squaredDeviations = 0.0;
            for (const auto& value : observations) {
                const double delta = value.*side - mean;
                squaredDeviations += delta * delta;
            }
            const double error = std::sqrt(squaredDeviations / (count - 1) / count);
            const double halfWidth = 1.959963984540054 * error;
            check(std::abs(result.prices.*side - mean) < 1e-12, "Merged mean differs from two-pass calculation");
            check(std::abs(result.standardErrors.*side - error) < 1e-12, "Merged standard error differs");
            check(std::abs(result.confidenceLower.*side - (mean - halfWidth)) < 1e-12, "Lower bound differs");
            check(std::abs(result.confidenceUpper.*side - (mean + halfWidth)) < 1e-12, "Upper bound differs");
            check(result.prices.*side == repeated.prices.*side &&
                  result.standardErrors.*side == repeated.standardErrors.*side, "Run is not reproducible");
        }
    }

    void checkPricing(const MonteCarloPricer& pricer, SamplingMethod method) {
        // Compare parallel estimates against both benchmarks.
        constexpr int count = 200'000;
        constexpr std::array workers{1, 2, 4, 8};
        const auto exact = blackScholesPrice(parameters).prices;
        const auto serial = pricer.estimate(count, method, seed);
        for (const int workerCount : workers) {
            const auto parallel = pricer.estimateParallel(count, workerCount, method, seed);
            for (const auto side : sides) {
                const double error = parallel.standardErrors.*side;
                check(error > 0.0, "Expected a positive standard error");
                check(std::abs(parallel.prices.*side - exact.*side) <= 5.0 * error,
                      "Parallel estimate differs from Black-Scholes by more than five standard errors");
                check(std::abs(parallel.prices.*side - serial.prices.*side) <=
                          5.0 * std::hypot(error, serial.standardErrors.*side),
                      "Serial and parallel estimates differ by more than five combined standard errors");
            }
        }
    }
}

int main() {
    // Run pricing tests and report failures.
    try {
        const MonteCarloPricer pricer{parameters};
        rejects([] { MonteCarloPricer invalid{{0.0, 100.0, 0.05, 0.20, 1.0}}; });
        rejects([&] { pricer.estimateParallel(10, 0); });
        rejects([&] { pricer.estimateParallel(10, -1); });
        rejects([&] { pricer.estimateParallel(1, 1); });
        rejects([&] { pricer.estimateParallel(5, 2, SamplingMethod::Antithetic); });
        rejects([&] { pricer.estimateParallel(2, 1, SamplingMethod::Antithetic); });
        rejects([&] { pricer.estimateParallel(4, 3, SamplingMethod::Antithetic); });
        rejects([&] { pricer.estimateParallel(10, 2, static_cast<SamplingMethod>(99)); });
        check(std::isfinite(pricer.price(1).call), "Legacy one-evaluation pricing failed");
        for (const auto method : methods) {
            checkUnevenReduction(pricer, method);
            checkPricing(pricer, method);
        }
        const auto expired = MonteCarloPricer{{110, 100, 0.05, 0.2, 0}}
            .estimateParallel(4, 2, SamplingMethod::Antithetic);
        check(expired.prices.call == 10.0 && expired.standardErrors.call == 0.0 &&
              expired.prices.put == 0.0 && expired.standardErrors.put == 0.0,
              "Deterministic payoffs should have zero variance");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
