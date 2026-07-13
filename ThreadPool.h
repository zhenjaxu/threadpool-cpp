#pragma once

#include <vector>
#include <thread>
#include <functional>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <future>
#include <memory>
#include <stdexcept>

// 简易线程池：提交任意任务，通过 std::future 获取结果
class ThreadPool
{
public:
    // num 为工作线程数量，超过 maxNum（默认 10）会抛异常
    explicit ThreadPool(size_t num=10);         // 创建线程池，消费任务
    ~ThreadPool();

    // 提交任务，返回期物
    template<typename F, typename... Args>
    auto submit(F&& f, Args&&... args)
        -> std::future<decltype(f(args...))>
    {
        using return_type = decltype(f(args...));       // decltype推导表达式类型

        // packaged_task 不可拷贝，所以用 shared_ptr 包装后再存入任务队列
        // bind 将参数与函数绑定，封装成 packaged_task
        auto task_ptr = std::make_shared<std::packaged_task<return_type()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );

        std::future<return_type> result = task_ptr->get_future();

        {
            std::unique_lock<std::mutex> lk(mut);
            if (stop)
            {
                throw std::runtime_error("thread pool stopped!");
            }
            tasks.emplace([task_ptr]{ (*task_ptr)(); });
        }

        cv.notify_one();
        return result;
    }

private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;
    bool stop;
    std::mutex mut;
    std::condition_variable cv;
    size_t maxNum;
};
