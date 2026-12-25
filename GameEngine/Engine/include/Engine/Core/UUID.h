#pragma once

#include <cstdint>
#include <functional>
#include <random>

namespace Engine
{
    /// A randomly generated 64-bit identifier.
    class UUID
    {
    public:
        UUID() noexcept : m_Value(GenerateRandom()) {}
        explicit constexpr UUID(uint64_t value) noexcept : m_Value(value) {}

        [[nodiscard]] constexpr uint64_t Value() const noexcept { return m_Value; }

        [[nodiscard]] constexpr bool operator==(const UUID&) const noexcept = default;

    private:
        static uint64_t GenerateRandom() noexcept
        {
            static thread_local std::mt19937_64 generator(std::random_device{}());
            static thread_local std::uniform_int_distribution<uint64_t> distribution;
            return distribution(generator);
        }

        uint64_t m_Value;
    };

} // namespace Engine

template <>
struct std::hash<Engine::UUID>
{
    std::size_t operator()(const Engine::UUID& uuid) const noexcept
    {
        return std::hash<uint64_t>()(uuid.Value());
    }
};
