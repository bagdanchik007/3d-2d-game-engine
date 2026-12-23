#pragma once

#include "Engine/Scene/Components.h"
#include "Engine/Scene/Terrain.h"
#include <string>
#include <vector>

namespace Engine::Scene
{
    struct RenderableComponent
    {
        Math::Vec3 Color{0.3f, 0.7f, 0.65f};
        std::string TexturePath;
        bool Locked = false;
        bool Anchored = false;
        RenderableComponent() = default;
        explicit RenderableComponent(const Math::Vec3& color) : Color(color) {}
    };

    struct LightComponent { Math::Vec3 Color{1, 0.9f, 0.75f}; float Intensity = 2.0f; };
    struct AudioComponent { std::string Path; bool AutoPlay = true; };
    struct LabelComponent
    {
        std::string Text = "Welcome";
        float X = 0.05f, Y = 0.05f, Size = 24;
        Math::Vec3 Color{1, 1, 1};
    };

    struct MeshComponent
    {
        std::string AssetPath;
    };

    struct ScriptComponent
    {
        std::string Source = "# Object behavior\nrotate 0 1 0 45\n";
    };

    enum class BehaviorOp { Move, Rotate, Pulse };
    struct BehaviorCommand
    {
        BehaviorOp Op;
        Math::Vec3 Vector{};
        float Amount = 0.0f;
        float Frequency = 0.0f;
    };

    // Compiles a small declarative behavior language. An error includes its line number.
    bool CompileBehavior(const std::string& source, std::vector<BehaviorCommand>& commands, std::string& error);
    std::string FormatBehavior(const std::vector<BehaviorCommand>& commands, bool verse);
    void UpdateBehavior(const std::vector<BehaviorCommand>& commands, TransformComponent& transform,
                        const TransformComponent& initial, float elapsed, float dt);
}
