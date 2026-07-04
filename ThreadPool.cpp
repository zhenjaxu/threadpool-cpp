#include "ThreadPool.h"

ThreadPool::ThreadPool(size_t num)
    : stop(false)
{
    if (num > maxNum)
    {
        throw std::invalid_argument("thread number exceeds maximum limit");
    }

    for (size_t i = 0; i < num; ++i)
    {
        workers.emplace_back([this] {
            while (true)
            {
                std::function<void()> task;

                {
                    std::unique_lock<std::mutex> lk(mut);
                    cv.wait(lk, [this] { return stop || !tasks.empty(); });

                    if (stop && tasks.empty())
                    {
                        return;
                    }

                    task = std::move(tasks.front());
                    tasks.pop();
                }

                task();
            }
        });
    }
}

ThreadPool::~ThreadPool()
{
    {
        std::unique_lock<std::mutex> lk(mut);
        stop = true;
    }

    cv.notify_all();

    for (auto& worker : workers)
    {
        if (worker.joinable())
        {
            worker.join();
        }
    }
}
