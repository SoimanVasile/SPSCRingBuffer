#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <emmintrin.h>
#include <type_traits>
#include <immintrin.h>
#include "cacheline.h"

template <typename T, std::size_t N>
requires ((N & (N - 1)) == 0 && N > 0 && std::is_trivially_destructible_v<T> && std::is_trivially_copyable_v<T>)
struct RingBuffer{
    static constexpr std::size_t MASK = N-1;


    // Separated the cacheline which the producer needed and the consumer
    // cached_tail will represent the last index which the producer read and it will read tail again when with the cached_tail says that the buffer is full
    alignas(CACHELINE) std::atomic_size_t head_{0};
    size_t cached_tail_{0};
    
    // cached_head will be read when the consumer thinks that the buffer is empty
    alignas(CACHELINE) std::atomic_size_t tail_{0};
    size_t cached_head_{0};
    
    // The buffer with all the information
    alignas(CACHELINE) T buffer_[N]{};

    [[nodiscard]] bool try_push(const T& info) noexcept{
        size_t head = this->head_.load(std::memory_order::relaxed);

        if (head - cached_tail_ == N){
            size_t real_tail = tail_.load(std::memory_order::acquire);
            
            if (head - real_tail == N){
                return false;
            }


            cached_tail_ = real_tail;
        }

        buffer_[head & MASK] = info;
        head_.store(head + 1, std::memory_order::release);
        return true;
    }

    [[nodiscard]] bool try_pop(T& get_item) noexcept{
        size_t tail = this->tail_.load(std::memory_order::relaxed);

        if (tail - cached_head_ == 0){
            size_t real_head = head_.load(std::memory_order::acquire);

            if (tail - real_head == 0){
                return false;
            }

            cached_head_ = real_head;
        }

        get_item = buffer_[tail & MASK];
        tail_.store(tail + 1, std::memory_order::release);

        return true;
    }


    void push(const T& item) noexcept{
        while (!this->try_push(item)){
            _mm_pause();
        }
    }

    T pop() noexcept{
        T item;
        while(!try_pop(item)){
            _mm_pause();
        }

        return item;
    }
};

consteval void verify_ring_buffer_layout() {
    using Self = RingBuffer<uint64_t, 1024>;
    static_assert(std::is_standard_layout_v<Self>);
    static_assert(alignof(Self) == 64);
    static_assert(offsetof(Self, head_) == 0);
    static_assert(offsetof(Self, cached_tail_) == 8);
    static_assert(offsetof(Self, tail_) == 64);
    static_assert(offsetof(Self, cached_head_) == 72);
    static_assert(offsetof(Self, buffer_) == 128);
    static_assert(noexcept(std::declval<Self>().pop()));
    static_assert(noexcept(std::declval<Self>().try_pop(std::declval<uint64_t&>())));
    static_assert(noexcept(std::declval<Self>().try_push(std::declval<uint64_t&>())));
}

static_assert([] {verify_ring_buffer_layout(); return true;}());
