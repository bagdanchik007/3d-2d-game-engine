#pragma once

#include "Engine/Core/Base.h"

#include <string>

namespace Engine
{
    enum class EventType
    {
        None = 0,
        WindowClose,
        WindowResize,
        KeyPressed,
        KeyReleased,
        MouseButtonPressed,
        MouseButtonReleased,
        MouseMoved,
        MouseScrolled,
    };

    enum EventCategory
    {
        EventCategoryNone = 0,
        EventCategoryApplication = ENGINE_BIT(0),
        EventCategoryInput       = ENGINE_BIT(1),
        EventCategoryKeyboard    = ENGINE_BIT(2),
        EventCategoryMouse       = ENGINE_BIT(3),
        EventCategoryMouseButton = ENGINE_BIT(4),
    };

    class Event
    {
    public:
        virtual ~Event() = default;

        [[nodiscard]] virtual EventType GetEventType() const = 0;
        [[nodiscard]] virtual const char* GetName() const = 0;
        [[nodiscard]] virtual int GetCategoryFlags() const = 0;
        [[nodiscard]] virtual std::string ToString() const { return GetName(); }

        [[nodiscard]] bool IsInCategory(EventCategory category) const
        {
            return (GetCategoryFlags() & category) != 0;
        }

        bool Handled = false;
    };

    class EventDispatcher
    {
    public:
        explicit EventDispatcher(Event& event) noexcept
            : m_Event(event)
        {
        }

        template <typename T, typename F>
        bool Dispatch(const F& handler)
        {
            if (m_Event.GetEventType() == T::GetStaticType())
            {
                m_Event.Handled |= handler(static_cast<T&>(m_Event));
                return true;
            }
            return false;
        }

    private:
        Event& m_Event;
    };

} // namespace Engine

#define EVENT_CLASS_TYPE(type)                                                        \
    static Engine::EventType GetStaticType() { return Engine::EventType::type; }        \
    Engine::EventType GetEventType() const override { return GetStaticType(); }           \
    const char* GetName() const override { return #type; }

#define EVENT_CLASS_CATEGORY(category) \
    int GetCategoryFlags() const override { return category; }
