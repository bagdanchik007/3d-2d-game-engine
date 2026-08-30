#pragma once

#include <chrono>
#include <string>
#include <utility>
#include <vector>

namespace Engine
{
    struct ProfileResult
    {
        std::string Name;
        float DurationMs;
    };

    class Profiler
    {
    public:
        Profiler() = delete;

        static void BeginFrame() noexcept { s_Results.clear(); }

        static void Submit(std::string name, float durationMs)
        {
            s_Results.push_back(ProfileResult{std::move(name), durationMs});
        }

        [[nodiscard]] static const std::vector<ProfileResult>& GetResults() noexcept { return s_Results; }

        static void SetLastFrameTimeMs(float ms) noexcept { s_LastFrameTimeMs = ms; }
        [[nodiscard]] static float GetLastFrameTimeMs() noexcept { return s_LastFrameTimeMs; }

    private:
        static std::vector<ProfileResult> s_Results;
        static float s_LastFrameTimeMs;
    };

    class ScopedTimer
    {
    public:
        explicit ScopedTimer(std::string name) noexcept
            : m_Name(std::move(name)), m_Start(std::chrono::steady_clock::now())
        {
        }

        ~ScopedTimer()
        {
            const auto end = std::chrono::steady_clock::now();
            const float durationMs = std::chrono::duration<float, std::milli>(end - m_Start).count();
            Profiler::Submit(m_Name, durationMs);
        }

        ScopedTimer(const ScopedTimer&) = delete;
        ScopedTimer& operator=(const ScopedTimer&) = delete;

    private:
        std::string m_Name;
        std::chrono::steady_clock::time_point m_Start;
    };

} // namespace Engine

#define ENGINE_PROFILE_SCOPE_LINE2(name, line) ::Engine::ScopedTimer timer##line(name)
#define ENGINE_PROFILE_SCOPE_LINE(name, line) ENGINE_PROFILE_SCOPE_LINE2(name, line)
#define ENGINE_PROFILE_SCOPE(name) ENGINE_PROFILE_SCOPE_LINE(name, __LINE__)
