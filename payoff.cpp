#include "payoff.h"

double callPayoff(double stockPrice, double strike) {
    if (stockPrice > strike) {
        return stockPrice - strike;
    }

        return 0.0; // payoff bounded at 0
}

double putPayoff(double stockPrice, double strike) {
    if (strike > stockPrice) {
        return strike - stockPrice;
    }
    return 0.0;
}