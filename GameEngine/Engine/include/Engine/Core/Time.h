#pragma once

namespace Engine
{
    class Time
    {
    public:
        Time() = delete;

        static void Init();

        [[nodiscard]] static float GetSeconds();

    private:
        static bool s_Initialized;
    };

} // namespace Engine
