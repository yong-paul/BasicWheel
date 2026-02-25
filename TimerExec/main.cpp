#include "Timer.h"
#include <iostream>
#include <functional>
#include <chrono>
#include <queue>
#include <unordered_map>
#include <mutex>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <memory>
#include <sstream>
#include <iomanip>

// 获取当前线程ID的字符串表示
std::string getThreadId() {
    std::stringstream ss;
    ss << "0x" << std::hex << std::setw(16) << std::setfill('0')
        << std::this_thread::get_id();
    return ss.str();
}

// 或者使用更简洁的方法
std::string getThreadIdSimple() {
    std::stringstream ss;
    ss << std::this_thread::get_id();
    return ss.str();
}

// 获取当前时间的字符串表示
std::string getCurrentTime() {
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    auto timer = std::chrono::system_clock::to_time_t(now);

    // 使用localtime_s替代localtime
    struct tm bt;
    localtime_s(&bt, &timer);  // Windows安全版本

    std::ostringstream oss;
    oss << std::put_time(&bt, "%H:%M:%S");
    oss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return oss.str();
}

int main() {
    std::cout << "[" << getCurrentTime() << "][Main Thread " << getThreadIdSimple()
        << "] Timer started. Tasks scheduled..." << std::endl;

    Timer timer;

    // 添加一次性任务
    auto task1 = timer.scheduleOnce(std::chrono::seconds(1), []() {
        std::cout << "[" << getCurrentTime() << "][Callback Thread " << getThreadIdSimple()
            << "] One-time task executed" << std::endl;
        });

    // 添加周期性任务
    auto task2 = timer.schedulePeriodic(std::chrono::seconds(2), []() {
        static int count = 0;
        std::cout << "[" << getCurrentTime() << "][Callback Thread " << getThreadIdSimple()
            << "] Periodic task execution #" << ++count << std::endl;
        });

    // 立即执行的任务
    auto task3 = timer.scheduleOnce(std::chrono::milliseconds(100), []() {
        std::cout << "[" << getCurrentTime() << "][Callback Thread " << getThreadIdSimple()
            << "] Immediate task executed" << std::endl;
        });

    // 嵌套任务：在回调中再添加任务
    auto task4 = timer.scheduleOnce(std::chrono::seconds(3), [&timer]() {
        std::cout << "[" << getCurrentTime() << "][Callback Thread " << getThreadIdSimple()
            << "] Nested task executed, adding new task..." << std::endl;

        // 在回调中添加新任务
        timer.scheduleOnce(std::chrono::seconds(1), []() {
            std::cout << "[" << getCurrentTime() << "][Callback Thread " << getThreadIdSimple()
                << "] Task added from callback executed" << std::endl;
            });
        });

    // 运行10秒
    std::cout << "[" << getCurrentTime() << "][Main Thread " << getThreadIdSimple()
        << "] Main thread sleeping for 10 seconds..." << std::endl;

    std::this_thread::sleep_for(std::chrono::seconds(10));

    // 取消周期性任务
    std::cout << "[" << getCurrentTime() << "][Main Thread " << getThreadIdSimple()
        << "] Cancelling periodic task..." << std::endl;

    timer.cancel(task2);

    std::cout << "[" << getCurrentTime() << "][Main Thread " << getThreadIdSimple()
        << "] Periodic task cancelled. Waiting 3 seconds..." << std::endl;

    std::this_thread::sleep_for(std::chrono::seconds(3));

    std::cout << "[" << getCurrentTime() << "][Main Thread " << getThreadIdSimple()
        << "] Test completed. Timer will be destroyed." << std::endl;

    return 0;
}