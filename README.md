# Grid Dispatch Lab

**Offline C++20 energy dispatch and storage simulation.**

A focused systems-engineering project implementing deterministic merit-order dispatch, renewable-first supply, battery charge/discharge limits, efficiency losses, curtailment and unmet demand. The CLI produces time-series and scenario-comparison CSV reports.

[Interactive report](https://abdihersii.github.io/grid-dispatch-lab/) · [Implementation](core.hpp) · [Tests](test.cpp)


![Verified browser report](docs/preview.png)

## Run locally

Requires a C++20 compiler and Make; Python 3 is only needed to regenerate the static browser report.

```sh
make test
make
./build/demo --simulate < sample-visual-series.txt
./build/demo --compare < sample-visual-scenarios.txt
make data
python3 -m http.server 8080 --bind 127.0.0.1 --directory docs
```

Open http://127.0.0.1:8080 to inspect the actual CLI output. The browser does not reimplement or remotely execute the C++ engine; the checked-in report data is generated from synthetic fixtures.

## Architecture

```mermaid
flowchart LR
  A[Synthetic demand and supply] --> B[Bounded parser]
  B --> C[Renewable-first allocation]
  C --> D[Battery constraints]
  D --> E[Merit-order firm generation]
  E --> F[Period and scenario CSV]
  F --> G[Static visual report]
```

| File | Purpose |
| --- | --- |
| core.hpp | Integer dispatch, storage and scenario logic |
| input.hpp | Bounded scenario and time-series parsing |
| main.cpp | Local CLI |
| test.cpp | Assertions for balances, invalid inputs, bounds and scenario deltas |
| bench.cpp | Reproducible synthetic benchmark |
| docs/ | Browser report from generated fixture output |

## Verification

Strict C++20 builds and the assertion suite pass on macOS ARM64. The generated report was checked in Chromium at desktop and mobile widths. These are local development checks, not a safety certification.

## Design boundaries

The model uses nonnegative integer energy and cost units. It is not a forecast, wholesale-market analysis, AC power-flow solver, grid controller, operational scheduler or safety-certified infrastructure system. The inputs are synthetic. Scenario results depend on the supplied assumptions.

This is a clean, self-contained portfolio release of the offline simulation core, not a hosted commercial product. MIT license.
