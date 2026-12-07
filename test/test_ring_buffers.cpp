#include <cassert>
#include <iostream>
#include<thread>
#include "ring_buffer.hpp"
#include "spsc_ring_buffer.hpp"

static int num_of_fails = 0;
#define CHECK(cond)                                                             \
    do{                                                                         \
        if(!(cond)){                                                            \
            std::cout<<"Failed"<< #cond << "Line: "<< __LINE__ <<std::endl;     \
            ++num_of_fails;                                                     \
        }                                                                       \
}while(0);


void test_ring_buffer(){
    rb::Ring_Buffer<int, 4> buffer;
    CHECK(buffer.empty());
    CHECK(!buffer.full());

    CHECK(buffer.capacity());

    CHECK(buffer.push_back(10));
    CHECK(buffer.push_back(20));
    CHECK(buffer.push_back(30));
    CHECK(!buffer.push_back(40));
   
    CHECK(buffer.size() == 3);

    int elem;
    CHECK(buffer.pop_front(elem) && elem == 10);
    CHECK(buffer.pop_front(elem) && elem == 20);
    CHECK(buffer.pop_front(elem) && elem == 30);
    CHECK(!buffer.pop_front(elem));
    CHECK(buffer.empty());

}

void test_spsc_single_thread(){
    rb::SPSC_Ring_Buffer<int,4> buffer;
    CHECK(buffer.push_back(10));
    CHECK(buffer.push_back(20));
    CHECK(buffer.push_back(30));
    int elem;
    CHECK(buffer.pop_front(elem) && elem == 10);
    CHECK(buffer.pop_front(elem) && elem == 20);
    CHECK(buffer.pop_front(elem) && elem == 30);
    CHECK(!buffer.pop_front(elem));
}

void test_spsc_threads(){
    rb::SPSC_Ring_Buffer<int, 1024> buffer;
    constexpr int64_t count = 1'000'000;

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
    
    const std::int64_t expected_sum = (count)*(count-1)/2;
    CHECK(sum == expected_sum);
}


int main(){
    test_ring_buffer();
    test_spsc_single_thread();
    test_spsc_threads();

    if(num_of_fails == 0){
        std::cout<<"All test case passed"<<"\n";
        
    }else{
        std::cout<<num_of_fails<<" failed tests";
    }
}