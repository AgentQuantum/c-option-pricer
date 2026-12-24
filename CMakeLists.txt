cmake_minimum_required(VERSION 3.20)

project(OptionPricer)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_library(option_pricing STATIC
        payoff.cpp
        simulation.cpp
        black_scholes.cpp
)
target_link_libraries(option_pricing PUBLIC Threads::Threads)

add_executable(option_pricer main.cpp)
target_link_libraries(option_pricer PRIVATE option_pricing)

add_executable(option_pricer_benchmark benchmark.cpp)
target_link_libraries(option_pricer_benchmark PRIVATE option_pricing)

include(CTest)
if(BUILD_TESTING)
    add_executable(option_pricer_tests pricing_tests.cpp)
    target_link_libraries(option_pricer_tests PRIVATE option_pricing)
    add_test(NAME option_pricer_tests COMMAND option_pricer_tests)
endif()
