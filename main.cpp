#include "black_scholes.h"
#include "simulation.h"

#include <array>
#include <cmath>
#include <exception>
#include <iomanip>
#include <iostream>

int main() {
    const OptionParameters parameters{
        .spot = 100.0,
        .strike = 100.0,
        .rate = 0.05,
        .volatility = 0.20,
        .maturity = 1.0
    };
    constexpr std::array payoffCounts{1'000, 10'000, 100'000, 1'000'000};
    constexpr unsigned int seed = 42;

    try {
        const BlackScholesResult analytical = blackScholesPrice(parameters);
        const MonteCarloPricer pricer{parameters};

        std::cerr << std::fixed << std::setprecision(8)
                  << "Black-Scholes call " << analytical.prices.call
                  << ", put " << analytical.prices.put << '\n'
                  << "Call Delta " << analytical.greeks.callDelta
                  << ", put Delta " << analytical.greeks.putDelta
                  << ", Gamma " << analytical.greeks.gamma
                  << ", Vega (per unit volatility) " << analytical.greeks.vega << '\n';

        std::cout << std::fixed << std::setprecision(8)
                  << "payoff_evaluations,method,option,price,black_scholes_price,"
                     "absolute_error,standard_error,ci95_lower,ci95_upper,"
                     "variance_reduction_pct\n";

        for (const int payoffCount : payoffCounts) {
            const auto standard = pricer.estimate(payoffCount, SamplingMethod::Standard, seed);
            const auto antithetic = pricer.estimate(payoffCount, SamplingMethod::Antithetic, seed);

            const auto printRow = [&](const char* method, const char* option,
                                      double OptionPrices::*side, const MonteCarloResult& result) {
                const double exact = analytical.prices.*side;
                const double price = result.prices.*side;
                const double error = result.standardErrors.*side;
                const double baselineError = standard.standardErrors.*side;

                std::cout << payoffCount << ',' << method << ',' << option << ',' << price
                          << ',' << exact << ',' << std::abs(price - exact) << ',' << error
                          << ',' << result.confidenceLower.*side
                          << ',' << result.confidenceUpper.*side << ',';
                if (baselineError > 0.0) {
                    const double errorRatio = error / baselineError;
                    std::cout << 100.0 * (1.0 - errorRatio * errorRatio);
                }
                std::cout << '\n';
            };

            printRow("standard", "call", &OptionPrices::call, standard);
            printRow("standard", "put", &OptionPrices::put, standard);
            printRow("antithetic", "call", &OptionPrices::call, antithetic);
            printRow("antithetic", "put", &OptionPrices::put, antithetic);
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}
