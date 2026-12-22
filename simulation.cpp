#include "simulation.h"
#include "payoff.h"

#include <cmath>
#include <random>

OptionPrices monteCarloPrice(double spot, double strike,
                            double rate, double volatility,
                            double maturity, int simulations) {

    std::mt19937 generator{42}; // 42 from the hitchhiker's guide!!
    std::normal_distribution<double> normal{0.0, 1.0};

    const double drift = (rate - 0.5 * volatility * volatility) * maturity;
    const double diffusion = volatility * std::sqrt(maturity);

    double callSum{};
    double putSum{};

    for (int i = 0; i < simulations; ++i) {
        // generate one random sample
        double z = normal(generator);
        double terminalPrice = spot * std::exp(drift + diffusion * z);

        callSum += callPayoff(terminalPrice, strike);
        putSum += putPayoff(terminalPrice, strike);
    }

    const double discount = std::exp(-rate * maturity);

    return {
        discount * callSum / simulations,
        discount * putSum / simulations
    };

}