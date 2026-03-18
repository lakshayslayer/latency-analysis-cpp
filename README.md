# 🚀 Latency Analysis Library (C++)

A lightweight, header-only C++ library to measure and analyze **code latency** with **streaming statistics** and **minimal overhead**.

Designed for developers who want fast, simple, and production-friendly profiling without external dependencies.

---

## ✨ Features

* ⚡ Header-only — just include and use
* 🧠 O(1) memory (no event storage)
* 📊 Percentiles (P50, P90, P95, P99) using **P² algorithm**
* 🔁 Supports recursion & nested calls
* 🧱 RAII + manual start/end APIs
* 📋 Beautiful formatted CLI output
* 📁 CSV export support (optional)
* 🔀 Sorting by total / avg / max / p99

---

## 📦 Installation

Copy the header file:

```
latency_analysis_p2.hpp
```

Include in your project:

```cpp
#include "latency_analysis_p2.hpp"
```

No build setup required ✅

---

## 🚀 Quick Start

### 🔹 RAII Style (Recommended)

Automatically measures latency using scope.

```cpp
#include "latency_analysis_p2.hpp"
#include <thread>

int main()
{
    for(int i = 0; i < 5; i++)
    {
        LATENCY_BLOCK("sleep_block");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    return 0;
}
```

---

### 🔹 Manual Start / End API

Use this when you want precise control over timing.

```cpp
#include "latency_analysis_p2.hpp"
#include <thread>

int main()
{
    START_TIMER("db_query");

    std::this_thread::sleep_for(std::chrono::milliseconds(5));

    END_TIMER("db_query");

    return 0;
}
```

---

### 🔹 Nested / Recursive Safe

```cpp
void foo()
{
    START_TIMER("recursive");

    if(rand() % 2)
        foo();

    END_TIMER("recursive");
}
```

---

## 📊 Enable CSV Export

Enable CSV output by calling:

```cpp
latency::Profiler::instance().enable_csv("report.csv");
```

📁 Output file will be created in the **execution directory**.

---

## 🔀 Sorting Output

You can control how results are sorted:

```cpp
latency::Profiler::instance().set_sort(
    latency::Profiler::SortBy::P99
);
```

---

### 🔹 Available Sorting Options

```cpp
SortBy::TOTAL   // highest total time first
SortBy::AVG     // highest average latency
SortBy::MAX     // highest max latency
SortBy::P99     // slowest tail latency (recommended)
```

---

## 📊 Example Output

```
========== LATENCY REPORT ==========

BLOCK                CALLS     AVG(us)     P99(us)     MAX(us)     TOTAL(us)
--------------------------------------------------------------------------
sleep_10ms           10        10000.12    10020.45    10100.00     100001.20
sleep_5ms            10        5000.50     5020.10     5100.00      50005.00
```

---

## 📁 Example CSV Output

```
BLOCK,CALLS,AVG_US,P50_US,P90_US,P95_US,P99_US,MIN_US,MAX_US,TOTAL_US
sleep_10ms,10,10000.12,10000,10010,10015,10020,9990,10100,100001.2
sleep_5ms,10,5000.5,5000,5010,5015,5020,4990,5100,50005
```

---

## 📌 Complete Example

```cpp
#include "latency_analysis_p2.hpp"
#include <thread>

int main()
{
    // Enable CSV export
    latency::Profiler::instance().enable_csv("report.csv");

    // Sort by P99 latency
    latency::Profiler::instance().set_sort(
        latency::Profiler::SortBy::P99
    );

    // RAII usage
    for(int i = 0; i < 10; i++)
    {
        LATENCY_BLOCK("sleep_10ms");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    // Manual usage
    for(int i = 0; i < 10; i++)
    {
        START_TIMER("sleep_5ms");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        END_TIMER("sleep_5ms");
    }

    return 0;
}
```

---

## 🧠 How It Works

* Uses **RAII timers** for automatic measurement
* Supports manual **start/end timers**
* Uses **P² algorithm** for real-time percentile estimation
* Stores only aggregated stats → **constant memory**

---

## ⚡ Performance

| Metric         | Value                       |
| -------------- | --------------------------- |
| Time per event | O(1)                        |
| Memory         | O(number of code blocks)    |
| Suitable for   | High-frequency (1e9+ calls) |

---

## 🎯 Use Cases

* Performance debugging
* Backend latency tracking
* Competitive programming benchmarking
* Micro-optimization
* Lightweight observability

---

## 🤝 Contributing

Feel free to contribute:

* New metrics (p999, stddev)
* Thread-local optimization
* Visualization tools
* Better formatting

---


## ⭐ Support

If you like this project, give it a ⭐ on GitHub!
