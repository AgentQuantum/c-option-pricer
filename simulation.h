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

class MonteCarloPricer {
public:
    explicit MonteCarloPricer(const OptionParameters& parameters);

    OptionPrices price(int simulations, unsigned int seed = 42) const;

private:
    OptionParameters params_;
};