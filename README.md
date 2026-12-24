# Option Pricer in C
This is a  C++ option pricing engine using Monte Carlo simulations. We are exploring quantitative finance and numerical methods. This will essentially be a broad intro of C/C++/. 

## Quantitative Finance Basics

Option: A financial contract granting the holder the right, but not the obligation, to buy or sell an underlying asset at a predetermined price.

Call: An option granting the right to buy the underlying asset.

Put: An option granting the right to sell the underlying asset.

Long: A position established by purchasing an option, acquiring its contractual rights.

Short: A position established by selling an option, assuming its contractual obligations.

Strike Price: The predetermined price at which the underlying asset can be bought or sold.

Premium: The price paid to purchase an option.

Payoff: The value of an option at expiration, excluding the premium.

European Option: An option that can only be exercised at expiration.

## Build and run

```sh
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
ctest --test-dir build-release --output-on-failure
./build-release/option_pricer
./build-release/option_pricer_benchmark > benchmark.csv
```

`option_pricer` runs the Black–Scholes and Monte Carlo accuracy comparison.
The benchmark reports the median of five measured runs after one warmup per
configuration. Parallel timings include worker creation and reduction. Speedup
is measured against the serial median for the same method and payoff count,
and parallel efficiency is speedup divided by worker count.

Use `MonteCarloPricer::estimateParallel(payoffEvaluations, workers, method, seed)`
to configure CPU parallelism. Standard sampling uses one evaluation per
observation. Antithetic sampling uses two and keeps each pair on one worker.
Both methods require at least two observations overall and at least one per
worker. A fixed seed and worker count reproduce results within the same C++
standard library implementation. Changing the worker count changes the sample.
