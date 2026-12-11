#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <thread>
#include <vector>
#include <pthread.h>
#include <sched.h>

constexpr std::size_t CACHE_LINE_SIZE = 64;

struct alignas(CACHE_LINE_SIZE) AdjacentCounters {
    std::atomic<std::uint64_t> counters[2]{};
};

struct alignas(CACHE_LINE_SIZE) PaddedCounter {
    std::atomic<std::uint64_t> value{0};
};

struct PaddedCounters {
    PaddedCounter counters[2];
};

struct Observation {
    int cpu_begin = -1;
    int cpu_end = -1;
};

void pin_to_cpu(int cpu) {
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);

    const int error = pthread_setaffinity_np(
        pthread_self(), sizeof(set), &set
    );

    if (error != 0) {
        std::cerr << "Cannot pin thread to CPU "
                  << cpu << ", error=" << error << '\n';
        std::exit(1);
    }
}

double run(std::atomic<std::uint64_t>& a,
           std::atomic<std::uint64_t>& b,
           std::uint64_t iterations,
           const std::string& label) {
    a.store(0, std::memory_order_relaxed);
    b.store(0, std::memory_order_relaxed);

    std::atomic<int> ready{0};
    std::atomic<bool> start{false};
    Observation observations[2];

    auto worker = [&](int index, int cpu,
                      std::atomic<std::uint64_t>* counter) {
        pin_to_cpu(cpu);
        ready.fetch_add(1, std::memory_order_release);

        while (!start.load(std::memory_order_acquire)) {
            std::this_thread::yield();
        }

        observations[index].cpu_begin = sched_getcpu();

        for (std::uint64_t i = 0; i < iterations; ++i) {
            counter->fetch_add(1, std::memory_order_relaxed);
        }

        observations[index].cpu_end = sched_getcpu();
    };

    std::thread first(worker, 0, 0, &a);
    std::thread second(worker, 1, 1, &b);

    while (ready.load(std::memory_order_acquire) != 2) {
        std::this_thread::yield();
    }

    const auto begin = std::chrono::steady_clock::now();
    start.store(true, std::memory_order_release);

    first.join();
    second.join();

    const auto end = std::chrono::steady_clock::now();

    const double milliseconds =
        std::chrono::duration<double, std::milli>(
            end - begin
        ).count();

    std::cout << label << ": " << milliseconds << " ms"
              << "; CPU0=" << observations[0].cpu_begin
              << "->" << observations[0].cpu_end
              << "; CPU1=" << observations[1].cpu_begin
              << "->" << observations[1].cpu_end
              << "; counters=" << a.load() << "," << b.load()
              << '\n';

    if (a.load() != iterations || b.load() != iterations) {
        std::cerr << "Incorrect counter values\n";
        std::exit(1);
    }

    return milliseconds;
}

double median(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    return values[values.size() / 2];
}

int main(int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "both";
    const std::uint64_t iterations =
        argc > 2 ? std::stoull(argv[2]) : 100000000;

    if (mode != "both" && mode != "adjacent" && mode != "padded") {
        std::cerr << "Mode: both, adjacent or padded\n";
        return 1;
    }

    AdjacentCounters adjacent;
    PaddedCounters padded;

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Iterations per thread: " << iterations << '\n';
    std::cout << "Assumed cache line: " << CACHE_LINE_SIZE << '\n';
    std::cout << "Adjacent size: " << sizeof(AdjacentCounters)
              << ", padded element size: " << sizeof(PaddedCounter)
              << '\n';

    std::cout << "Adjacent addresses: "
              << static_cast<const void*>(&adjacent.counters[0])
              << " "
              << static_cast<const void*>(&adjacent.counters[1])
              << '\n';

    std::cout << "Padded addresses: "
              << static_cast<const void*>(&padded.counters[0].value)
              << " "
              << static_cast<const void*>(&padded.counters[1].value)
              << '\n';

    std::vector<double> adjacent_times;
    std::vector<double> padded_times;

    auto measure_adjacent = [&] {
        adjacent_times.push_back(run(
            adjacent.counters[0], adjacent.counters[1],
            iterations, "Adjacent"
        ));
    };

    auto measure_padded = [&] {
        padded_times.push_back(run(
            padded.counters[0].value, padded.counters[1].value,
            iterations, "Padded"
        ));
    };

    for (int i = 0; i < 5; ++i) {
        std::cout << "Run " << i + 1 << '\n';

        if (mode == "both") {
            if (i % 2 == 0) {
                measure_adjacent();
                measure_padded();
            } else {
                measure_padded();
                measure_adjacent();
            }
        } else if (mode == "adjacent") {
            measure_adjacent();
        } else {
            measure_padded();
        }
    }

    if (!adjacent_times.empty()) {
        std::cout << "Adjacent median: "
                  << median(adjacent_times) << " ms\n";
    }

    if (!padded_times.empty()) {
        std::cout << "Padded median: "
                  << median(padded_times) << " ms\n";
    }

    if (mode == "both") {
        std::cout << "Speedup adjacent/padded: "
                  << median(adjacent_times) / median(padded_times)
                  << '\n';
    }
}
