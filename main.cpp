#include <iostream>
#include <exception>
#include "simulation.h"

int main() {
    const OptionParameters parameters{
        .spot = 100.0,
        .strike = 100.0,
        .rate = 0.05,
        .volatility = 0.20,
        .maturity = 1.0
    };

    try {
        const MonteCarloPricer pricer{parameters};
        const OptionPrices prices = pricer.price(100000);

        std::cout << "Call price: " << prices.call << '\n';
        std::cout << "Put price: " << prices.put << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}