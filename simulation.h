#pragma once

struct OptionParameters {
    double spot{};
    double strike{};
    double rate{};
    double volatility{};
    double maturity{};
};

struct OptionPrices {
    double call{};
    double put{};
};

enum class SamplingMethod {
    Standard,
    Antithetic
};

struct MonteCarloResult {
    OptionPrices prices;
    OptionPrices standardErrors;
    OptionPrices confidenceLower;
    OptionPrices confidenceUpper;
};

class MonteCarloPricer {
public:
    explicit MonteCarloPricer(const OptionParameters& parameters);

    OptionPrices price(int simulations, unsigned int seed = 42) const;

    // An antithetic observation uses two payoff evaluations.
    MonteCarloResult estimate(int payoffEvaluations,
                              SamplingMethod method = SamplingMethod::Standard,
                              unsigned int seed = 42) const;

    // Worker counts must be positive and cannot exceed the number of observations.
    MonteCarloResult estimateParallel(int payoffEvaluations, int workers,
                                      SamplingMethod method = SamplingMethod::Standard,
                                      unsigned int seed = 42) const;

private:
    MonteCarloResult run(int observations, SamplingMethod method,
                         unsigned int seed) const;

    OptionParameters params_;
};
