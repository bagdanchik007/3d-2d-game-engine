#pragma once

#include "Engine/Scene/BehaviorScript.h"
#include "Engine/Scene/SceneSerializer.h"
#include "Engine/ECS/View.h"
#include <imgui.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <sstream>
#include <cctype>
#include <string>
#include <unordered_map>

namespace Sandbox
{
    class ProjectWorkspace
    {
    public:
        ProjectWorkspace()
        {
            std::filesystem::path p = std::filesystem::current_path();
            for (auto q = p; !q.empty(); q = q.parent_path())
            {
                if (std::filesystem::exists(q / "GameEngine" / "Sandbox")) { p = q; break; }
                if (q == q.parent_path()) break;
            }
            const auto suggested = (p / "Projects" / "MyProject").string();
            Copy(m_Path, suggested);
        }

        const std::filesystem::path& Root() const { return m_Root; }
        void RequestAction(int action) { m_Request = action; }
        bool IsOpen() const { return !m_Root.empty(); }
        std::filesystem::path Assets() const { return m_Root / "Assets"; }
        std::string Name() const { return IsOpen() ? m_Root.filename().string() : "Demo workspace"; }
        const std::string& Status() const { return m_Status; }
        bool TakeSceneChanged() { const bool changed = m_Changed; m_Changed = false; return changed; }

        void DrawToolbar(Engine::Scene::Scene& scene)
        {
            if (m_Request == 0 || m_Request == 1) { m_Dialog = m_Request; ImGui::OpenPopup("Project"); }
            if (m_Request == 2 && IsOpen()) Save(scene);
            if (m_Request == 3 && IsOpen()) ImGui::OpenPopup("Close project?");
            m_Request = -1;
            const bool ctrl = ImGui::GetIO().KeyCtrl;
            if (ctrl && ImGui::IsKeyPressed(ImGuiKey_N, false)) { m_Dialog = 0; ImGui::OpenPopup("Project"); }
            if (ctrl && ImGui::IsKeyPressed(ImGuiKey_O, false)) { m_Dialog = 1; ImGui::OpenPopup("Project"); }
            if (ctrl && IsOpen() && ImGui::IsKeyPressed(ImGuiKey_S, false)) Save(scene);
            if (ImGui::Button("New Project")) { m_Dialog = 0; ImGui::OpenPopup("Project"); }
            ImGui::SameLine();
            if (ImGui::Button("Open Project")) { m_Dialog = 1; ImGui::OpenPopup("Project"); }
            ImGui::SameLine();
            ImGui::BeginDisabled(!IsOpen());
            if (ImGui::Button("Save Project")) Save(scene);
            ImGui::SameLine();
            if (ImGui::Button("Close Project")) ImGui::OpenPopup("Close project?");
            ImGui::EndDisabled();
            if (ImGui::BeginPopupModal("Close project?", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::TextUnformatted("Close the project and return to the demo? Unsaved edits will be lost.");
                if (ImGui::Button("Close"))
                {
                    m_Root.clear(); m_Changed = true; m_Drafts.clear();
                    m_Status = "Project closed"; ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
                ImGui::EndPopup();
            }
            if (ImGui::BeginPopupModal("Project", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::TextUnformatted(m_Dialog == 0 ? "Create a project folder" : "Open an existing project folder");
                ImGui::TextUnformatted("Folder path");
                ImGui::SetNextItemWidth(480);
                ImGui::InputText("##folder", m_Path.data(), m_Path.size());
                ImGui::TextDisabled("Replacing the current scene discards unsaved edits.");
                if (ImGui::Button(m_Dialog == 0 ? "Create" : "Open"))
                {
                    if (m_Dialog == 0 ? Create(m_Path.data(), scene) : Open(m_Path.data(), scene))
                        ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
                if (!m_Status.empty()) ImGui::TextWrapped("%s", m_Status.c_str());
                ImGui::EndPopup();
            }
        }

        void DrawScript(Engine::Scene::Scene& scene, Engine::ECS::Entity entity)
        {
            ImGui::Begin("Script Editor", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);
            auto& registry = scene.GetRegistry();
            if (!registry.IsValid(entity) || !registry.HasComponent<Engine::Scene::ScriptComponent>(entity))
            {
                ImGui::TextDisabled("Select an object and attach a script in the Inspector.");
                ImGui::End(); return;
            }
            const auto id = registry.GetComponent<Engine::Scene::IDComponent>(entity).ID.Value();
            auto& script = registry.GetComponent<Engine::Scene::ScriptComponent>(entity);
            auto [it, inserted] = m_Drafts.try_emplace(id);
            if (inserted) Copy(it->second, script.Source);
            auto& buffer = it->second;
            ImGui::TextDisabled("move x y z  |  rotate axisX axisY axisZ degreesPerSecond  |  pulse amplitude Hz");
            if (ImGui::Button("Apply"))
            {
                std::vector<Engine::Scene::BehaviorCommand> commands;
                std::string error;
                if (Engine::Scene::CompileBehavior(buffer.data(), commands, error))
                { script.Source = buffer.data(); m_Status = "Script applied. Save Project to persist."; }
                else m_Status = error;
            }
            ImGui::SameLine();
            if (ImGui::Button("Revert")) Copy(buffer, script.Source);
            ImGui::SameLine();
            if (ImGui::Button("Example")) Copy(buffer, "# Rotate and gently scale the object\nrotate 0 1 0 45\npulse 0.15 1\n");
            ImGui::SameLine();
            if (ImGui::Button("Verse Example"))
            {
                std::vector<Engine::Scene::BehaviorCommand> example;
                std::string error;
                Engine::Scene::CompileBehavior("rotate 0 1 0 45\npulse 0.15 1\n", example, error);
                Copy(buffer, Engine::Scene::FormatBehavior(example, true));
            }
            ImGui::SameLine();
            DrawScriptAids(buffer.data(), buffer.size());
            const bool codeFont = ImGui::GetIO().Fonts->Fonts.Size > 1;
            if (codeFont) ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[1]);
            ImGui::InputTextMultiline("##source", buffer.data(), buffer.size(), ImVec2(-1, -1),
                ImGuiInputTextFlags_CallbackCompletion, CompleteScript);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Tab completes unique command names.");
            if (codeFont) ImGui::PopFont();
            ImGui::End();
        }

        void ForgetDraft(uint64_t id) { m_Drafts.erase(id); }
        void ResetDrafts() { m_Drafts.clear(); }
        void SetStatus(std::string text) { m_Status = std::move(text); }

    private:
#include "ScriptTools.inl"
        template<size_t N> static void Copy(std::array<char, N>& dest, const std::string& text)
        {
            const size_t count = std::min(N - 1, text.size());
            std::memcpy(dest.data(), text.data(), count);
            dest[count] = '\0';
        }

        static std::filesystem::path ScriptPath(const std::filesystem::path& root, uint64_t id)
        { return root / "Scripts" / (std::to_string(id) + ".engine"); }

        bool Write(const std::filesystem::path& root, Engine::Scene::Scene& scene)
        {
            try
            {
                std::filesystem::create_directories(root / "Scenes");
                std::filesystem::create_directories(root / "Scripts");
                std::filesystem::create_directories(root / "Assets");
                std::ofstream manifest(root / "Project.engineproj");
                manifest << "EngineProject 1\n";
                manifest.close();
                if (!manifest) throw std::runtime_error("Cannot write project manifest");
                Engine::Scene::SceneSerializer(scene).SerializeToFile((root / "Scenes" / "Main.scene.yaml").string());
                auto& registry = scene.GetRegistry();
                Engine::ECS::View<Engine::Scene::IDComponent, Engine::Scene::ScriptComponent> scripts(registry);
                scripts.Each([&](Engine::ECS::Entity, Engine::Scene::IDComponent& id, Engine::Scene::ScriptComponent& script)
                {
                    std::ofstream file(ScriptPath(root, id.ID.Value()));
                    file << script.Source;
                    file.close();
                    if (!file) throw std::runtime_error("Cannot write script file");
                });
                return true;
            }
            catch (const std::exception& e) { m_Status = e.what(); return false; }
        }

        bool Create(const std::string& path, Engine::Scene::Scene& scene)
        {
            try
            {
                if (path.empty()) throw std::runtime_error("Enter a folder path");
                const auto root = std::filesystem::absolute(path).lexically_normal();
                if (root.filename().empty() || std::filesystem::exists(root))
                    throw std::runtime_error("Choose a new folder that does not exist");
                std::filesystem::create_directories(root.parent_path());
                if (!std::filesystem::create_directory(root)) throw std::runtime_error("Cannot create project folder");
                Engine::Scene::Scene fresh;
                const auto cube = fresh.CreateEntity("Cube");
                fresh.GetRegistry().AddComponent<Engine::Scene::RenderableComponent>(cube, Engine::Math::Vec3(0.3f, 0.7f, 0.65f));
                if (!Write(root, fresh)) return false;
                scene = std::move(fresh);
                m_Root = root; m_Changed = true; m_Drafts.clear(); m_Status = "Project created";
                return true;
            }
            catch (const std::exception& e) { m_Status = e.what(); return false; }
        }

        bool Open(const std::string& path, Engine::Scene::Scene& scene)
        {
            try
            {
                const auto root = std::filesystem::absolute(path).lexically_normal();
                std::ifstream manifest(root / "Project.engineproj");
                std::string version; std::getline(manifest, version);
                if (version != "EngineProject 1") throw std::runtime_error("Project.engineproj missing or unsupported");
                Engine::Scene::Scene loaded;
                if (!Engine::Scene::SceneSerializer(loaded).DeserializeFromFile((root / "Scenes" / "Main.scene.yaml").string()))
                    throw std::runtime_error("Cannot load scene");
                auto& registry = loaded.GetRegistry();
                Engine::ECS::View<Engine::Scene::IDComponent, Engine::Scene::ScriptComponent> scripts(registry);
                scripts.Each([&](Engine::ECS::Entity, Engine::Scene::IDComponent& id, Engine::Scene::ScriptComponent& script)
                {
                    const auto filePath = ScriptPath(root, id.ID.Value());
                    if (!std::filesystem::exists(filePath)) return;
                    if (std::filesystem::file_size(filePath) > 8190) throw std::runtime_error("Script exceeds 8190 bytes");
                    std::ifstream file(filePath);
                    std::ostringstream data;
                    data << file.rdbuf();
                    script.Source = data.str();
                    if (!file.eof() && file.fail()) throw std::runtime_error("Cannot read script file");
                });
                scene = std::move(loaded);
                m_Root = root; m_Changed = true; m_Drafts.clear(); m_Status = "Project opened";
                return true;
            }
            catch (const std::exception& e) { m_Status = e.what(); return false; }
        }

        void Save(Engine::Scene::Scene& scene)
        {
            if (IsOpen() && Write(m_Root, scene)) m_Status = "Project saved";
        }

        bool m_ShowHelp = false, m_Debug = false;
        size_t m_Step = 0;
        std::vector<Engine::Scene::BehaviorCommand> m_DebugCommands;
        Engine::Scene::TransformComponent m_DebugTransform;
        std::filesystem::path m_Root;
        std::array<char, 1024> m_Path{};
        std::unordered_map<uint64_t, std::array<char, 8192>> m_Drafts;
        std::string m_Status = "Ready";
        int m_Request = -1;
        int m_Dialog = 0;
        bool m_Changed = false;
    };
}
