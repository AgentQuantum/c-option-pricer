#pragma once

struct OptionPrices {
    double call;
    double put;
};

OptionPrices monteCarloPrice(double spot, double strike,
                            double rate, double volatility,
                            double maturity, int simulations);