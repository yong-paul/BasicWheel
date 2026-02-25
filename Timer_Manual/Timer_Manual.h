#pragma once
#include <functional>
#include <chrono>
#include <memory>
#include <queue>
#include <vector>
using TimerTaskCallBack = std::function<void()>;
using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;
using Duration = Clock::duration;
struct TimerTask
{
	uint64_t m_id;
	Duration m_duration;
	TimePoint m_endpoint;
	TimerTaskCallBack m_callback;
	bool m_cancelled;
	bool operator > (const TimerTask& othertask) const
	{
		return m_endpoint > othertask.m_endpoint;
	}
};


class Timer_Manual
{
private:
	std::priority_queue<TimerTask, std::vector<TimerTask>, std::greater<TimerTask>> m_taskque;
public:

	Timer_Manual()
	{

	}
};

