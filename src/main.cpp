#include <fmt/core.h>
#include <sched.h>
#include <stdint.h>
#include <limits>
#include <thread>
#include <random>
#include <vector>

#include <pthread.h>

constexpr uint32_t TARGET = 357913944;

int main()
{
    const uint32_t max_seed = std::numeric_limits<uint32_t>::max();
    fmt::println("Number of seeds = {}", max_seed);

    // Leave a couple of cores free so I can keep watching youtube
    const auto processors = std::thread::hardware_concurrency() - 1;
    fmt::println("Number of processors = {}", processors);

    const auto work_per_thread = max_seed / processors;
    const auto leftover_work = max_seed & processors;
    fmt::println("Seeds per core = {}, with {} leftover", work_per_thread, leftover_work);

    std::atomic<bool> done_flag = false;

    const auto thread_func = [&done_flag, work_per_thread, leftover_work, processors](auto thread_id){
        // Set CPU affinity so that this thread doesn't jump around to different cores
        cpu_set_t cpuset;
        CPU_ZERO(&cpuset);
        CPU_SET(thread_id, &cpuset);
        pthread_t current_thread = pthread_self();
        if(pthread_setaffinity_np(current_thread, sizeof(cpu_set_t), &cpuset) != 0)
        {
            fmt::println("Failed to set affinity of thread {}. Exiting...", thread_id);
            return;
        }
        
        uint32_t this_thread_work = work_per_thread;
        const uint32_t start = this_thread_work * thread_id;
        
        // If this is the last thread, add the left over work to it
        if(thread_id == processors - 1)
        {
            this_thread_work += leftover_work;
        }

        // Setup our rng
        std::mt19937 rng{};


        uint32_t rng_result = 0;

        for(size_t i = start; i < this_thread_work + start; i++)
        {
            // If the flag hasn't been set, check our seed
            if(!done_flag.load())
            {
                rng.seed(i);
                rng_result = rng();

                if(rng_result == TARGET)
                {
                    fmt::println("Found original seed! Seed = {}", i);
                    done_flag.store(true);
                }

            }
            else
            {
                break;
            }
        }

    };

    std::vector<std::thread> threads{};

    // Start our threads
    for(size_t tid = 0; tid < processors; tid++)
    {
        threads.push_back(std::thread{thread_func, tid});
    }

    // Wait for them to finish
    for(auto& thread : threads)
    {
        thread.join();
    }

    fmt::println("Done!");
}