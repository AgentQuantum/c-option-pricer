#include "black_scholes.h"
#include "option_validation.h"
#include "payoff.h"

#include <cmath>
#include <limits>
#include <numbers>

namespace {
    double normalCdf(double x) {
        return 0.5 * std::erfc(-x / std::numbers::sqrt2);
    }

    double normalPdf(double x) {
        return std::exp(-0.5 * x * x) / std::sqrt(2.0 * std::numbers::pi);
    }
}

BlackScholesResult blackScholesPrice(const OptionParameters& p) {
    detail::validateOptionParameters(p);

    const double sqrtMaturity = std::sqrt(p.maturity);
    const double totalVolatility = p.volatility * sqrtMaturity;
    const double discountedStrike = p.strike * std::exp(-p.rate * p.maturity);

    if (totalVolatility == 0.0) {
        const double forwardMoneyness = p.spot - discountedStrike;
        const bool atKink = forwardMoneyness == 0.0;
        // Use the smoothing limit for Delta and Gamma at payoff inflection
        const double callDelta = atKink ? 0.5 : static_cast<double>(forwardMoneyness > 0.0);
        const double gamma = atKink ? std::numeric_limits<double>::infinity() : 0.0;
        const double vega = atKink ? p.spot * sqrtMaturity * normalPdf(0.0) : 0.0;
        return {{callPayoff(p.spot, discountedStrike), putPayoff(p.spot, discountedStrike)},
                {callDelta, callDelta - 1.0, gamma, vega}};
    }

    const double logForwardMoneyness = std::log(p.spot) - std::log(p.strike)
                                       + p.rate * p.maturity;
    const double d1 = logForwardMoneyness / totalVolatility + 0.5 * totalVolatility;
    const double d2 = logForwardMoneyness / totalVolatility - 0.5 * totalVolatility;
    const double callDelta = normalCdf(d1);
    const double putDelta = -normalCdf(-d1);
    const double density = normalPdf(d1);
    return {{p.spot * callDelta - discountedStrike * normalCdf(d2),
             discountedStrike * normalCdf(-d2) + p.spot * putDelta},
            {callDelta, putDelta, density / p.spot / totalVolatility,
             p.spot * density * sqrtMaturity}};
}
