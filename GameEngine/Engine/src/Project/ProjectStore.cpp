#include "Engine/Project/ProjectStore.h"

#include "Engine/ECS/View.h"
#include "Engine/Scene/BehaviorScript.h"
#include "Engine/Scene/SceneSerializer.h"

#include <fstream>
#include <stdexcept>
#include <utility>
#include <system_error>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#include <cstdio>
#endif

namespace Engine
{
    namespace
    {
        namespace fs = std::filesystem;
        using Path = fs::path;
        constexpr auto Manifest = "Project.engineproj";
        constexpr auto MainScene = "Scenes/Main.scene.yaml";
        constexpr auto MaxScript = ProjectStore::MaxScriptBytes;

        // Lock a stable file, not the manifest inode replaced by each commit.
        class SaveLock
        {
        public:
            explicit SaveLock(const Path& root)
            {
                const auto path = root / ".save.lock";
#ifdef _WIN32
                m_File = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
                if (m_File == INVALID_HANDLE_VALUE)
                    throw std::runtime_error("Cannot lock project. Check permissions or another editor.");
#else
                m_File = open(path.c_str(), O_CREAT | O_WRONLY | O_CLOEXEC, 0600);
                if (m_File < 0) throw std::runtime_error("Cannot create project lock");
                if (flock(m_File, LOCK_EX | LOCK_NB) != 0)
                {
                    close(m_File);
                    throw std::runtime_error("Another editor is saving this project");
                }
#endif
            }
            SaveLock(const SaveLock&) = delete;
            SaveLock& operator=(const SaveLock&) = delete;
#ifdef _WIN32
            ~SaveLock() { CloseHandle(m_File); }
        private:
            HANDLE m_File;
#else
            ~SaveLock() { close(m_File); }
        private:
            int m_File;
#endif
        };

        void Publish(const Path& source, const Path& target, bool replace)
        {
#ifdef _WIN32
            const DWORD flags = replace ? MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH : MOVEFILE_WRITE_THROUGH;
            if (!MoveFileExW(source.c_str(), target.c_str(), flags))
                throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "Cannot publish project");
#elif defined(__linux__)
            if (renameat2(AT_FDCWD, source.c_str(), AT_FDCWD, target.c_str(), replace ? 0U : RENAME_NOREPLACE) != 0)
                throw std::system_error(errno, std::generic_category(), "Cannot publish project");
#else
            if (!replace && fs::exists(target)) throw std::runtime_error("Project already exists");
            fs::rename(source, target);
#endif
        }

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
                || index.Head == index.Previous || !ValidID(index.Head) || (index.Previous != "-" && index.Previous != "legacy"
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

        void CopyProjectFiles(const Path& source, const Path& destination)
        {
            if (fs::is_symlink(source))
                throw std::runtime_error("Save As does not follow linked assets");
#ifdef _WIN32
            const auto attributes = GetFileAttributesW(source.c_str());
            if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
                throw std::runtime_error("Cannot copy linked or inaccessible project files");
#endif
            if (fs::is_regular_file(source))
            {
                fs::copy_file(source, destination);
                return;
            }
            if (!fs::is_directory(source)) throw std::runtime_error("Unsupported project file");
            fs::create_directory(destination);
            for (const auto& entry : fs::directory_iterator(source))
                CopyProjectFiles(entry.path(), destination / entry.path().filename());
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
                        throw std::runtime_error("Invalid script file or more than 8191 bytes");
                    std::ifstream input(path, std::ios::binary);
                    std::string text(MaxScript + 1, '\0');
                    input.read(text.data(), static_cast<std::streamsize>(text.size()));
                    if (!input.eof() || input.bad()) throw std::runtime_error("Cannot read script");
                    text.resize(static_cast<std::size_t>(input.gcount()));
                    script.Source = std::move(text);
                }
                if (script.Source.size() > MaxScript || script.Source.find('\0') != std::string::npos)
                    throw std::runtime_error("Invalid script text or more than 8191 bytes");
                if (writing) WriteFile(path, script.Source);
            });
        }
    }

    void ProjectStore::Open(const Path& path, Scene::Scene& scene, bool previous)
    {
        auto root = Folder(path);
        if (fs::is_regular_file(root))
        {
            if (!fs::equivalent(root, root.parent_path() / Manifest))
                throw std::runtime_error("Select Project.engineproj or its directory");
            root = root.parent_path();
        }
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
        Scene::Scene fresh;
        const auto cube = fresh.CreateEntity("Cube");
        fresh.GetRegistry().AddComponent<Scene::RenderableComponent>(cube, Math::Vec3(0.3f, 0.7f, 0.65f));
        CreateFrom(path, fresh, {});
        scene = std::move(fresh);
    }

    void ProjectStore::SaveAs(const Path& path, Scene::Scene& scene)
    {
        if (m_Root.empty()) throw std::runtime_error("Open a project before using Save As");
        CreateFrom(path, scene, m_Root);
    }

    void ProjectStore::CreateFrom(const Path& path, Scene::Scene& scene, const Path& source)
    {
        ProjectStore next;
        auto target = Folder(path);
        if (fs::exists(target)) throw std::runtime_error("Choose a new folder that does not exist");
        if (!source.empty())
        {
            auto parent = target.parent_path();
            while (!parent.empty())
            {
                if (fs::exists(parent) && fs::equivalent(parent, source))
                    throw std::runtime_error("Choose a destination outside the open project");
                if (parent == parent.parent_path()) break;
                parent = parent.parent_path();
            }
        }
        fs::create_directories(target.parent_path());
        next.m_Root = target.parent_path() / (".creating-" + std::to_string(UUID().Value()));
        if (!fs::create_directory(next.m_Root)) throw std::runtime_error("Cannot stage new project");
        try
        {
            if (!source.empty())
            {
                for (const auto* name : {"Assets", "Plugins", "EditorTabs.json"})
                    if (fs::exists(source / name) || fs::is_symlink(source / name))
                        CopyProjectFiles(source / name, next.m_Root / name);
            }
            next.Save(scene);
            Publish(next.m_Root, target, false);
        }
        catch (...)
        {
            std::error_code ec;
            fs::remove_all(next.m_Root, ec);
            throw;
        }
        next.m_Root = std::move(target);
        *this = std::move(next);
    }

    void ProjectStore::Save(Scene::Scene& scene)
    {
        if (m_Root.empty()) throw std::runtime_error("Open a project before saving");
        const SaveLock lock(m_Root);
        const auto manifest = m_Root / Manifest;
        if (m_Head.empty() ? fs::exists(manifest) : ReadIndex(m_Root).Head != m_Head)
            throw std::runtime_error("Project changed on disk. Use Save As to keep your edits or reopen the project.");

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
        Publish(pending, manifest, !m_Head.empty());
        m_Current = revision;
        m_Head = std::move(revision);
    }
}
