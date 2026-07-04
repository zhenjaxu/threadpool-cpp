# ThreadPool

基于 C++11 实现的轻量级线程池，支持提交任意签名的任务，并通过 `std::future` 异步获取结果。

## 特性

- 模板化的 `submit(F&& f, Args&&... args)`，自动推导返回值类型。
- 基于 `std::future` 获取任务结果，任务内部抛出的异常会传递回调用方。
- 内部任务队列使用 `std::function<void()>` 进行类型擦除。
- 析构函数通过 RAII 机制安全停止：设置停止标志并等待所有工作线程退出。
- 构造函数限制最大工作线程数量，超出时抛出 `std::invalid_argument`。

## 环境

- 编译器：MinGW-w64 g++ 16.1.0
- 操作系统：Windows
- 构建方式：`g++`命令

## 编译运行
```bash
g++ -std=c++17 -pthread main.cpp ThreadPool.cpp -o threadpool
./threadpool
```

![1783148717253](image/README/1783148717253.png)

## 使用示例

```cpp
#include "ThreadPool.h"
#include <iostream>

int add(int a, int b) { return a + b; }

int main()
{
    ThreadPool pool(4);

    auto f1 = pool.submit(add, 2, 3);
    auto f2 = pool.submit([] { return 42; });

    std::cout << f1.get() << " " << f2.get() << std::endl;
    return 0;
}
```

## 实现说明

- `submit` 为模板函数，完整实现位于 `ThreadPool.h` 中，以便调用方实例化具体类型。
- `std::packaged_task` 不可拷贝，因此通过 `std::shared_ptr` 管理，并复制到队列中的 lambda 内以保持任务对象存活。
- 默认最大工作线程数为 10。

## 测试

`main.cpp` 包含以下测试用例：

1. 普通函数返回值任务
2. 带捕获的 lambda 任务
3. 返回 `void` 的任务
4. 通过 `std::future` 传播异常
5. 50 个生产者线程并发提交任务
6. 工作线程数量上限检查
7. 左值 / 右值参数传递

运行成功后输出 `All tests passed`。
