#include "Engine/Project/ProjectStore.h"

#include "Engine/ECS/View.h"
#include "Engine/Scene/BehaviorScript.h"
#include "Engine/Scene/SceneSerializer.h"

#include <fstream>
#include <stdexcept>
#include <utility>

namespace Engine
{
    namespace
    {
        namespace fs = std::filesystem;
        using Path = fs::path;
        constexpr auto Manifest = "Project.engineproj";
        constexpr auto MainScene = "Scenes/Main.scene.yaml";
        constexpr std::size_t MaxScript = 8190;

        struct Index
        {
            std::string Head;
            std::string Previous;
        };

        bool ValidID(const std::string& id)
        {
            return !id.empty() && id.size() <= 20 && id.find_first_not_of("0123456789") == std::string::npos;
        }

        Index ReadIndex(const Path& root)
        {
            std::ifstream file(root / Manifest);
            std::string type, version, extra;
            if (!(file >> type >> version) || type != "EngineProject")
                throw std::runtime_error("Missing or invalid Project.engineproj");
            if (version == "1" && !(file >> extra)) return {"legacy", "-"};
            Index index;
            if (version != "2" || !(file >> index.Head >> index.Previous) || (file >> extra)
                || !ValidID(index.Head) || (index.Previous != "-" && index.Previous != "legacy"
                    && !ValidID(index.Previous)))
                throw std::runtime_error("Unsupported or damaged project manifest");
            return index;
        }

        Path Folder(const Path& path)
        {
            if (path.empty()) throw std::runtime_error("Enter a project folder");
            auto root = fs::absolute(path).lexically_normal();
            if (root.filename().empty()) root = root.parent_path();
            return root;
        }

        void WriteFile(const Path& path, const std::string& text)
        {
            std::ofstream file(path, std::ios::binary);
            file << text;
            file.close();
            if (!file) throw std::runtime_error("Cannot write " + path.string());
        }

        void Scripts(const Path& base, Scene::Scene& scene, bool writing)
        {
            auto& registry = scene.GetRegistry();
            ECS::View<Scene::IDComponent, Scene::ScriptComponent> scripts(registry);
            scripts.Each([&](ECS::Entity, Scene::IDComponent& id, Scene::ScriptComponent& script)
            {
                const auto path = base / "Scripts" / (std::to_string(id.ID.Value()) + ".engine");
                if (!writing && fs::exists(path))
                {
                    if (!fs::is_regular_file(path) || fs::file_size(path) > MaxScript)
                        throw std::runtime_error("Invalid script file or more than 8190 bytes");
                    std::ifstream input(path);
                    std::string text(MaxScript + 1, '\0');
                    input.read(text.data(), static_cast<std::streamsize>(text.size()));
                    if (!input.eof() || input.bad()) throw std::runtime_error("Cannot read script");
                    text.resize(static_cast<std::size_t>(input.gcount()));
                    script.Source = std::move(text);
                }
                if (script.Source.size() > MaxScript || script.Source.find('\0') != std::string::npos)
                    throw std::runtime_error("Invalid script text or more than 8190 bytes");
                if (writing) WriteFile(path, script.Source);
            });
        }
    }

    void ProjectStore::Open(const Path& path, Scene::Scene& scene, bool previous)
    {
        auto root = Folder(path);
        if (root.filename() == Manifest) root = root.parent_path();
        auto index = ReadIndex(root);
        auto revision = previous ? index.Previous : index.Head;
        if (revision == "-") throw std::runtime_error("No previous save available");
        const auto base = revision == "legacy" ? root : root / "Saves" / revision;
        Scene::Scene loaded;
        if (!Scene::SceneSerializer(loaded).DeserializeFromFile((base / MainScene).string()))
            throw std::runtime_error("Cannot load scene. Try opening the previous save.");
        Scripts(base, loaded, false);
        scene = std::move(loaded);
        m_Root = std::move(root);
        m_Head = std::move(index.Head);
        m_Current = std::move(revision);
    }

    void ProjectStore::Create(const Path& path, Scene::Scene& scene)
    {
        ProjectStore next;
        next.m_Root = Folder(path);
        if (!fs::create_directories(next.m_Root))
            throw std::runtime_error("Choose a new folder that does not exist");
        Scene::Scene fresh;
        const auto cube = fresh.CreateEntity("Cube");
        fresh.GetRegistry().AddComponent<Scene::RenderableComponent>(cube, Math::Vec3(0.3f, 0.7f, 0.65f));
        next.Save(fresh);
        scene = std::move(fresh);
        *this = std::move(next);
    }

    void ProjectStore::Save(Scene::Scene& scene)
    {
        if (m_Root.empty()) throw std::runtime_error("Open a project before saving");
        const auto manifest = m_Root / Manifest;
        if (m_Head.empty() ? fs::exists(manifest) : ReadIndex(m_Root).Head != m_Head)
            throw std::runtime_error("Project changed on disk. Reopen before saving.");

        // Build a separate revision. Only the final rename publishes it.
        auto revision = std::to_string(UUID().Value());
        const auto base = m_Root / "Saves" / revision;
        fs::create_directories(m_Root / "Assets");
        fs::create_directories(base.parent_path());
        if (!fs::create_directory(base)) throw std::runtime_error("Save directory collision");
        fs::create_directory(base / "Scenes");
        fs::create_directory(base / "Scripts");
        Scripts(base, scene, true);
        Scene::SceneSerializer(scene).SerializeToFile((base / MainScene).string());
        const auto pending = base / Manifest;
        WriteFile(pending, "EngineProject 2\n" + revision + "\n" + (m_Current.empty() ? "-" : m_Current) + "\n");
        fs::rename(pending, manifest);
        m_Current = revision;
        m_Head = std::move(revision);
    }
}
