#pragma once

#include "simulation.h"

struct OptionGreeks {
    double callDelta{};
    double putDelta{};
    double gamma{};
    double vega{}; // price sensitivity per unit change in volatility
};

struct BlackScholesResult {
    OptionPrices prices;
    OptionGreeks greeks;
};

BlackScholesResult blackScholesPrice(const OptionParameters& parameters);
