# C++ Option Pricing Engine
### *Rishit Chatterjee*

A C++ pricing engine for European options, exploring quantitative finance,
numerical methods, and high-performance computing. The engine combines
analytical pricing, stochastic simulation, variance reduction, and
multithreaded CPU execution.

## Quantitative Finance Theory

### Fundamentals

- **Option:** A financial contract granting the right, but not the obligation,
  to buy or sell an underlying asset at a predetermined price.
- **Call:** An option granting the right to buy the underlying asset.
- **Put:** An option granting the right to sell the underlying asset.
- **Long:** A position established by purchasing an option.
- **Short:** A position established by selling an option.
- **Strike Price:** The predetermined exercise price of an option.
- **Premium:** The price paid to purchase an option.
- **Payoff:** The value of an option at expiration, excluding the premium.
- **Volatility:** A measure of the variability of asset returns.
- **European Option:** An option that can only be exercised at expiration.

### Black–Scholes Model

An analytical model for pricing European options under assumptions including
constant volatility, constant risk-free interest rates, and lognormal asset
prices. It provides a theoretical benchmark for numerical pricing methods.

### Monte Carlo Pricing

Monte Carlo methods estimate option prices by simulating future asset prices
under risk-neutral geometric Brownian motion (GBM):

$$
S_T = S_0 \exp\left[\left(r-\frac{\sigma^2}{2}\right)T+\sigma\sqrt{T}Z\right], \quad Z \sim \mathcal{N}(0,1)
$$

The option price is the discounted expected payoff:

$$
C = e^{-rT}\mathbb{E}[\max(S_T-K,0)]
$$

$$
P = e^{-rT}\mathbb{E}[\max(K-S_T,0)]
$$

### Option Greeks

Greeks measure the sensitivity of an option's price to its underlying parameters.

- **Delta:** Sensitivity to the underlying asset price.
- **Gamma:** Rate of change of Delta with respect to the asset price.
- **Vega:** Sensitivity to volatility.

### Variance Reduction

Antithetic sampling pairs negatively correlated random samples, $Z$ and $-Z$,
to reduce the statistical variance of Monte Carlo estimates without increasing
the number of payoff evaluations.

## Implementation

- Analytical Black–Scholes pricing and Greeks.
- Standard and antithetic Monte Carlo simulation.
- Welford's algorithm for online variance estimation.
- Standard errors and 95% confidence intervals.
- Multithreaded CPU execution with thread-local random number generators
  and statistical aggregation.
- Numerical correctness, reproducibility, and performance tests.
- Modular C++20 architecture built with CMake and the standard library.

## Results

### Numerical Accuracy

Parameters: $S_0=100$, $K=100$, $r=0.05$, $\sigma=0.20$, $T=1$.

Monte Carlo estimates use one million payoff evaluations.

| Pricing Method | Call Price | Put Price |
|---|---:|---:|
| Black–Scholes | 10.45058 | 5.57353 |
| Standard Monte Carlo | 10.46820 | 5.57197 |
| Antithetic Monte Carlo | 10.45306 | 5.57486 |

Antithetic sampling achieved estimated variance reductions of approximately
**50.31% for calls** and **41.43% for puts**.

### Computational Performance

Release-mode benchmarks on an Apple M5 CPU with 10 million payoff evaluations.

| Sampling Method | Workers | Runtime | Speedup* |
|---|---:|---:|---:|
| Standard | 1 | 213.92 ms | 1.00x |
| Standard | 8 | 36.67 ms | 5.83x |
| Antithetic | 1 | 122.86 ms | 1.74x |
| Antithetic | 8 | 23.75 ms | 9.01x |

*Relative to serial standard Monte Carlo.

- **Peak throughput:** 421 million payoff evaluations per second.
- **Parallel efficiency:** Approximately 97% with four workers.
- **Combined speedup:** 9.01x through antithetic sampling and parallel execution.

## Build and Run

Requires C++20 and CMake. No external dependencies.

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
```

Run the pricing engine and benchmarks:

```bash
./build-release/option_pricer
./build-release/option_pricer_benchmark
```

Run numerical tests:

```bash
ctest --test-dir build-release --output-on-failure
```

#### *AI Statement: Codex and Claude helped with code styling and documentation.* 