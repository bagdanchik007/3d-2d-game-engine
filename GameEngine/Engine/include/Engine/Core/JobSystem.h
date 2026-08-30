#pragma once

#include "Engine/Core/Assert.h"

#include <condition_variable>
#include <functional>
#include <future>
#include <mutex>
#include <queue>
#include <thread>
#include <type_traits>
#include <vector>

namespace Engine
{
    class JobSystem
    {
    public:
        explicit JobSystem(std::size_t threadCount = DefaultThreadCount());
        ~JobSystem();

        JobSystem(const JobSystem&) = delete;
        JobSystem& operator=(const JobSystem&) = delete;

        template <typename Func, typename... Args>
        auto Submit(Func&& func, Args&&... args) -> std::future<std::invoke_result_t<Func, Args...>>
        {
            using ReturnType = std::invoke_result_t<Func, Args...>;

            auto boundTask = std::bind(std::forward<Func>(func), std::forward<Args>(args)...);
            auto task = std::make_shared<std::packaged_task<ReturnType()>>(std::move(boundTask));
            std::future<ReturnType> resultFuture = task->get_future();

            {
                const std::lock_guard<std::mutex> lock(m_QueueMutex);
                ENGINE_CORE_ASSERT(!m_ShuttingDown, "JobSystem::Submit called after shutdown was requested");
                m_Jobs.emplace([task]() { (*task)(); });
            }
            m_Condition.notify_one();

            return resultFuture;
        }

        [[nodiscard]] std::size_t GetThreadCount() const noexcept { return m_Threads.size(); }

        [[nodiscard]] static std::size_t DefaultThreadCount() noexcept
        {
            const unsigned int detected = std::thread::hardware_concurrency();
            return detected > 0 ? detected : 1;
        }

    private:
        void WorkerLoop();

        std::vector<std::thread> m_Threads;
        std::queue<std::function<void()>> m_Jobs;
        std::mutex m_QueueMutex;
        std::condition_variable m_Condition;
        bool m_ShuttingDown = false;
    };

} // namespace Engine
