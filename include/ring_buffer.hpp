#pragma once

#include<iostream>
#include<array>
#include <type_traits>

// N must be a power of two so index wrapping uses a bitmask (& (N-1))
// instead of a modulo, which is significantly faster.
namespace rb{

constexpr bool is_size_power_of_two(std::size_t N){
    return N>0 && (N & (N-1)) == 0;
}

template<typename T, std::size_t N>
class Ring_Buffer{
    static_assert(is_size_power_of_two(N), "Ring_Buffer Size must be power of 2, cause we like speed");
    static_assert(std::is_trivially_copyable_v<T>, "Ring_Buffer must be trivially copyable");

    std::array<T, N> buffer{};

    std::size_t head = 0;
    std::size_t tail = 0;


public:
// Fixed capacity N, stack-allocated, no heap allocation ever.
    bool push_back(const T& ele){
        std::size_t next = (tail + 1) & (N-1);
        if(next == head){
            return false; //buffer is full
        }
        buffer[tail] = ele;
        
        tail = next;
        return true;
    }

    bool pop_front(T& item){
        if(head == tail){
            
            return false;
        }
        
        item = buffer[head];
        head =(head+1) & (N-1);
        return true;
    }

    bool empty() const {return head == tail;}
    //   One slot is always kept empty to distinguish full from empty, so the
    //   usable capacity is N - 1.
    std::size_t size(){
        return (tail-head) & (N-1);
    }
    bool full() const { return ((tail + 1) & (N - 1)) == head;}
    constexpr std::size_t capacity() const { return N; }
};

}