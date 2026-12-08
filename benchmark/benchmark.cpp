#include<iostream>
#include<thread>
#include<chrono>
#include<cstdint>

#include "spsc_ring_buffer.hpp"

int main(){
    
    rb::SPSC_Ring_Buffer<int, 1024> buffer;
    constexpr std::int64_t count = 5'000'000;

    auto start = std::chrono::high_resolution_clock::now();
    std::thread producer([&](){
        for(int i = 0 ; i<count ; ++i){
            while(!buffer.push_back(i)){/*fill until space*/}
        }
    });

    std::int64_t sum = 0;

    std::thread consumer([&](){
        int elem;
        for(int i = 0 ; i<count ; ++i){
            while(!buffer.pop_front(elem)){/*pop until element*/}
            sum += elem; 
        }
    });

    producer.join();
    consumer.join();

    auto end = std::chrono::high_resolution_clock::now();
    auto ns  = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();

    const double seconds   = ns / 1e9;      //1sec = 10^9 ns, 1e9 = 10^9;   
    const double msgs_per_s = count / seconds;
    const double ns_per_msg = static_cast<double>(ns) / count;

    std::cout << "Messages:        " << count               << "\n";
    std::cout << "Total time:      " << seconds      << " s\n";
    std::cout << "Throughput:      " << msgs_per_s / 1e6 << " Million msg/s\n"; //no. of elements transferred from producer to consumer per second
    std::cout << "Latency / msg:   " << ns_per_msg   << " ns\n";                //Average time per transferred element
    std::cout << "Checksum:        " << sum                  << "\n";

    return 0;
}