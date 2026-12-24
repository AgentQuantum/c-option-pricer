#pragma once

#include "simulation.h"

#include <cmath>
#include <stdexcept>

namespace detail {
    inline void validateOptionParameters(const OptionParameters& p) {
        if (!std::isfinite(p.spot) || p.spot <= 0.0 ||
            !std::isfinite(p.strike) || p.strike <= 0.0 ||
            !std::isfinite(p.rate) ||
            !std::isfinite(p.volatility) || p.volatility < 0.0 ||
            !std::isfinite(p.maturity) || p.maturity < 0.0) {
            throw std::invalid_argument("Invalid option parameters");
        }
    }
}
