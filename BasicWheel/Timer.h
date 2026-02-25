#pragma once
#include "Timer_Global_Define.h"

class Timer {
private:
    // 最小堆存储任务
    std::priority_queue<TimerTask,
        std::vector<TimerTask>,
        std::greater<TimerTask>> task_queue_;

    std::unordered_map<uint64_t, std::shared_ptr<TimerTask>> task_map_;
    std::mutex mutex_;
    std::condition_variable cv_;
    std::thread worker_thread_;
    std::atomic<bool> running_{ true };
    std::atomic<uint64_t> next_id_{ 1 };

public:
    Timer();

    ~Timer();

    // 添加任务
    uint64_t scheduleOnce(Duration delay, TimerCallback callback);

    uint64_t schedulePeriodic(Duration interval, TimerCallback callback);

    bool cancel(uint64_t task_id);

    void stop();

private:
    uint64_t schedule(Duration delay, Duration interval, TimerCallback callback);

    void workerLoop();
};
