#pragma once

#include <imgui.h>

#include "Engine/Core/Layer.h"
#include "Engine/Core/Input.h"
#include "Engine/Core/MouseCodes.h"
#include "Engine/Core/Profiler.h"
#include "Engine/ECS/View.h"
#include "Engine/Editor/AssetBrowserPanel.h"
#include "Engine/Editor/ConsolePanel.h"
#include "Engine/Editor/InspectorPanel.h"
#include "Engine/Editor/TransformHistory.h"
#include "Engine/Editor/Picking.h"
#include "Engine/Editor/ProfilerPanel.h"
#include "Engine/Editor/SceneHierarchyPanel.h"
#include "Engine/Editor/ViewportPanel.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Renderer/Framebuffer.h"
#include "Engine/Renderer/Mesh.h"
#include "Engine/Renderer/PerspectiveCameraController.h"
#include "Engine/Renderer/RenderCommand.h"
#include "Engine/Renderer/Shader.h"
#include "Engine/Scene/Scene.h"
#include "ProjectWorkspace.h"
#include "BlueprintEditor.h"
#include "ContentBrowser.h"
#include "EditorExtensions.h"
#include "Engine/Assets/AssetManager.h"
#include "Engine/Renderer/Texture.h"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#endif
#include <unordered_map>
#include <array>
#include <cstring>

#include <algorithm>
#include <filesystem>
#include <memory>
#include <optional>
#include <cmath>
#include <utility>
#include <vector>

namespace Sandbox
{
    namespace
    {
        constexpr const char* kEditorVertexSource = R"(
            #version 330 core
            layout(location = 0) in vec3 a_Position;
            layout(location = 1) in vec3 a_Normal;
            layout(location = 2) in vec2 a_TexCoord;
            out vec2 v_TexCoord;
            out vec3 v_World;
            uniform mat4 u_ViewProjection;
            uniform mat4 u_Model;
            out vec3 v_Normal;
            void main()
            {
                v_TexCoord = a_TexCoord;
                v_World = (u_Model * vec4(a_Position, 1.0)).xyz;
                v_Normal = transpose(inverse(mat3(u_Model))) * a_Normal;
                gl_Position = u_ViewProjection * u_Model * vec4(a_Position, 1.0);
            }
        )";

        constexpr const char* kEditorFragmentSource = R"(
            #version 330 core
            in vec3 v_Normal;
            uniform vec3 u_Color;
            uniform vec3 u_LightPosition;
            uniform vec3 u_LightColor;
            uniform sampler2D u_Texture;
            uniform int u_UseTexture;
            in vec2 v_TexCoord;
            in vec3 v_World;
            out vec4 o_Color;
            void main()
            {
                vec3 delta = u_LightPosition - v_World;
                float attenuation = 1.0 / (1.0 + 0.012 * dot(delta, delta));
                float diffuse = max(dot(normalize(v_Normal), normalize(delta)), 0.0);
                vec3 light = vec3(0.32) + u_LightColor * diffuse * attenuation * 0.75;
                vec3 surface = u_Color * (u_UseTexture == 1 ? texture(u_Texture, v_TexCoord).rgb : vec3(1.0));
                o_Color = vec4(surface * light, 1.0);
            }
        )";

        using DemoAppearance = Engine::Scene::RenderableComponent;
    }

    /// The interview entry point shares the same scene, renderer and editor
    /// panels as the rest of the engine.
    class EditorLayer final : public Engine::Layer
    {
    public:
        EditorLayer()
            : Layer("Showcase Editor"), m_CameraController(16.0f / 9.0f)
            , m_SceneHierarchyPanel(&m_Scene), m_InspectorPanel(&m_Scene)
            , m_AssetBrowserPanel(std::filesystem::current_path() / "assets")
        {
        }

        void OnAttach() override
        {
            m_Framebuffer = Engine::Framebuffer::Create({1280, 720});
            m_ViewportPanel.SetFramebuffer(m_Framebuffer);
            m_CubeMesh = Engine::Mesh::CreateCube();
            m_Shader = Engine::Shader::Create(kEditorVertexSource, kEditorFragmentSource);
            ResetScene();
        }

        void OnUpdate(Engine::Timestep timestep) override
        {
            const bool active = m_ViewportPanel.IsFocused() || m_ViewportPanel.IsHovered();
            const bool navigating = active &&
                Engine::Input::IsMouseButtonPressed(Engine::MouseCode::ButtonRight);
            if (navigating)
            {
                const auto mouse = Engine::Input::GetMousePosition();
                if (m_WasNavigating)
                {
                    auto& camera = m_CameraController.GetCamera();
                    camera.SetYawPitch(camera.GetYaw() + (mouse.first - m_LastMouse.first) * 0.002f,
                        camera.GetPitch() - (mouse.second - m_LastMouse.second) * 0.002f);
                }
                m_LastMouse = mouse;
                m_CameraController.OnUpdate(timestep);
            }
            m_WasNavigating = navigating;

            if (m_ViewportPanel.SizeChanged())
            {
                const auto size = m_ViewportPanel.GetSize();
                m_Framebuffer->Resize(static_cast<uint32_t>(size.x), static_cast<uint32_t>(size.y));
                const float aspect = size.x / size.y;
                m_CameraController.GetCamera().SetPerspective(aspect);
            }

            if (m_Playing && m_Mode == Mode::Physics)
            {
                ENGINE_PROFILE_SCOPE("Showcase::Physics");
                m_World->Update(timestep.GetSeconds());
                for (auto it = m_Bodies.begin(); it != m_Bodies.end();)
                {
                    const auto [entity, body] = *it;
                    if (m_Scene.GetRegistry().IsValid(entity))
                    {
                        m_Scene.GetRegistry().GetComponent<Engine::Scene::TransformComponent>(entity).Position = body->GetPosition();
                        ++it;
                    }
                    else
                    {
                        m_World->RemoveBody(body);
                        it = m_Bodies.erase(it);
                    }
                }
            }

            if (m_ScriptPlaying)
            {
                m_ScriptTime += timestep.GetSeconds();
                for (auto& entry : m_Runtime)
                {
                    if (m_Scene.GetRegistry().IsValid(entry.Entity))
                        Engine::Scene::UpdateBehavior(entry.Commands,
                            m_Scene.GetRegistry().GetComponent<Engine::Scene::TransformComponent>(entry.Entity),
                            entry.Initial, m_ScriptTime, timestep.GetSeconds());
                }
            }
            m_Framebuffer->Bind();
            Engine::RenderCommand::SetClearColor(Engine::Math::Vec4(0.055f, 0.075f, 0.11f, 1.0f));
            Engine::RenderCommand::Clear();
            {
                ENGINE_PROFILE_SCOPE("Showcase::Render");
                RenderVolume();
            }
            m_Framebuffer->Unbind();
            Engine::RenderCommand::SetClearColor(Engine::Math::Vec4(0.09f, 0.11f, 0.15f, 1.0f));
            Engine::RenderCommand::Clear();
        }

        void OnImGuiRender() override { DrawModernEditor(); }

    private:
        enum class Mode { Volume, Physics };

        static void Place(float x, float y, float w, float h)
        {
            ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(w, h), ImGuiCond_Always);
        }

        static void ConfigureStyle()
        {
            ImGui::GetIO().IniFilename = nullptr;
            ImGui::StyleColorsDark();
            auto& style = ImGui::GetStyle();
            style.WindowRounding = 5; style.ChildRounding = 5; style.FrameRounding = 5;
            style.PopupRounding = 6; style.ScrollbarRounding = 8; style.TabRounding = 5;
            style.WindowPadding = ImVec2(10, 8); style.ItemSpacing = ImVec2(8, 6);
            auto* c = style.Colors;
            c[ImGuiCol_WindowBg] = ImVec4(0.075f, 0.085f, 0.13f, 1);
            c[ImGuiCol_ChildBg] = ImVec4(0.055f, 0.065f, 0.10f, 1);
            c[ImGuiCol_MenuBarBg] = ImVec4(0.11f, 0.12f, 0.19f, 1);
            c[ImGuiCol_TitleBg] = ImVec4(0.12f, 0.14f, 0.22f, 1);
            c[ImGuiCol_Header] = ImVec4(0.27f, 0.25f, 0.52f, 1);
            c[ImGuiCol_HeaderHovered] = ImVec4(0.36f, 0.32f, 0.68f, 1);
            c[ImGuiCol_Button] = ImVec4(0.17f, 0.19f, 0.29f, 1);
            c[ImGuiCol_ButtonHovered] = ImVec4(0.34f, 0.31f, 0.64f, 1);
            c[ImGuiCol_ButtonActive] = ImVec4(0.43f, 0.38f, 0.78f, 1);
            c[ImGuiCol_FrameBg] = ImVec4(0.13f, 0.15f, 0.23f, 1);
            c[ImGuiCol_CheckMark] = ImVec4(0.36f, 0.84f, 0.85f, 1);
            c[ImGuiCol_TextDisabled] = ImVec4(0.59f, 0.63f, 0.73f, 1);
        }

#include "ModernEditorUI.inl"
#include "WorldTools.inl"
#include "MainTabs.inl"
#include "PlaytestTools.inl"
        void ModeButton(const char* label, Mode mode)
        {
            if (m_Mode == mode)
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.49f, 0.47f, 1.0f));
            const bool clicked = ImGui::Button(label);
            if (m_Mode == mode)
                ImGui::PopStyleColor();
            if (clicked && m_Mode != mode)
            {
                m_Mode = mode;
                ResetScene();
            }
        }

        Engine::ECS::Entity AddObject(const char* name, const Engine::Math::Vec3& position,
            const Engine::Math::Vec3& scale, const Engine::Math::Vec3& color)
        {
            const auto entity = m_Scene.CreateEntity(name);
            auto& registry = m_Scene.GetRegistry();
            auto& transform = registry.GetComponent<Engine::Scene::TransformComponent>(entity);
            transform.Position = position;
            transform.Scale = scale;
            registry.AddComponent<DemoAppearance>(entity, color);
            return entity;
        }

#include "EditorActions.inl"
        void ResetScene()
        {
            m_History.Clear();
            m_SceneHierarchyPanel.SetContext(nullptr);
            // Scene is non-copyable; destroy the existing roots before rebuilding.
            std::vector<Engine::ECS::Entity> roots;
            auto& registry = m_Scene.GetRegistry();
            Engine::ECS::View<Engine::Scene::IDComponent> view(registry);
            view.Each([&](Engine::ECS::Entity entity, Engine::Scene::IDComponent&)
            {
                if (m_Scene.GetParent(entity).IsNull())
                    roots.push_back(entity);
            });
            for (const auto root : roots)
                m_Scene.DestroyEntity(root);
            m_Bodies.clear();
            m_World = std::make_unique<Engine::Physics::PhysicsWorld>();
            m_Playing = false;
            m_Added = 0;
            m_SceneHierarchyPanel.SetContext(&m_Scene);

            auto& camera = m_CameraController.GetCamera();
            camera.SetPosition({7.0f, 5.6f, 10.5f});
            camera.SetYawPitch(Engine::Math::Radians(-34.0f), Engine::Math::Radians(-24.0f));

            if (m_Mode == Mode::Volume)
            {
                const auto base = m_Scene.CreateEntity("Tile group");
                AddObject("Platform", {0, -0.5f, 0}, {8.4f, 0.6f, 8.4f}, {0.12f, 0.23f, 0.31f});
                for (int i = 0; i < 9; ++i)
                {
                    for (int j = 0; j < 9; ++j)
                    {
                        const float px = static_cast<float>(i - 4) * 0.9f;
                        const float pz = static_cast<float>(j - 4) * 0.9f;
                        const bool edge = i == 0 || j == 0 || i == 8 || j == 8;
                        const auto tile = AddObject("Tile", {px, -0.13f, pz}, {0.86f, 0.12f, 0.86f},
                            edge ? Engine::Math::Vec3(0.16f, 0.63f, 0.61f) :
                            Engine::Math::Vec3(0.19f + 0.025f * static_cast<float>((i + j) % 2), 0.29f, 0.37f));
                        m_Scene.SetParent(tile, base);
                    }
                }
                // Independent structures remain easy to select in the hierarchy.
                AddObject("Core pedestal", {0, 0.15f, 0}, {2.1f, 0.4f, 2.1f}, {0.12f, 0.65f, 0.64f});
                AddObject("Core housing", {0, 1.2f, 0}, {1.5f, 1.7f, 1.5f}, {0.91f, 0.50f, 0.18f});
                AddObject("Core cap", {0, 2.15f, 0}, {1.7f, 0.25f, 1.7f}, {0.98f, 0.75f, 0.32f});
                for (int i = 0; i < 4; ++i)
                {
                    const float px = (i & 1) ? 2.6f : -2.6f;
                    const float pz = (i & 2) ? 2.6f : -2.6f;
                    AddObject("Beacon base", {px, 0.1f, pz}, {0.85f, 0.3f, 0.85f}, {0.13f, 0.52f, 0.53f});
                    AddObject("Beacon", {px, 0.65f, pz}, {0.48f, 0.85f, 0.48f}, {0.28f, 0.77f, 0.73f});
                }
            }
            else
            {
                camera.SetPosition({0.0f, 3.8f, 13.0f});
                camera.SetYawPitch(Engine::Math::Radians(0.0f), Engine::Math::Radians(-10.0f));
                Engine::Physics::RigidBodyDef floor;
                floor.Position = {0, -0.5f, 0};
                floor.HalfExtents = {5, 0.5f, 2};
                floor.IsStatic = true;
                const auto floorEntity = AddObject("Floor", floor.Position, floor.HalfExtents * 2.0f, {0.16f, 0.52f, 0.54f});
                m_Bodies.emplace_back(floorEntity, m_World->CreateBody(floor));
                for (int i = 0; i < 7; ++i)
                {
                    Engine::Physics::RigidBodyDef box;
                    box.Position = {static_cast<float>(i - 3) * 1.25f, 3.0f + static_cast<float>(i % 3) * 0.5f, 0};
                    box.HalfExtents = {0.38f, 0.38f, 0.38f};
                    box.Restitution = static_cast<float>(i) / 7.0f;
                    const auto entity = AddObject("Dynamic box", box.Position, box.HalfExtents * 2.0f,
                        {0.95f - box.Restitution * 0.65f, 0.55f, 0.22f + box.Restitution * 0.65f});
                    m_Bodies.emplace_back(entity, m_World->CreateBody(box));
                }
                m_Playing = true;
            }
        }

        void RenderVolume()
        {
            m_Shader->Bind();
            BindLighting();
            m_Shader->SetMat4("u_ViewProjection", m_CameraController.GetCamera().GetViewProjectionMatrix());
            auto& registry = m_Scene.GetRegistry();
            Engine::ECS::View<Engine::Scene::TransformComponent, DemoAppearance> view(registry);
            view.Each([&](Engine::ECS::Entity entity, Engine::Scene::TransformComponent&, DemoAppearance& appearance)
            {
                if (registry.HasComponent<Engine::Scene::MeshComponent>(entity) ||
                    registry.HasComponent<Engine::Scene::TerrainComponent>(entity)) return;
                BindMaterial(appearance);
                m_Shader->SetMat4("u_Model", m_Scene.GetWorldTransform(entity));
                m_Shader->SetFloat3("u_Color", entity == m_SceneHierarchyPanel.GetSelectedEntity() ?
                    Engine::Math::Vec3(1.0f, 0.8f, 0.3f) : appearance.Color);
                Engine::RenderCommand::DrawIndexed(m_CubeMesh->GetVertexArray(), m_CubeMesh->GetIndexCount());
            });
            Engine::ECS::View<Engine::Scene::TransformComponent, Engine::Scene::MeshComponent, DemoAppearance> meshes(registry);
            meshes.Each([&](Engine::ECS::Entity entity, Engine::Scene::TransformComponent&, Engine::Scene::MeshComponent& component, DemoAppearance& appearance)
            {
                BindMaterial(appearance);
                const auto mesh = MeshForPath(component.AssetPath);
                if (!mesh) return;
                m_Shader->SetMat4("u_Model", m_Scene.GetWorldTransform(entity));
                m_Shader->SetFloat3("u_Color", entity == m_SceneHierarchyPanel.GetSelectedEntity()
                    ? Engine::Math::Vec3(1.0f, 0.8f, 0.3f) : appearance.Color);
                Engine::RenderCommand::DrawIndexed(mesh->GetVertexArray(), mesh->GetIndexCount());
            });
            RenderTerrain();
        }

        struct TerrainCache { uint32_t Revision = 0; std::shared_ptr<Engine::Mesh> Mesh; };
        std::unordered_map<uint64_t, TerrainCache> m_TerrainCache;
        std::unordered_map<std::string, std::shared_ptr<Engine::Texture2D>> m_TextureCache;
        std::unique_ptr<Engine::Scene::Scene> m_EditScene;
        bool m_Playtest = false;
        int m_Device = 0, m_MainTab = 0;
        float m_BrushX = 0, m_BrushZ = 0, m_BrushRadius = 3, m_BrushStrength = 1;
        EditorExtensions m_Extensions;
        ProjectWorkspace m_Workspace;
        BlueprintEditor m_Blueprints;
        ContentBrowser m_ContentBrowser;
        std::unordered_map<std::string, std::shared_ptr<Engine::Mesh>> m_MeshCache;
        bool m_Drawer = true;
        Engine::Editor::TransformHistory m_History;
        Engine::ECS::Entity m_DragEntity = Engine::ECS::NullEntity;
        ImVec2 m_DragDirection{1, -1};
        int m_ViewportTool = 0, m_Axis = 0;
        std::vector<RuntimeEntry> m_Runtime;
        float m_ScriptTime = 0.0f;
        bool m_ScriptPlaying = false;
        bool m_SelectScriptTab = false;
        bool m_Expanded = false;
        Mode m_Mode = Mode::Volume;
        bool m_Playing = false;
        bool m_Styled = false;
        bool m_WasNavigating = false;
        std::pair<float, float> m_LastMouse{};
        unsigned int m_Added = 0;
        int m_Tool = 2;
        Engine::Scene::Scene m_Scene;
        Engine::PerspectiveCameraController m_CameraController;
        Engine::Editor::SceneHierarchyPanel m_SceneHierarchyPanel;
        Engine::Editor::InspectorPanel m_InspectorPanel;
        Engine::Editor::ViewportPanel m_ViewportPanel;
        Engine::Editor::ConsolePanel m_ConsolePanel;
        Engine::Editor::ProfilerPanel m_ProfilerPanel;
        Engine::Editor::AssetBrowserPanel m_AssetBrowserPanel;
        std::shared_ptr<Engine::Framebuffer> m_Framebuffer;
        std::shared_ptr<Engine::Mesh> m_CubeMesh;
        std::shared_ptr<Engine::Shader> m_Shader;
        std::unique_ptr<Engine::Physics::PhysicsWorld> m_World;
        std::vector<std::pair<Engine::ECS::Entity, Engine::Physics::RigidBody*>> m_Bodies;
    };
}
