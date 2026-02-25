#include "Timer.h"

Timer::Timer() {
    worker_thread_ = std::thread(&Timer::workerLoop, this);
}

Timer::~Timer() {
    stop();
}

// 添加任务
uint64_t Timer::scheduleOnce(Duration delay, TimerCallback callback) {
    return schedule(delay, Duration::zero(), std::move(callback));
}

uint64_t Timer::schedulePeriodic(Duration interval, TimerCallback callback) {
    return schedule(interval, interval, std::move(callback));
}

bool Timer::cancel(uint64_t task_id) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = task_map_.find(task_id);
    if (it != task_map_.end()) {
        it->second->cancelled = true;
        task_map_.erase(it);
        return true;
    }
    return false;
}

inline void Timer::stop() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        running_ = false;
    }
    cv_.notify_all();

    if (worker_thread_.joinable()) {
        worker_thread_.join();
    }
}

inline uint64_t Timer::schedule(Duration delay, Duration interval, TimerCallback callback) {
    auto task = std::make_shared<TimerTask>();
    task->id = next_id_++;
    task->expire_time = Clock::now() + delay;
    task->interval = interval;
    task->callback = std::move(callback);

    bool need_notify = false;

    {
        std::lock_guard<std::mutex> lock(mutex_);

        // 检查是否需要唤醒工作线程
        if (task_queue_.empty() ||
            task->expire_time < task_queue_.top().expire_time) {
            need_notify = true;
        }

        task_queue_.push(*task);
        task_map_[task->id] = task;
    }

    if (need_notify) {
        cv_.notify_one();
    }

    return task->id;
}

inline void Timer::workerLoop() {
    while (running_) {
        std::unique_lock<std::mutex> lock(mutex_);

        if (task_queue_.empty()) {
            // 没有任务，等待任意通知
            cv_.wait(lock, [this] {
                return !running_ || !task_queue_.empty();
                });
        }
        else {
            // 获取当前最早任务
            const auto& top_task = task_queue_.top();
            TimePoint wait_until_time = top_task.expire_time;

            // 等待直到：1)到达指定时间 2)被notify唤醒
            // 注意：这里不使用谓词，让wait_until自然超时或被唤醒
            auto status = cv_.wait_until(lock, wait_until_time);

            // 被notify唤醒但未超时，重新计算
            if (status == std::cv_status::no_timeout) {
                // 检查是否应该继续等待
                if (task_queue_.empty() ||
                    task_queue_.top().expire_time > Clock::now()) {
                    continue;
                }
            }
            // 超时：有任务到期，继续处理
        }

        if (!running_) break;

        // 处理所有到期任务
        auto now = Clock::now();
        while (!task_queue_.empty() &&
            task_queue_.top().expire_time <= now) {
            auto task = std::make_shared<TimerTask>(task_queue_.top());
            task_queue_.pop();

            // 从映射表移除
            task_map_.erase(task->id);

            lock.unlock();

            // 执行任务
            if (!task->cancelled) {
                try {
                    task->callback();
                }
                catch (...) {
                    // 忽略异常
                }
            }

            // 处理周期性任务
            if (!task->cancelled && task->interval > Duration::zero()) {
                std::lock_guard<std::mutex> lock(mutex_);
                auto new_task = std::make_shared<TimerTask>(*task);
                new_task->expire_time = Clock::now() + task->interval;

                // 重新插入堆中
                task_queue_.push(*new_task);
                task_map_[new_task->id] = new_task;
            }

            lock.lock();
            now = Clock::now();
        }
    }
}
