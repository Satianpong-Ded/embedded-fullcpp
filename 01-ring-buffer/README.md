# 01 - Ring Buffer (C++17, No Heap)

A fixed-size, template-based ring buffer (circular buffer) written with embedded firmware development in mind. It uses no dynamic memory allocation, no exception-based error handling, and provides compile-time configurable full-buffer behaviour.

A small UART receive simulation demonstrates how the ring buffer can be used between an interrupt handler and a main loop.

## Build and Run

```bash
make            # Build demo and tests
make test       # Build and run unit tests
make run        # Run the UART demo
make sanitize   # Run tests with AddressSanitizer and UBSan
make clean      # Remove build files
```

Requires `g++` (C++17) and `make`. Developed on Ubuntu (WSL2).

## Features

- `RingBuffer<T, N, Policy>`: Capacity `N` is a compile-time constant (`static_assert(N > 0)`).
- Uses `std::array<T, N>` for fixed-size storage inside the object.
- No dynamic memory allocation (`new`, `malloc`, or `std::vector`) and no exception-based error handling.
- Two full-buffer policies, selected at compile time using `if constexpr`:
  - `FullPolicy::Reject` (default): `push()` returns `false` when full, leaving existing data unchanged.
  - `FullPolicy::Overwrite`: The oldest element is overwritten to make room, and `getOverrunCount()` is incremented.
- API: `push`, `pop`, `peek`, `empty`, `full`, `size`, `capacity`, `clear`, and `getOverrunCount`.
- Supports default-constructible, copy-assignable types. Tested with `uint8_t`, `int32_t`, and a custom struct.

## Project Structure

```text
01-ring-buffer/
├── include/ring_buffer.hpp     # Ring buffer implementation (header-only)
├── src/main.cpp                # UART receive demo
├── tests/test_ring_buffer.cpp  # Unit tests using plain assert
├── Makefile                    # Build, test, run, sanitize, and clean
└── README.md
```

## Test Results

```text
$ make test
[PASS] Empty, Full, and Capacity
[PASS] Push Full / Pop Empty
[PASS] Reject Preserves Existing Data
[PASS] FIFO
[PASS] Repeated Wrap-around
[PASS] Wrap-around With Pending Data
[PASS] Overwrite Multiple Rounds
[PASS] Peek Does Not Remove Data
[PASS] Clear Resets Buffer and Overrun Count
[PASS] uint8_t
[PASS] int32_t
[PASS] Struct Data

All tests passed!
```

The same tests are intended to be run with AddressSanitizer and UndefinedBehaviorSanitizer using:

```bash
make sanitize
```

The tests use `assert`, so they must not be built with `-DNDEBUG`. The Makefile does not define this macro.

## Demo Output

The UART demo simulates receiving data through a 16-byte ring buffer.

- `uartRxISR()` simulates the interrupt handler and pushes incoming bytes into the buffer.
- `processUART()` simulates the main loop, which reads bytes and assembles lines ending in `\n` using a fixed 32-character array.

```text
=== Normal UART ===
UART Received: TEMP=25

=== Buffer Full Test ===
Buffer full: true
Dropped bytes: 10
Resynchronized: true

=== Recovery ===
UART Received: UART OK
```

A 26-byte message is sent into a 16-byte buffer. The first 16 bytes are stored, while the remaining 10 bytes are dropped. The receiver then resynchronizes at the next newline, allowing the following message to be received correctly.

## Design Decisions

### 1. Why No Heap Allocation?

Embedded firmware often avoids `malloc` and `new` because dynamic allocation can cause memory fragmentation, unpredictable allocation behaviour, and runtime allocation failures.

Using `std::array<T, N>` keeps the buffer size fixed and known at compile time. The buffer is stored directly inside the object, which can be placed on the stack or in static/global memory.

This makes memory usage predictable and avoids runtime heap allocation by the ring buffer implementation. The UART demo also uses fixed-size storage for its receive state. `iostream` is used only for output in the PC simulation.

### 2. Why Use a `count` Variable Instead of Leaving One Slot Empty?

There are two common approaches to distinguish a full buffer from an empty buffer when `head == tail`:

| | `count` Variable (Used Here) | One-Empty-Slot Design |
|---|---|---|
| Full condition | `count == N` | `(tail + 1) % N == head` |
| Empty condition | `count == 0` | `head == tail` |
| Usable capacity | `N` | `N - 1` |
| Shared state | Producer and consumer both update `count` | Producer updates `tail`, consumer updates `head` |

I chose the `count` approach because it is simple, uses the full buffer capacity, and is easy to test.

However, both `push()` and `pop()` modify `count`. These operations are read-modify-write operations, which can cause race conditions if an interrupt modifies the value while the main loop is updating it.

For example, if the main loop is executing `count--` and an interrupt occurs during that operation, the final value may become incorrect.

Using `volatile` alone does not make these operations atomic or prevent race conditions.

For a real ISR-to-main-loop implementation, I would consider a single-producer, single-consumer (SPSC) design using separate read and write indices. Depending on the target MCU, synchronization could use suitable lock-free atomic operations, memory-ordering guarantees, or short critical sections that temporarily disable interrupts.

The synchronization method must be verified for the target hardware. For this project, the simpler `count` implementation is sufficient because the demo is single-threaded.

### 3. Overwrite Policy: Return Value and Overrun Counter

In `Overwrite` mode, `push()` returns `true` because the new element is stored successfully, even though the oldest element is discarded.

The `getOverrunCount()` function reports how many elements have been overwritten.

I chose a counter instead of a more complex return type to keep the interface consistent between both policies and make data loss easy to monitor.

### 4. `clear()` Also Resets the Overrun Counter

`clear()` resets `head`, `tail`, `count`, and `overrunCount` to zero.

This means the buffer and its overrun statistics start fresh together. If the application needs to preserve the loss history after clearing the buffer, the counter should be managed separately.

The unit tests document this behaviour.

### 5. Requirements on `T`

The internal storage is declared as:

```cpp
std::array<T, N> data{};
```

Therefore, `T` must be default-constructible.

The implementation also uses assignment when pushing, popping, and peeking elements, so `T` must be copy-assignable.

### 6. UART Overflow Handling in the Demo

When `push()` fails, the simulated ISR sets an `overflowed` flag and ignores incoming bytes until the next newline (`\n`).

The main loop then discards the buffered data and the incomplete line before normal reception resumes.

The newline that marks the end of the corrupted line is also discarded, allowing the receiver to start with the next complete message.

Trade-offs of this approach:

- Prevents incomplete or corrupted lines from being delivered as valid messages.
- Discards all remaining buffered data during recovery, including complete lines that have not yet been processed.
- A more precise implementation could preserve complete lines and discard only the incomplete one.
- Lines longer than 32 characters are detected and discarded at the next newline instead of overflowing the fixed-size array.

## Limitations

- The ring buffer is not thread-safe and is not safe for concurrent ISR and main-loop access without synchronization.
- The demo's `UartState` fields, such as `overflowed` and `resyncComplete`, are shared between the simulated ISR and main loop. A real hardware implementation would need appropriate synchronization for these fields as well.
- The `%` operator is used for wrap-around for readability. For power-of-two capacities, a bit-mask operation may be more efficient on some MCUs, provided the implementation is adjusted accordingly.
- The UART implementation is a PC simulation, not a hardware UART driver.
- The project does not use `-fno-exceptions`; it simply does not rely on exceptions for its normal error handling.

## Tools

- C++17
- GNU g++
- GNU Make
- AddressSanitizer (ASan)
- UndefinedBehaviorSanitizer (UBSan)
