#pragma once

#include "Engine/Scene/BehaviorScript.h"
#include "Engine/Project/ProjectStore.h"
#include "Engine/ECS/View.h"
#include <imgui.h>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <vector>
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
#ifdef _WIN32
            const auto* home = std::getenv("LOCALAPPDATA");
#else
            const auto* home = std::getenv("HOME");
#endif
            if (home && *home)
            {
                m_History = std::filesystem::path(home) / ".engine-lab" / "recent.txt";
                std::ifstream file(m_History);
                std::string item;
                while (m_Recent.size() < 8 && std::getline(file, item))
                    if (!item.empty() && item.size() < m_Path.size()) m_Recent.push_back(item);
            }
        }

        const std::filesystem::path& Root() const { return m_Store.Root(); }
        void RequestAction(int action) { m_Request = action; }
        bool IsOpen() const { return !m_Store.Root().empty(); }
        std::filesystem::path Assets() const { return m_Store.Root() / "Assets"; }
        std::string Name() const { return IsOpen() ? m_Store.Root().filename().string() : "Demo workspace"; }
        const std::string& Status() const { return m_Status; }
        bool SceneChangePending() const { return m_Changed; }
        bool TakeSceneChanged() { const bool changed = m_Changed; m_Changed = false; return changed; }

        void DrawToolbar(Engine::Scene::Scene& scene)
        {
            if (m_Request == 0 || m_Request == 1) { m_Dialog = m_Request; ImGui::OpenPopup("Project"); }
            if (m_Request == 4 && IsOpen()) BeginSaveAs();
            if (m_Request == 2 && IsOpen()) Save(scene);
            if (m_Request == 3 && IsOpen()) ImGui::OpenPopup("Close project?");
            m_Request = -1;
            const bool ctrl = ImGui::GetIO().KeyCtrl;
            if (ctrl && ImGui::IsKeyPressed(ImGuiKey_N, false)) { m_Dialog = 0; ImGui::OpenPopup("Project"); }
            if (ctrl && ImGui::IsKeyPressed(ImGuiKey_O, false)) { m_Dialog = 1; ImGui::OpenPopup("Project"); }
            if (ctrl && IsOpen() && ImGui::IsKeyPressed(ImGuiKey_S, false))
            {
                if (ImGui::GetIO().KeyShift) BeginSaveAs();
                else Save(scene);
            }
            if (ImGui::Button("New Project")) { m_Dialog = 0; ImGui::OpenPopup("Project"); }
            ImGui::SameLine();
            if (ImGui::Button("Open Project")) { m_Dialog = 1; ImGui::OpenPopup("Project"); }
            ImGui::SameLine();
            ImGui::BeginDisabled(!IsOpen());
            if (ImGui::Button("Save Project")) Save(scene);
            ImGui::SameLine();
            if (ImGui::Button("Close Project")) ImGui::OpenPopup("Close project?");
            ImGui::EndDisabled();
            if (ImGui::BeginPopupModal("Save failed", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::PushTextWrapPos(420.0f);
                ImGui::TextUnformatted(m_SaveError.c_str());
                ImGui::PopTextWrapPos();
                if (ImGui::Button("OK")) ImGui::CloseCurrentPopup();
                ImGui::EndPopup();
            }
            if (ImGui::BeginPopupModal("Close project?", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::TextUnformatted("Close the project and return to the demo? Unsaved edits will be lost.");
                if (ImGui::Button("Close"))
                {
                    m_Store = {}; m_Changed = true; m_Drafts.clear();
                    m_Status = "Project closed"; ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) { m_Previous = false; ImGui::CloseCurrentPopup(); }
                ImGui::EndPopup();
            }
            if (ImGui::BeginPopupModal("Project", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::TextUnformatted(m_Dialog == 4 ? "Save a separate project copy" : m_Dialog == 0 ? "Create a project folder" : "Open an existing project folder");
                ImGui::TextUnformatted(m_Dialog != 1 ? "New folder path" : "Folder or Project.engineproj");
                ImGui::SetNextItemWidth(480);
                ImGui::InputText("##folder", m_Path.data(), m_Path.size());
                if (m_Dialog == 1)
                {
                    if (!m_Recent.empty() && ImGui::BeginCombo("Recent projects", "Select a folder"))
                    {
                        for (const auto& recent : m_Recent)
                            if (ImGui::Selectable(recent.c_str())) Copy(m_Path, recent);
                        ImGui::EndCombo();
                    }
                    ImGui::Checkbox("Open previous save", &m_Previous);
                }
                ImGui::TextDisabled(m_Dialog == 4 ? "Copies this scene, applied scripts, assets and presets."
                                                  : "Replacing the current scene discards unsaved edits.");
                if (ImGui::Button(m_Dialog == 4 ? "Save As" : m_Dialog == 0 ? "Create" : "Open"))
                {
                    if (ChangeProject(scene))
                        ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) { m_Previous = false; ImGui::CloseCurrentPopup(); }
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

        void BeginSaveAs()
        {
            m_Dialog = 4;
            Copy(m_Path, Root().string() + "-Copy");
            ImGui::OpenPopup("Project");
        }

        void Remember()
        {
            if (m_History.empty()) return;
            const auto path = Root().string();
            std::erase(m_Recent, path);
            m_Recent.insert(m_Recent.begin(), path);
            if (m_Recent.size() > 8) m_Recent.pop_back();
            std::error_code ec;
            std::filesystem::create_directories(m_History.parent_path(), ec);
            if (ec) return;
            std::ofstream file(m_History);
            for (const auto& item : m_Recent) file << item << '\n';
        }

        bool ChangeProject(Engine::Scene::Scene& scene)
        {
            try
            {
                if (m_Dialog == 0) m_Store.Create(m_Path.data(), scene);
                else if (m_Dialog == 4) m_Store.SaveAs(m_Path.data(), scene);
                else m_Store.Open(m_Path.data(), scene, m_Previous);
                Remember();
                Copy(m_Path, Root().string());
                if (m_Dialog == 4)
                {
                    m_Status = "Working in the new project copy";
                    return true;
                }
                m_Changed = true;
                m_Drafts.clear();
                m_Status = m_Dialog == 0 ? "Project created" :
                    m_Previous ? "Previous save loaded. Save to keep it." :
                    m_Store.IsLegacy() ? "Legacy project. Saving upgrades to format 2." : "Project opened";
                m_Previous = false;
                return true;
            }
            catch (const std::exception& e) { m_Status = e.what(); return false; }
        }

        void Save(Engine::Scene::Scene& scene)
        {
            try
            {
                m_Store.Save(scene);
                m_Status = "Project saved";
            }
            catch (const std::exception& e)
            {
                m_SaveError = e.what();
                m_Status = m_SaveError;
                ImGui::OpenPopup("Save failed");
            }
        }

        bool m_ShowHelp = false, m_Debug = false;
        size_t m_Step = 0;
        std::vector<Engine::Scene::BehaviorCommand> m_DebugCommands;
        Engine::Scene::TransformComponent m_DebugTransform;
        std::filesystem::path m_History;
        std::vector<std::string> m_Recent;
        Engine::ProjectStore m_Store;
        std::string m_SaveError;
        bool m_Previous = false;
        std::array<char, 1024> m_Path{};
        std::unordered_map<uint64_t, std::array<char, Engine::ProjectStore::MaxScriptBytes + 1>> m_Drafts;
        std::string m_Status = "Ready";
        int m_Request = -1;
        int m_Dialog = 0;
        bool m_Changed = false;
    };
}
