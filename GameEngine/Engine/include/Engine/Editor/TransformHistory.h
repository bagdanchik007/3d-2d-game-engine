#pragma once

#include "Engine/Scene/BehaviorScript.h"
#include "Engine/Scene/Scene.h"

#include <deque>

namespace Engine::Editor
{
    class TransformHistory
    {
        using Transform = Scene::TransformComponent;

        struct Edit
        {
            UUID Object;
            Transform Before;
            Transform After;
        };

        static bool Equal(const Transform& a, const Transform& b)
        {
            return a.Position == b.Position && a.Scale == b.Scale &&
                a.Rotation.x == b.Rotation.x && a.Rotation.y == b.Rotation.y &&
                a.Rotation.z == b.Rotation.z && a.Rotation.w == b.Rotation.w;
        }

    public:
        void Clear()
        {
            m_Undo.clear();
            m_Redo.clear();
            EndGesture();
        }

        void EndGesture() { m_Dragging = false; }

        void Record(UUID object, const Transform& before, const Transform& after, bool dragging)
        {
            if (Equal(before, after)) return;
            m_Redo.clear();
            if (dragging && m_Dragging && !m_Undo.empty() && m_Undo.back().Object == object &&
                Equal(m_Undo.back().After, before))
            {
                m_Undo.back().After = after;
                if (Equal(m_Undo.back().Before, after))
                {
                    m_Undo.pop_back();
                    EndGesture();
                }
                return;
            }
            if (m_Undo.size() == 128) m_Undo.pop_front();
            m_Undo.push_back({object, before, after});
            m_Dragging = dragging;
        }

        bool CanUndo() const { return !m_Undo.empty(); }
        bool CanRedo() const { return !m_Redo.empty(); }

        ECS::Entity Apply(Scene::Scene& scene, bool redo)
        {
            EndGesture();
            auto& from = redo ? m_Redo : m_Undo;
            auto& to = redo ? m_Undo : m_Redo;
            auto& registry = scene.GetRegistry();
            while (!from.empty())
            {
                const auto& edit = from.back();
                const auto entity = scene.FindEntityByID(edit.Object);
                if (!registry.IsValid(entity) || !registry.HasComponent<Transform>(entity))
                {
                    from.pop_back();
                    continue;
                }
                if (registry.HasComponent<Scene::RenderableComponent>(entity) &&
                    registry.GetComponent<Scene::RenderableComponent>(entity).Locked)
                    return ECS::NullEntity;
                auto& transform = registry.GetComponent<Transform>(entity);
                if (!Equal(transform, redo ? edit.Before : edit.After))
                {
                    Clear();
                    return ECS::NullEntity;
                }
                transform = redo ? edit.After : edit.Before;
                to.push_back(edit);
                from.pop_back();
                return entity;
            }
            return ECS::NullEntity;
        }

    private:
        std::deque<Edit> m_Undo;
        std::deque<Edit> m_Redo;
        bool m_Dragging = false;
    };
}
