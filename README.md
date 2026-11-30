# spsc-ring

## 1.Description 
A zero allocaiton, cache-line isolated C++23 Single-Producer Single Consumer(SPSC) lock-free ring-bufferfor trivially copyabel/destructible data

## 2. Architecture:
- **Lock Free**: No mutexes, CAS loops, or system calls on the hot loop, atomic only
- **Zero false sharing**: The producer has the head_ and cached_tail_ in a single cache-line and doesnt disturb the consumer until it thinks that the buffer is full. While the consumer has the opposite using a cached_head_ and it will load the head again when it thinks that the buffer is empty.
- **Power of two bitwise masking**: Forcing the capacity to be a power of two at compile time to have branchless wrapping
- **Compile Safety**: The ring buffer is templated and uses static_asserts to check that it will work correctly

## 3. Quick Start

### Integration
Copy `include/spsc_ring.hpp` and `include/cacheline.h` into your project (or add `include/` to your CMake include path). Requires **C++23** (or C++20 with `<bit>`).

### Basic Usage

```cpp
#include <cstdint>
#include <iostream>
#include <thread>
#include "spsc_ring.hpp"

int main() {
    // Capacity must be a power of two; T must be trivially copyable
    RingBuffer<uint64_t, 1024> ring;

    std::jthread producer([&] {
        for (uint64_t i = 1; i <= 1'000'000; ++i) {
            ring.push(i); // Spins with _mm_pause() if full
        }
    });

    std::jthread consumer([&] {
        uint64_t sum = 0;
        for (uint64_t i = 1; i <= 1'000'000; ++i) {
            sum += ring.pop(); // Spins with _mm_pause() if empty
        }
        std::cout << "Sum: " << sum << '\n';
    });
}
```

## 4. Memory Layout

Offset 0   [ head_ (8B) | cached_tail_ (8B) | padding (48B) ]  <- Producer L1 line
Offset 64  [ tail_ (8B) | cached_head_ (8B) | padding (48B) ]  <- Consumer L1 line
Offset 128 [ buffer_[0 .. N-1]                              ]  <- Ring payload

## 5. Benchmake
still have to test it

## 6. Build & Run instructions

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
./build/spsc_buffer
```

