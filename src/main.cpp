#include "ringbuffer.h"
#include "data.h"
#include <ctime>
#include <memory>
#include <random>
#include <iostream>
#include <thread>

static constexpr size_t N = 10000000;


void push(std::shared_ptr<RingBuffer<Info, 1024>> ring, Info initial_info){
    std::random_device dev;
    std::mt19937 rng(dev());
    std::uniform_int_distribution<std::mt19937::result_type> dist(-5,5);


    for (size_t i{1}; i <= 1024; i++){
        ring->push(initial_info);
        initial_info.timestamp++;
        initial_info.price += dist(rng);
        if (i % 25 == 0){
            std::cout<<i<<" -- "<<initial_info.timestamp << " -- "<<initial_info.price<<'\n';
        }
    }

    using namespace std::chrono_literals;
    std::this_thread::sleep_for(2000ms);

    ring->push(initial_info);
}

void pop(std::shared_ptr<RingBuffer<Info, 1024>> ring){
    
    using namespace std::chrono_literals;
    std::this_thread::sleep_for(2000ms);

    Info info;
    for (size_t i{0}; i <= 1025; i++){
        info = ring->pop();

        if (i % 25 == 0){
            std::cout<<i<<" -- "<<info.timestamp << " -- "<<info.price<<'\n';
        }
    }
}

int main(){
    auto shared_ptr = std::make_shared<RingBuffer<Info, 1024>>(1);

    Info initial_info{1000, 10000};
    
    std::thread producer(push, shared_ptr, initial_info);
    std::thread consumer(pop, shared_ptr);


    producer.join();
    consumer.join();
}
