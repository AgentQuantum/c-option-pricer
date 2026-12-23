#include "simulation.h"
#include "payoff.h"

#include <cmath>
#include <random>
#include <stdexcept>

namespace {
    double terminalStockPrice(double spot, double drift,
                              double diffusion, double z) {
        return spot * std::exp(drift + diffusion * z);
    }
}

MonteCarloPricer::MonteCarloPricer(const OptionParameters& parameters)
    : params_{parameters} {

    if (!std::isfinite(params_.spot) || params_.spot <= 0.0 ||
        !std::isfinite(params_.strike) || params_.strike <= 0.0 ||
        !std::isfinite(params_.rate) ||
        !std::isfinite(params_.volatility) || params_.volatility < 0.0 ||
        !std::isfinite(params_.maturity) || params_.maturity < 0.0) {
        throw std::invalid_argument("Invalid option parameters");
        }
}

OptionPrices MonteCarloPricer::price(int simulations, unsigned int seed) const {
    if (simulations <= 0) {
        throw std::invalid_argument("Simulation count must be positive");
    }

    const OptionParameters& p{params_};

    std::mt19937 generator{seed};
    std::normal_distribution<double> normal{0.0, 1.0};

    const double drift =
        (p.rate - 0.5 * p.volatility * p.volatility) * p.maturity;
    const double diffusion =
        p.volatility * std::sqrt(p.maturity);

    double callSum{};
    double putSum{};

    for (int i = 0; i < simulations; ++i) {
        double z = normal(generator);
        double terminalPrice =
            terminalStockPrice(p.spot, drift, diffusion, z);

        callSum += callPayoff(terminalPrice, p.strike);
        putSum += putPayoff(terminalPrice, p.strike);
    }

    const double discount = std::exp(-p.rate * p.maturity);

    return {
        discount * callSum / simulations,
        discount * putSum / simulations
    };
}