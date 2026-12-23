#pragma once

#include "Engine/Assets/AssetManager.h"
#include <imgui.h>
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace Sandbox
{
    class ContentBrowser
    {
        std::filesystem::path m_Root, m_Current, m_Selected;
        char m_ImportPath[1024]{};
        std::string m_Status, m_Preview;
        uint32_t m_Width = 0, m_Height = 0;
        static std::string Extension(const std::filesystem::path& path)
        {
            auto ext = path.extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return ext;
        }
        void Select(const std::filesystem::path& path)
        {
            m_Selected = path; m_Preview.clear(); m_Width = m_Height = 0;
            const auto ext = Extension(path);
            if (ext == ".engine" || ext == ".verse" || ext == ".yaml" || ext == ".txt")
            {
                std::ifstream file(path);
                char buffer[4097]{};
                file.read(buffer, 4096);
                m_Preview.assign(buffer, static_cast<size_t>(file.gcount()));
            }
            if (ext == ".png" || ext == ".jpg" || ext == ".jpeg")
            {
                const auto handle = Engine::AssetManager::LoadTexture2D(path.string());
                if (auto texture = Engine::AssetManager::GetTexture2D(handle))
                { m_Width = texture->GetWidth(); m_Height = texture->GetHeight(); }
                else m_Status = "Texture could not be loaded.";
            }
        }
    public:
        template<class PlaceMesh, class AssignAsset>
        void Draw(const std::filesystem::path& root, bool projectOpen, PlaceMesh placeMesh, AssignAsset assignAsset)
        {
            ImGui::Begin("Content Browser", nullptr, ImGuiWindowFlags_NoSavedSettings);
            if (root != m_Root) { m_Root = root; m_Current = root; m_Selected.clear(); m_Preview.clear(); }
            if (ImGui::Button("Up") && m_Current != m_Root)
            { m_Current = m_Current.parent_path(); m_Selected.clear(); }
            ImGui::SameLine();
            ImGui::TextUnformatted(m_Current.lexically_relative(m_Root).string().c_str());
            ImGui::SameLine();
            ImGui::BeginDisabled(!projectOpen);
            if (ImGui::Button("Import File")) { m_ImportPath[0] = 0; ImGui::OpenPopup("Import asset"); }
            ImGui::EndDisabled();
            if (ImGui::BeginPopupModal("Import asset", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::TextUnformatted("Path to a file to copy into Assets");
                ImGui::SetNextItemWidth(420);
                ImGui::InputText("##import", m_ImportPath, sizeof(m_ImportPath));
                if (ImGui::Button("Import"))
                {
                    try
                    {
                        const std::filesystem::path source(m_ImportPath);
                        if (std::filesystem::is_directory(source))
                        {
                            size_t count = 0;
                            std::filesystem::create_directories(m_Root / "Assets");
                            for (const auto& file : std::filesystem::directory_iterator(source))
                            {
                                if (!file.is_regular_file()) continue;
                                const auto ext = Extension(file.path());
                                if (ext != ".obj" && ext != ".png" && ext != ".jpg" && ext != ".jpeg" && ext != ".wav" && ext != ".mp4") continue;
                                const auto dest = m_Root / "Assets" / file.path().filename();
                                if (std::filesystem::copy_file(file.path(), dest, std::filesystem::copy_options::skip_existing)) ++count;
                            }
                            m_Current = m_Root / "Assets";
                            m_Status = "Imported " + std::to_string(count) + " files.";
                            ImGui::CloseCurrentPopup();
                        }
                        else if (!std::filesystem::is_regular_file(source)) throw std::runtime_error("File not found");
                        else
                        {
                        const auto dest = m_Root / "Assets" / source.filename();
                        std::filesystem::create_directories(dest.parent_path());
                        std::filesystem::copy_file(source, dest);
                        m_Current = dest.parent_path(); Select(dest);
                        m_Status = "Asset imported"; ImGui::CloseCurrentPopup();
                        }
                    }
                    catch (const std::exception& e) { m_Status = e.what(); }
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
                ImGui::TextWrapped("%s", m_Status.c_str());
                ImGui::EndPopup();
            }
            ImGui::Separator();
            ImGui::BeginChild("Files", ImVec2(ImGui::GetContentRegionAvail().x * 0.43f, 0), true);
            std::vector<std::filesystem::directory_entry> entries;
            std::error_code ec;
            for (std::filesystem::directory_iterator it(m_Current, ec), end; !ec && it != end; it.increment(ec))
                entries.push_back(*it);
            std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) { return a.path() < b.path(); });
            for (const auto& entry : entries)
            {
                const bool dir = entry.is_directory(ec);
                ec.clear();
                const auto label = (dir ? "[Folder]  " : "[File]  ") + entry.path().filename().string();
                const bool clicked = ImGui::Selectable(label.c_str(), m_Selected == entry.path());
                if (!dir && projectOpen && ImGui::BeginDragDropSource())
                {
                    const auto relative = entry.path().lexically_relative(m_Root).generic_string();
                    ImGui::SetDragDropPayload("LEVEL_ASSET", relative.c_str(), relative.size() + 1);
                    ImGui::TextUnformatted(label.c_str());
                    ImGui::EndDragDropSource();
                }
                if (clicked)
                {
                    if (dir) { m_Current = entry.path(); m_Selected.clear(); m_Preview.clear(); }
                    else Select(entry.path());
                    break;
                }
            }
            ImGui::EndChild();
            ImGui::SameLine();
            ImGui::BeginChild("Asset Details", ImVec2(0, 0), true);
            if (!m_Selected.empty())
            {
                ImGui::TextWrapped("%s", m_Selected.filename().string().c_str());
                if (Extension(m_Selected) == ".obj")
                {
                    ImGui::BeginDisabled(!projectOpen);
                    if (ImGui::Button("Add Mesh to Level")) placeMesh(m_Selected.lexically_relative(m_Root).generic_string());
                    ImGui::EndDisabled();
                }
                const auto ext = Extension(m_Selected);
                if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".wav")
                {
                    ImGui::BeginDisabled(!projectOpen);
                    if (ImGui::Button("Assign to Selection")) assignAsset(m_Selected.lexically_relative(m_Root).generic_string());
                    ImGui::EndDisabled();
                }
                if (m_Width && m_Height) ImGui::Text("Texture %u x %u", m_Width, m_Height);
                if (!m_Preview.empty()) ImGui::TextUnformatted(m_Preview.c_str());
            }
            else ImGui::TextDisabled("Select an asset to inspect.");
            ImGui::EndChild();
            ImGui::End();
        }
    };
}
