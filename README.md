# Ring Buffer

Header-only, fixed-capacity ring buffers in modern C++17. No heap allocation, no dependencies beyond the standard library.

Two implementations are included:

| Class | Header | Thread safety | Use case |
|-------|--------|---------------|----------|
| `rb::Ring_Buffer<T, N>` | `include/ring_buffer.hpp` | None (single-threaded) | Simple queue / buffering inside one thread |
| `rb::SPSC_Ring_Buffer<T, N>` | `include/spsc_ring_buffer.hpp` | Lock-free, single producer / single consumer | Passing data between exactly two threads |

## Features

- **Header-only**: just add `include/` to your include path.
- **Stack-allocated**: storage is a `std::array<T, N>`; there is no dynamic allocation.
- **Power-of-two size**: `N` is enforced at compile time with `static_assert`, so index wrapping is a bitmask (`& (N - 1)`) instead of a slower modulo.
- **Trivially copyable elements**: `T` must satisfy `std::is_trivially_copyable_v`, enforced at compile time.
- **Lock-free SPSC queue**: uses `std::atomic` with acquire/release ordering, and `head` / `tail` are placed on separate 64-byte cache lines to avoid false sharing.
- **Non-blocking API**: `push_back` and `pop_front` return `bool` instead of blocking or throwing.

## Project Structure

```
.
├── include/
│   ├── ring_buffer.hpp         # Single-threaded ring buffer
│   └── spsc_ring_buffer.hpp    # Lock-free SPSC ring buffer
├── test/
│   └── test_ring_buffers.cpp   # Unit tests + 2-thread correctness test
└── benchmark/
    └── benchmark.cpp           # SPSC throughput / latency benchmark
```

## Usage

### Single-threaded

```cpp
#include "ring_buffer.hpp"

rb::Ring_Buffer<int, 8> buf;

buf.push_back(1);
buf.push_back(2);

int value;
while (buf.pop_front(value)) {
    // value == 1, then 2
}
```

### SPSC (two threads)

```cpp
#include <thread>
#include "spsc_ring_buffer.hpp"

rb::SPSC_Ring_Buffer<int, 1024> buf;

std::thread producer([&] {
    for (int i = 0; i < 1000; ++i) {
        while (!buf.push_back(i)) { /* full: retry */ }
    }
});

std::thread consumer([&] {
    int value;
    for (int i = 0; i < 1000; ++i) {
        while (!buf.pop_front(value)) { /* empty: retry */ }
        // use value
    }
});

producer.join();
consumer.join();
```

> **Important:** `SPSC_Ring_Buffer` is only safe with **exactly one producer thread** (calls `push_back`) and **exactly one consumer thread** (calls `pop_front`). Multiple producers or multiple consumers are a data race.

## API

Both classes share the same core interface.

| Method | Description |
|--------|-------------|
| `bool push_back(const T& elem)` | Appends an element. Returns `false` if the buffer is full. |
| `bool pop_front(T& item)` | Removes the oldest element into `item`. Returns `false` if the buffer is empty. |
| `capacity()` | Returns the template parameter `N` (see note below). |

Additional methods on `rb::Ring_Buffer` only:

| Method | Description |
|--------|-------------|
| `bool empty() const` | `true` if there are no elements. |
| `bool full() const` | `true` if no more elements can be pushed. |
| `std::size_t size()` | Number of elements currently stored. |

### Capacity note

One slot is always left empty to distinguish a full buffer from an empty one. A buffer declared with `N` slots therefore holds at most **`N - 1`** elements. For example, `Ring_Buffer<int, 4>` accepts 3 pushes before `push_back` returns `false`.

## Building

Requires a C++17 compiler (GCC, Clang, or MSVC).

### Tests

```bash
g++ -std=c++17 -O2 -Wall -Wextra -pthread -Iinclude test/test_ring_buffers.cpp -o test_ring_buffers
./test_ring_buffers
```

Expected output:

```
All test case passed
```

### Benchmark

```bash
g++ -std=c++17 -O3 -pthread -Iinclude benchmark/benchmark.cpp -o benchmark
./benchmark
```

The benchmark transfers 5,000,000 `int` values through a `SPSC_Ring_Buffer<int, 1024>` from one thread to another and reports:

- total time
- throughput (million messages per second)
- average latency per message (ns)
- a checksum to verify every value arrived

### Sample results

Results depend heavily on CPU, core placement, compiler flags, and system load.

```
Messages:        5000000
Total time:      0.0508344 s
Throughput:      98.3586 Million msg/s
Latency / msg:   10.1669 ns
```

| CPU | Environment | Compiler | Throughput | Latency / msg |
|-----|-------------|----------|------------|---------------|
| Intel Core i5-12450H (6 cores / 12 threads) | WSL2 (Linux on Windows) | _e.g. GCC 13 -O3_ | 98.4 M msg/s | 10.2 ns |

_Latency / msg is total time divided by message count (i.e. inverse throughput), not per-message round-trip latency._

## Design Notes

- **Bitmask indexing**: with `N` a power of two, `i % N == i & (N - 1)`, which avoids a division.
- **Memory ordering (SPSC)**:
  - The producer writes the element, then publishes it with a `release` store to `tail`.
  - The consumer reads `tail` with `acquire`, guaranteeing it sees the element written before the publish.
  - The consumer frees a slot with a `release` store to `head`, which the producer reads with `acquire`.
  - Each thread reads its own index with `relaxed`, since only that thread writes it.
- **False sharing**: `head` and `tail` are each `alignas(64)`, so the producer and consumer don't invalidate each other's cache line on every update.

## Extra Notes

- `rb::Ring_Buffer` is **not** thread-safe.
- `rb::SPSC_Ring_Buffer` supports one producer and one consumer only.
- Elements are copied, so `T` must be trivially copyable.
- Capacity is fixed at compile time.
- The 64-byte cache line size is assumed; adjust `CacheLine` for architectures where it differs.
