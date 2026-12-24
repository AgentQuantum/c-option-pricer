#include "simulation.h"
#include "option_validation.h"
#include "payoff.h"

#include <cmath>
#include <random>
#include <stdexcept>

namespace {
    struct OnlineMoments {
        double mean{};
        double squaredDeviations{};

        void add(double value, int count) {
            const double delta = value - mean;
            mean += delta / count;
            squaredDeviations += delta * (value - mean);
        }

        double standardError(int count) const {
            const double sampleVariance = squaredDeviations / (count - 1);
            return std::sqrt(sampleVariance / count);
        }
    };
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
    switch (method) {
        case SamplingMethod::Standard:
            if (payoffEvaluations < 2) {
                throw std::invalid_argument("Standard sampling requires at least two payoff evaluations");
            }
            break;
        case SamplingMethod::Antithetic:
            if (payoffEvaluations < 4 || payoffEvaluations % 2 != 0) {
                throw std::invalid_argument("Antithetic sampling requires an even payoff count of at least four");
            }
            break;
        default:
            throw std::invalid_argument("Invalid sampling method");
    }

    return run(payoffEvaluations, method, seed);
}

MonteCarloResult MonteCarloPricer::run(int payoffEvaluations, SamplingMethod method,
                                       unsigned int seed) const {
    const OptionParameters& p = params_;
    std::mt19937 generator{seed};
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
    const int observations = antithetic ? payoffEvaluations / 2 : payoffEvaluations;
    OnlineMoments call;
    OnlineMoments put;

    for (int i = 0; i < observations; ++i) {
        const double z = normal(generator);
        OptionPrices payoffs = discountedPayoffs(z);
        if (antithetic) {
            const OptionPrices opposite = discountedPayoffs(-z);
            payoffs.call = 0.5 * payoffs.call + 0.5 * opposite.call;
            payoffs.put = 0.5 * payoffs.put + 0.5 * opposite.put;
        }
        call.add(payoffs.call, i + 1);
        put.add(payoffs.put, i + 1);
    }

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
