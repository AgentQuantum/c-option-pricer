#include "simulation.h"
#include "option_validation.h"
#include "payoff.h"

#include <cmath>
#include <random>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {
    struct OnlineMoments {
        double mean{};
        double squaredDeviations{};

        void add(double value, int count) {
            const double delta = value - mean;
            mean += delta / count;
            squaredDeviations += delta * (value - mean);
        }

        void merge(const OnlineMoments& other, int count, int otherCount) {
            const double total = static_cast<double>(count) + otherCount;
            const double delta = other.mean - mean;
            mean += delta * (otherCount / total);
            squaredDeviations += other.squaredDeviations
                               + delta * delta * (count / total) * otherCount;
        }

        double standardError(int count) const {
            const double sampleVariance = squaredDeviations / (count - 1);
            return std::sqrt(sampleVariance / count);
        }
    };
    struct SampleMoments {
        OnlineMoments call;
        OnlineMoments put;
    };

    int observationCount(int payoffEvaluations, SamplingMethod method) {
        switch (method) {
            case SamplingMethod::Standard:
                if (payoffEvaluations < 2) {
                    throw std::invalid_argument("Standard sampling requires at least two payoff evaluations");
                }
                return payoffEvaluations;
            case SamplingMethod::Antithetic:
                if (payoffEvaluations < 4 || payoffEvaluations % 2 != 0) {
                    throw std::invalid_argument("Antithetic sampling requires an even payoff count of at least four");
                }
                return payoffEvaluations / 2;
            default:
                throw std::invalid_argument("Invalid sampling method");
        }
    }

    SampleMoments sample(const OptionParameters& p, int observations,
                         SamplingMethod method, std::mt19937& generator) {
        std::normal_distribution<double> normal{0.0, 1.0};
        const double diffusion = p.volatility * std::sqrt(p.maturity);
        const double riskFreeGrowth = p.rate * p.maturity;
        const double discountedDrift = -0.5 * diffusion * diffusion;
        const double discountedStrike = p.strike * std::exp(-riskFreeGrowth);
        const auto discountedPayoffs = [&](double z) {
            const double discountedStock = p.spot * std::exp(discountedDrift + diffusion * z);
            return OptionPrices{callPayoff(discountedStock, discountedStrike),
                                putPayoff(discountedStock, discountedStrike)};
        };

        const bool antithetic = method == SamplingMethod::Antithetic;
        SampleMoments moments;

        for (int i = 0; i < observations; ++i) {
            const double z = normal(generator);
            OptionPrices payoffs = discountedPayoffs(z);
            if (antithetic) {
                const OptionPrices opposite = discountedPayoffs(-z);
                payoffs.call = 0.5 * payoffs.call + 0.5 * opposite.call;
                payoffs.put = 0.5 * payoffs.put + 0.5 * opposite.put;
            }
            moments.call.add(payoffs.call, i + 1);
            moments.put.add(payoffs.put, i + 1);
        }

        return moments;
    }

    MonteCarloResult summarize(const SampleMoments& moments, int observations) {
        const auto& [call, put] = moments;
        const OptionPrices prices{call.mean, put.mean};
        if (observations == 1) {
            // The legacy price-only API accepts one observation.
            return {.prices = prices, .standardErrors = {}, .confidenceLower = {}, .confidenceUpper = {}};
        }

        constexpr double criticalValue95 = 1.959963984540054;
        const OptionPrices errors{call.standardError(observations), put.standardError(observations)};
        return {prices, errors,
                {prices.call - criticalValue95 * errors.call, prices.put - criticalValue95 * errors.put},
                {prices.call + criticalValue95 * errors.call, prices.put + criticalValue95 * errors.put}};
    }
}

MonteCarloPricer::MonteCarloPricer(const OptionParameters& parameters)
    : params_{parameters} {
    detail::validateOptionParameters(params_);
}

OptionPrices MonteCarloPricer::price(int simulations, unsigned int seed) const {
    if (simulations <= 0) {
        throw std::invalid_argument("Simulation count must be positive");
    }
    return run(simulations, SamplingMethod::Standard, seed).prices;
}

MonteCarloResult MonteCarloPricer::estimate(int payoffEvaluations, SamplingMethod method,
                                            unsigned int seed) const {
    const int observations = observationCount(payoffEvaluations, method);
    return run(observations, method, seed);
}

MonteCarloResult MonteCarloPricer::run(int observations, SamplingMethod method,
                                       unsigned int seed) const {
    std::mt19937 generator{seed};
    return summarize(sample(params_, observations, method, generator), observations);
}

MonteCarloResult MonteCarloPricer::estimateParallel(int payoffEvaluations, int workers,
                                                   SamplingMethod method, unsigned int seed) const {
    const int observations = observationCount(payoffEvaluations, method);
    if (workers <= 0 || workers > observations) {
        throw std::invalid_argument("Worker count must be between one and the number of observations");
    }

    const int baseCount = observations / workers;
    const int remainder = observations % workers;
    std::vector<SampleMoments> partialResults(workers);
    {
        // join all started workers before reading results, including on thread creation failure.
        std::vector<std::jthread> threads;
        threads.reserve(workers);
        for (int worker = 0; worker < workers; ++worker) {
            const int count = baseCount + (worker < remainder);
            // seed before starting the thread so allocation failures propagate to the caller.
            std::seed_seq workerSeed{seed, static_cast<unsigned int>(worker)};
            threads.emplace_back([&, worker, count, generator = std::mt19937(workerSeed)]() mutable {
                partialResults[worker] = sample(params_, count, method, generator);
            });
        }
    }

    SampleMoments combined = partialResults.front();
    int combinedCount = baseCount + (remainder > 0);
    for (int worker = 1; worker < workers; ++worker) {
        const int count = baseCount + (worker < remainder);
        combined.call.merge(partialResults[worker].call, combinedCount, count);
        combined.put.merge(partialResults[worker].put, combinedCount, count);
        combinedCount += count;
    }
    return summarize(combined, combinedCount);
}
