#pragma once
#include <array>
#include <cstddef>

enum class FullPolicy{
    Reject, Overwrite
};
template <typename T, std::size_t N, FullPolicy Policy = FullPolicy::Reject>
class RingBuffer{
    static_assert(N > 0, "Buffer size must be greater than 0");
    private:
        std::array<T, N> data{};
        std::size_t head = 0;
        std::size_t tail = 0;
        std::size_t count = 0;
        std::size_t overrunCount = 0;
    public:
        bool empty() const noexcept { return count == 0; }
        bool full() const noexcept { return count == N; }
        static constexpr std::size_t capacity() noexcept { return N; }
        std::size_t size() const noexcept { return count; }
        std::size_t getOverrunCount() const noexcept { return overrunCount; }
    void clear() noexcept{
        head = 0;
        tail = 0;
        count = 0;
        overrunCount = 0;
    }
    bool push(const T& value){
        if (full()){
            if constexpr (Policy == FullPolicy::Reject){
                return false;
            } else{
                head = (head + 1) % N;
                --count;
                ++overrunCount;
            }
        }
        data[tail] = value;
        tail = (tail + 1) % N;
        ++count;
        return true;
    }
    bool pop(T& value){
        if (empty()){
            return false;
        }
        value = data[head];
        head = (head + 1) % N;
        --count;
        return true;
    }
    bool peek(T& value) const noexcept(noexcept(value = data[head])){
        if (empty()){
            return false;
        }
        value = data[head];
        return true;
    }
};
