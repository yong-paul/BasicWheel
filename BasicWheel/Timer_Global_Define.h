#pragma once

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
#include <vector>

using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;
using Duration = Clock::duration;
using TimerCallback = std::function<void()>;

// 定时任务结构
struct TimerTask {
    uint64_t id;                    // 任务ID
    TimePoint expire_time;          // 过期时间
    Duration interval;              // 间隔时间（0表示一次性任务）
    TimerCallback callback;         // 回调函数
    bool cancelled = false;         // 是否被取消

    // 最小堆比较函数
    bool operator>(const TimerTask& other) const {
        return expire_time > other.expire_time;
    }
};