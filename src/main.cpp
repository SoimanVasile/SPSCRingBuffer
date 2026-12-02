#include "ringbuffer.h"
#include "data.h"
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <latch>
#include <memory>
#include <random>
#include <thread>

constexpr uint64_t expected_price(uint64_t seq) noexcept {
    uint64_t z = seq + 0x9e3779b97f4a7c15ULL;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

void test_capacity_blocking() {
    std::cout << "=== Running Test 1: Capacity & Blocking Boundaries ===\n";
    auto ring = std::make_shared<RingBuffer<Info, 1024>>(1);
    Info initial_info{1000, 10000};

    std::thread producer([ring, initial_info]() mutable {
        std::random_device dev;
        std::mt19937 rng(dev());
        std::uniform_int_distribution<int> dist(-5, 5);

        for (size_t i{1}; i <= 1024; i++) {
            ring->push(initial_info);
            initial_info.timestamp++;
            initial_info.price += dist(rng);
            if (i % 256 == 0) {
                std::cout << "[Prod] " << i << " -- " << initial_info.timestamp
                          << " -- " << initial_info.price << '\n';
            }
        }

        using namespace std::chrono_literals;
        std::this_thread::sleep_for(2000ms);

        ring->push(initial_info);
    });

    std::thread consumer([ring]() {
        using namespace std::chrono_literals;
        std::this_thread::sleep_for(2000ms);

        Info info{};
        for (size_t i{0}; i <= 1025; i++) {
            info = ring->pop();
            if (i % 256 == 0) {
                std::cout << "[Cons] " << i << " -- " << info.timestamp
                          << " -- " << info.price << '\n';
            }
        }
        assert(info.timestamp == 2025 && "Final timestamp mismatch in boundary test!");
    });

    producer.join();
    consumer.join();
    std::cout << "Test 1 PASSED.\n\n";
}

void test_integrity_and_throughput(size_t num_ops) {
    std::cout << "=== Running Test 2: Integrity & Throughput (" << num_ops << " ops) ===\n";
    auto ring = std::make_shared<RingBuffer<Info, 1024>>(1);
    std::latch ready{2};

    std::thread producer([&]() {
        ready.arrive_and_wait();

        for (size_t i = 0; i < num_ops; ++i) {
            Info msg{
                static_cast<decltype(Info::timestamp)>(i),
                static_cast<decltype(Info::price)>(expected_price(i))
            };
            ring->push(msg);
        }
    });

    std::chrono::steady_clock::time_point t_start;
    std::chrono::steady_clock::time_point t_end;

    std::thread consumer([&]() {
        ready.arrive_and_wait();
        t_start = std::chrono::steady_clock::now();

        for (size_t i = 0; i < num_ops; ++i) {
            Info msg = ring->pop();

            const auto exp_ts = static_cast<decltype(Info::timestamp)>(i);
            const auto exp_px = static_cast<decltype(Info::price)>(expected_price(i));

            if (msg.timestamp != exp_ts || msg.price != exp_px) [[unlikely]] {
                std::cerr << "DATA CORRUPTION at index " << i << "! Expected ("
                          << exp_ts << ", " << exp_px << "), got ("
                          << msg.timestamp << ", " << msg.price << ")\n";
                std::abort();
            }
        }

        t_end = std::chrono::steady_clock::now();
    });

    producer.join();
    consumer.join();

    const double elapsed_sec = std::chrono::duration<double>(t_end - t_start).count();
    const double ops_per_sec = static_cast<double>(num_ops) / elapsed_sec;
    const double ns_per_op = (elapsed_sec * 1e9) / static_cast<double>(num_ops);

    std::cout << std::fixed << std::setprecision(4)
              << "Verified " << num_ops << " messages with zero corruption.\n"
              << "Elapsed:    " << elapsed_sec << " s\n"
              << std::setprecision(2)
              << "Throughput: " << (ops_per_sec / 1e6) << " M ops/sec\n"
              << "Latency:    " << ns_per_op << " ns/op\n"
              << "Test 2 PASSED.\n\n";
}

int main() {
    test_capacity_blocking();
    test_integrity_and_throughput(50'000'000);
    return 0;
}
