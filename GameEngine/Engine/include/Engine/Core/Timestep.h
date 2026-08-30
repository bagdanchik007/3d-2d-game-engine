#pragma once

namespace Engine
{
    class Timestep
    {
    public:
        explicit Timestep(float seconds = 0.0f) noexcept
            : m_Seconds(seconds)
        {
        }

        [[nodiscard]] float GetSeconds() const noexcept { return m_Seconds; }
        [[nodiscard]] float GetMilliseconds() const noexcept { return m_Seconds * 1000.0f; }

        operator float() const noexcept { return m_Seconds; } // NOLINT(hicpp-explicit-conversions)

    private:
        float m_Seconds;
    };

} // namespace Engine
