#include <iostream>
#include "simulation.h"

int main() {
    const double spot{100.0};
    const double strike{100.0};
    const double rate{0.05};
    const double volatility{0.20};
    const double maturity{1.0};
    const int simulations{100000};

    const OptionPrices prices = monteCarloPrice(
        spot, strike, rate, volatility, maturity, simulations
    );

    std::cout << "Call price: " << prices.call << '\n';
    std::cout << "Put price: " << prices.put << '\n';

    return 0;
}