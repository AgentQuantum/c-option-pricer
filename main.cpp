#include <iostream>
#include "payoff.h"

int main() {
    double strike{};
    double stockPrice{};

    std::cout << "European-style Option Payoff Calculation" << std::endl;

    std::cout << "Enter the stock price: ";
    std::cin >> stockPrice;

    std::cout << "Enter the strike price: ";
    std::cin >> strike;

    std::cout << "Call Payoff: " << callPayoff(stockPrice, strike) << std::endl;
    std::cout << "Put Payoff: " << putPayoff(stockPrice, strike) << std::endl;

    return 0;
}