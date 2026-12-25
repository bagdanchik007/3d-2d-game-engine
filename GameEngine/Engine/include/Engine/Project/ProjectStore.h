#pragma once

#include <cstddef>
#include <filesystem>
#include <string>

namespace Engine::Scene { class Scene; }

namespace Engine
{
    // One session per open project. No dependency on ImGui or the renderer.
    class ProjectStore
    {
    public:
        static constexpr std::size_t MaxScriptBytes = 8191;
        void Create(const std::filesystem::path& path, Scene::Scene& scene);
        void Open(const std::filesystem::path& path, Scene::Scene& scene, bool previous = false);
        void Save(Scene::Scene& scene);
        void SaveAs(const std::filesystem::path& path, Scene::Scene& scene);
        const std::filesystem::path& Root() const { return m_Root; }
        bool IsLegacy() const { return m_Current == "legacy"; }

    private:
        void CreateFrom(const std::filesystem::path& path, Scene::Scene& scene, const std::filesystem::path& source);
        std::filesystem::path m_Root;
        std::string m_Current;
        std::string m_Head;
    };
}
