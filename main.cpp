#include "ThreadPool.h"
#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <chrono>
#include <stdexcept>
#include <string>

int compute(int a, int b)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    return a + b;
}

void print_task(int id)
{
    std::cout << "[void task] id = " << id << std::endl;
}

int throw_task(int x)
{
    if (x < 0)
    {
        throw std::runtime_error("negative number not allowed!");
    }
    return x * x;
}

static std::mutex g_print_mutex;

void safe_print(const std::string& msg)
{
    std::lock_guard<std::mutex> lk(g_print_mutex);
    std::cout << msg << std::endl;
}

void test_basic_return()
{
    safe_print("\n=== Test 1: basic return ===");
    ThreadPool pool(4);

    auto f1 = pool.submit(compute, 3, 5);
    auto f2 = pool.submit(compute, 10, 20);

    std::cout << "3 + 5 = " << f1.get() << std::endl;
    std::cout << "10 + 20 = " << f2.get() << std::endl;
}

void test_lambda()
{
    safe_print("\n=== Test 2: lambda ===");
    ThreadPool pool(2);

    int base = 100;
    auto f = pool.submit([&base](int x) { return base + x; }, 42);

    std::cout << "lambda result: " << f.get() << std::endl;
}

void test_void_task()
{
    safe_print("\n=== Test 3: void task ===");
    ThreadPool pool(2);

    auto f = pool.submit(print_task, 1);
    f.get();
    std::cout << "void task done" << std::endl;
}

void test_exception()
{
    safe_print("\n=== Test 4: exception propagation ===");
    ThreadPool pool(2);

    auto f = pool.submit(throw_task, -5);
    try
    {
        std::cout << "result: " << f.get() << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cout << "caught exception: " << e.what() << std::endl;
    }
}

void test_concurrent_submit()
{
    safe_print("\n=== Test 5: concurrent submit ===");
    ThreadPool pool(10);

    const int task_count = 50;
    std::vector<std::thread> producers;
    std::mutex result_mutex;
    int total = 0;

    for (int i = 0; i < task_count; ++i)
    {
        producers.emplace_back([i, &pool, &result_mutex, &total] {
            int res = pool.submit(compute, i, 1).get();

            std::lock_guard<std::mutex> lk(result_mutex);
            total += res;
        });
    }

    for (auto& t : producers)
    {
        if (t.joinable()) t.join();
    }

    std::cout << "expected total: 1275, actual total: " << total << std::endl;
}

void test_max_thread_limit()
{
    safe_print("\n=== Test 6: max thread limit ===");
    try
    {
        ThreadPool pool(11);
        std::cout << "ERROR: should have thrown!" << std::endl;
    }
    catch (const std::invalid_argument& e)
    {
        std::cout << "caught expected exception: " << e.what() << std::endl;
    }
}

void test_argument_passing()
{
    safe_print("\n=== Test 7: argument passing ===");
    ThreadPool pool(2);

    std::string s = "hello";
    auto f1 = pool.submit([](std::string str) { return str + " world"; }, s);
    auto f2 = pool.submit([](std::string str) { return str + " moved"; }, std::move(s));

    std::cout << "f1: " << f1.get() << std::endl;
    std::cout << "f2: " << f2.get() << std::endl;
}

int main()
{
    try
    {
        test_basic_return();
        test_lambda();
        test_void_task();
        test_exception();
        test_concurrent_submit();
        test_max_thread_limit();
        test_argument_passing();

        safe_print("\n=== All tests passed ===");
    }
    catch (const std::exception& e)
    {
        std::cerr << "unexpected exception in main: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
