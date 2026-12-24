cmake_minimum_required(VERSION 3.20)

project(OptionPricer)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(option_pricer
        main.cpp
        payoff.cpp
        simulation.cpp
        black_scholes.cpp
)
