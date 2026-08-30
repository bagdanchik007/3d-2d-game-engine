#include "Engine/Core/JobSystem.h"

namespace Engine
{
    JobSystem::JobSystem(std::size_t threadCount)
    {
        ENGINE_CORE_ASSERT(threadCount > 0, "JobSystem requires at least one worker thread");

        m_Threads.reserve(threadCount);
        for (std::size_t i = 0; i < threadCount; ++i)
        {
            m_Threads.emplace_back(&JobSystem::WorkerLoop, this);
        }
    }

    JobSystem::~JobSystem()
    {
        {
            const std::lock_guard<std::mutex> lock(m_QueueMutex);
            m_ShuttingDown = true;
        }
        m_Condition.notify_all();

        for (std::thread& thread : m_Threads)
        {
            thread.join();
        }
    }

    void JobSystem::WorkerLoop()
    {
        for (;;)
        {
            std::function<void()> job;
            {
                std::unique_lock<std::mutex> lock(m_QueueMutex);
                m_Condition.wait(lock, [this] { return m_ShuttingDown || !m_Jobs.empty(); });

                if (m_Jobs.empty())
                {
                    return;
                }

                job = std::move(m_Jobs.front());
                m_Jobs.pop();
            }

            job();
        }
    }

} // namespace Engine
