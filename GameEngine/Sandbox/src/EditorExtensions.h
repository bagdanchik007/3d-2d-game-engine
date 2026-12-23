#pragma once

#include <imgui.h>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>

namespace Sandbox
{
    // Project-local command presets. Plugins use the same JSON format as custom tabs.
    class EditorExtensions
    {
        struct Entry { std::string Name, Action; };
        std::filesystem::path m_Root;
        std::vector<Entry> m_Tabs, m_Plugins;
        char m_Name[64] = "My Tools";
        int m_Action = 0;
        std::string m_Status;
        const char* m_Actions[5] = {"cube", "terrain", "light", "avatar", "label"};
        static std::vector<Entry> Read(const std::filesystem::path& path)
        {
            std::ifstream input(path);
            if (!input) return {};
            std::ostringstream data;
            data << input.rdbuf();
            const auto text = data.str();
            const std::regex item(R"json(\{\s*"name"\s*:\s*"([A-Za-z0-9 _-]{1,63})"\s*,\s*"action"\s*:\s*"(cube|terrain|light|avatar|label)"\s*\})json");
            std::vector<Entry> result;
            for (std::sregex_iterator it(text.begin(), text.end(), item), end; it != end; ++it)
                result.push_back({(*it)[1].str(), (*it)[2].str()});
            return result;
        }
        void Reload()
        {
            m_Tabs.clear(); m_Plugins.clear();
            if (m_Root.empty()) return;
            m_Tabs = Read(m_Root / "EditorTabs.json");
            std::error_code ec;
            for (std::filesystem::directory_iterator it(m_Root / "Plugins", ec), end; !ec && it != end; it.increment(ec))
            {
                if (it->path().extension() != ".json") continue;
                auto entries = Read(it->path());
                m_Plugins.insert(m_Plugins.end(), entries.begin(), entries.end());
            }
        }
        void Save()
        {
            std::ofstream out(m_Root / "EditorTabs.json");
            out << "[\n";
            for (size_t i = 0; i < m_Tabs.size(); ++i)
                out << "  {\"name\":\"" << m_Tabs[i].Name << "\",\"action\":\"" << m_Tabs[i].Action << "\"}"
                    << (i + 1 < m_Tabs.size() ? ",\n" : "\n");
            out << "]\n";
            if (!out) m_Status = "Cannot save EditorTabs.json";
        }
    public:
        void Sync(const std::filesystem::path& root)
        {
            if (root != m_Root) { m_Root = root; Reload(); }
        }
        size_t TabCount() const { return m_Tabs.size(); }
        const std::string& TabName(size_t index) const { return m_Tabs.at(index).Name; }
        const std::string& TabAction(size_t index) const { return m_Tabs.at(index).Action; }
        template<class Run>
        void Draw(const std::filesystem::path& root, Run run)
        {
            ImGui::Begin("Editor Extensions", nullptr, ImGuiWindowFlags_NoSavedSettings);
            Sync(root);
            if (ImGui::Button("Reload presets")) Reload();
            ImGui::SameLine();
            ImGui::BeginDisabled(m_Root.empty());
            if (ImGui::Button("+ Custom Tab")) ImGui::OpenPopup("New custom tab");
            ImGui::EndDisabled();
            if (ImGui::BeginPopupModal("New custom tab", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::InputText("Name", m_Name, sizeof(m_Name));
                ImGui::Combo("Action", &m_Action, m_Actions, 5);
                if (ImGui::Button("Create"))
                {
                    const std::string name(m_Name);
                    const bool valid = !name.empty() && std::all_of(name.begin(), name.end(),
                        [](unsigned char c) { return std::isalnum(c) || c == ' ' || c == '_' || c == '-'; });
                    if (valid) { m_Tabs.push_back({name, m_Actions[m_Action]}); Save(); ImGui::CloseCurrentPopup(); }
                    else m_Status = "Use letters, numbers, spaces, _ or -.";
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
                ImGui::TextWrapped("%s", m_Status.c_str());
                ImGui::EndPopup();
            }
            ImGui::TextDisabled("Custom tabs");
            for (size_t i = 0; i < m_Tabs.size(); ++i)
            {
                ImGui::PushID(static_cast<int>(i));
                if (ImGui::Button(m_Tabs[i].Name.c_str())) run(m_Tabs[i].Action);
                ImGui::SameLine();
                if (ImGui::SmallButton("Remove")) { m_Tabs.erase(m_Tabs.begin() + static_cast<std::ptrdiff_t>(i)); Save(); ImGui::PopID(); break; }
                ImGui::PopID();
            }
            ImGui::TextDisabled("Plugin presets");
            for (size_t i = 0; i < m_Plugins.size(); ++i)
            {
                ImGui::PushID(static_cast<int>(i));
                if (ImGui::Button(m_Plugins[i].Name.c_str())) run(m_Plugins[i].Action);
                ImGui::PopID();
            }
            ImGui::TextDisabled("Plugins/*.json: [{\"name\":\"Hill\",\"action\":\"terrain\"}]");
            ImGui::End();
        }
    };
}
