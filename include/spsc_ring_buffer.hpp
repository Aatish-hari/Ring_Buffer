#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <type_traits>
#include <iostream>

namespace rb{
constexpr bool is_spscrb_size_power_of_two(std::size_t N){
    return N>0 && (N & (N-1)) == 0;
}

template<typename T, std::size_t N>
class SPSC_Ring_Buffer{
    static_assert(is_spscrb_size_power_of_two(N), "SPSC_Ring_Buffer size must be power of 2");         
    static_assert(std::is_trivially_copyable_v<T>, "Ring_Buffer must be trivially copyable");

    std::array<T, N> buffer{};
    
    // 64 bytes is a common cache-line size on modern x86-64 CPUs.
    static constexpr std::size_t CacheLine = 64;
    
    // seting head and tail on separate cache lines prevents false sharing between
    // the producer thread (writes tail) and consumer thread (writes head).
    alignas(CacheLine) std::atomic<std::size_t> head = 0;
    alignas(CacheLine) std::atomic<std::size_t> tail = 0;


    public:
        bool push_back(const T& elem){
            const std::size_t curr_tail = tail.load(std::memory_order_relaxed);
            const std::size_t next = (curr_tail+1)&(N-1);

            // acquire: ensure we see the consumer's latest head update
            if(next == head.load(std::memory_order_acquire)){
                
                return false; //buffer full
            }

            buffer[curr_tail] = elem;

            // release: Publishes all previous writes so the consumer
            // can safely see the data after observing the updated tail.
            tail.store(next, std::memory_order_release); //

            return true;
        }

        bool pop_front(T& item){

            const std::size_t curr_head = head.load(std::memory_order_relaxed);

             // acquire: observe the producer's published tail update
            if (curr_head == tail.load(std::memory_order_acquire)) return false;  // empty
            item = buffer[curr_head];

            // release: publish that the slot is free for the producer
            head.store((curr_head + 1) & (N - 1), std::memory_order_release);
            return true;
        }

        //one slot is reserved to distinguish full from empty
        static constexpr std::size_t capacity() { return N; }
};

}