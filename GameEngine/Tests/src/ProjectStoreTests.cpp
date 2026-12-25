#include "Engine/Project/ProjectStore.h"
#include "Engine/Scene/BehaviorScript.h"
#include "Engine/Scene/SceneSerializer.h"

#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include <future>
#include <barrier>

namespace
{
    namespace fs = std::filesystem;
    struct ProjectFixture
    {
        fs::path Root = fs::temp_directory_path() / ("engine-test-" + std::to_string(Engine::UUID().Value()));
        Engine::ProjectStore Store;
        Engine::Scene::Scene Scene;
        ProjectFixture()
        {
            if (!fs::create_directory(Root)) throw std::runtime_error("Cannot create test folder");
        }
        ~ProjectFixture()
        {
            std::error_code ec;
            fs::remove_all(Root, ec);
        }
        fs::path Current() const
        {
            std::ifstream manifest(Store.Root() / "Project.engineproj");
            std::string type, version, id;
            manifest >> type >> version >> id;
            REQUIRE(version == "2");
            return Store.Root() / "Saves" / id;
        }
    };
}

TEST_CASE_METHOD(ProjectFixture, "Project creation and previous save recovery", "[project]")
{
    const auto path = Root / "Cube";
    Store.Create(path, Scene);
    REQUIRE(fs::is_directory(path / "Assets"));
    REQUIRE_THROWS(Store.Create(path, Scene));
    const auto object = Scene.CreateEntity("Extra");
    const auto id = Scene.GetRegistry().GetComponent<Engine::Scene::IDComponent>(object).ID;
    Store.Save(Scene);
    Store.Open(path / "Project.engineproj", Scene);
    REQUIRE_FALSE(Scene.FindEntityByID(id).IsNull());
    std::ofstream(Current() / "Scenes/Main.scene.yaml") << "invalid: [";
    REQUIRE_THROWS(Store.Open(path, Scene));
    REQUIRE_FALSE(Scene.FindEntityByID(id).IsNull());
    Store.Open(path, Scene, true);
    REQUIRE(Scene.FindEntityByID(id).IsNull());
    Store.Save(Scene);
    Store.Open(path, Scene);
    REQUIRE(Scene.FindEntityByID(id).IsNull());
}

TEST_CASE_METHOD(ProjectFixture, "Legacy scripts migrate only on save", "[project]")
{
    const auto path = Root / "Cube";
    fs::create_directories(path / "Scenes");
    fs::create_directory(path / "Scripts");
    std::ofstream(path / "Project.engineproj") << "EngineProject 1\n";
    const auto object = Scene.CreateEntity("Actor");
    const auto id = Scene.GetRegistry().GetComponent<Engine::Scene::IDComponent>(object).ID;
    Scene.GetRegistry().AddComponent<Engine::Scene::ScriptComponent>(object).Source = "move 0 1 0";
    Engine::Scene::SceneSerializer(Scene).SerializeToFile((path / "Scenes/Main.scene.yaml").string());
    const auto script = fs::path("Scripts") / (std::to_string(id.Value()) + ".engine");
    std::ofstream(path / script) << "move 1 0 0";
    Store.Open(path, Scene);
    REQUIRE(Store.IsLegacy());
    REQUIRE_FALSE(fs::exists(path / "Saves"));
    auto source = [&]() -> std::string& {
        return Scene.GetRegistry().GetComponent<Engine::Scene::ScriptComponent>(Scene.FindEntityByID(id)).Source;
    };
    REQUIRE(source() == "move 1 0 0");
    source().clear();
    Store.Save(Scene);
    REQUIRE_FALSE(Store.IsLegacy());
    REQUIRE(fs::file_size(Current() / script) == 0);
    Store.Open(path, Scene);
    REQUIRE(source().empty());
    Store.Open(path, Scene, true);
    REQUIRE(source() == "move 1 0 0");
}

TEST_CASE_METHOD(ProjectFixture, "Failed writes leave the active revision intact", "[project]")
{
    const auto path = Root / "Cube";
    Store.Create(path, Scene);
    const auto before = Current();
    const auto object = Scene.CreateEntity("Oversize");
    const auto id = Scene.GetRegistry().GetComponent<Engine::Scene::IDComponent>(object).ID;
    Scene.GetRegistry().AddComponent<Engine::Scene::ScriptComponent>(object).Source.assign(8192, 'a');
    REQUIRE_THROWS(Store.Save(Scene));
    REQUIRE(Current() == before);
    Store.Open(path, Scene);
    REQUIRE(Scene.FindEntityByID(id).IsNull());
    REQUIRE_THROWS(Store.Open(path, Scene, true));
}

TEST_CASE_METHOD(ProjectFixture, "Unknown formats and unsafe revision names are rejected", "[project]")
{
    Store.Create(Root / "Cube", Scene);
    for (const auto* header : {"EngineProject 2 123 123", "EngineProject 99", "EngineProject 2\n../other\n-", "EngineProject 2\n3\n../"})
    {
        std::ofstream(Root / "Project.engineproj") << header;
        REQUIRE_THROWS(Store.Open(Root, Scene));
        REQUIRE(Store.Root() == Root / "Cube");
    }
}

TEST_CASE_METHOD(ProjectFixture, "Saving from an outdated session requires reopening", "[project]")
{
    Store.Create(Root / "Cube", Scene);
    Engine::ProjectStore other;
    Engine::Scene::Scene copy;
    other.Open(Store.Root(), copy);
    Store.Save(Scene);
    REQUIRE_THROWS(other.Save(copy));
    other.Open(Store.Root(), copy);
    other.Save(copy);
}

TEST_CASE_METHOD(ProjectFixture, "Folder and manifest paths remain distinct", "[project]")
{
    const auto path = Root / "Project.engineproj";
    Store.Create(path / "", Scene);
    REQUIRE(Store.Root() == path);
    Store.Open(path / "", Scene);
    REQUIRE(Store.Root() == path);
    Store.Open(path / "Project.engineproj", Scene);
#ifdef _WIN32
    Store.Open(path / "PROJECT.ENGINEPROJ", Scene);
#endif
    REQUIRE(Store.Root() == path);
    Store.Save(Scene);
    Store.Save(Scene);
    REQUIRE_THROWS(Store.Open(Current() / "Scenes/Main.scene.yaml", Scene));
}

TEST_CASE_METHOD(ProjectFixture, "Largest editor script survives saving and reopening", "[project]")
{
    Store.Create(Root / "Cube", Scene);
    const auto entity = Scene.CreateEntity("Script");
    const auto id = Scene.GetRegistry().GetComponent<Engine::Scene::IDComponent>(entity).ID;
    const std::string source(8191, '#');
    Scene.GetRegistry().AddComponent<Engine::Scene::ScriptComponent>(entity).Source = source;
    Store.Save(Scene);
    Store.Open(Store.Root(), Scene);
    REQUIRE(Scene.GetRegistry().GetComponent<Engine::Scene::ScriptComponent>(Scene.FindEntityByID(id)).Source == source);
}

TEST_CASE_METHOD(ProjectFixture, "Only one concurrent editor can publish the same base", "[project]")
{
    Store.Create(Root / "Cube", Scene);
    Engine::ProjectStore other;
    Engine::Scene::Scene copy;
    other.Open(Store.Root(), copy);
    std::barrier start(2);
    auto save = [&](Engine::ProjectStore& project, Engine::Scene::Scene& scene)
    {
        start.arrive_and_wait();
        try { project.Save(scene); return true; }
        catch (const std::runtime_error&) { return false; }
    };
    auto first = std::async(std::launch::async, [&] { return save(Store, Scene); });
    const bool second = save(other, copy);
    REQUIRE(first.get() != second);
    Store.Open(Root / "Cube", Scene);
    Store.Save(Scene);
}

TEST_CASE_METHOD(ProjectFixture, "Save As preserves edits without changing the original", "[project]")
{
    const auto source = Root / "Cube";
    const auto destination = Root / "New World";
    Store.Create(source, Scene);
    fs::create_directory(source / "Assets/Audio");
    std::ofstream(source / "Assets/Audio/clip.wav") << "data";
    std::ofstream(source / "EditorTabs.json") << "[]";
    const auto entity = Scene.CreateEntity("Unsaved Actor");
    const auto id = Scene.GetRegistry().GetComponent<Engine::Scene::IDComponent>(entity).ID;
    Scene.GetRegistry().AddComponent<Engine::Scene::ScriptComponent>(entity).Source = "move 0 1 0";
    Store.SaveAs(destination, Scene);
    REQUIRE(Store.Root() == destination);
    REQUIRE(fs::file_size(destination / "Assets/Audio/clip.wav") == 4);
    REQUIRE(fs::exists(destination / "EditorTabs.json"));
    Store.Open(destination, Scene);
    REQUIRE(Scene.GetRegistry().GetComponent<Engine::Scene::ScriptComponent>(Scene.FindEntityByID(id)).Source == "move 0 1 0");
    REQUIRE_THROWS(Store.Open(destination, Scene, true));
    Store.Open(source, Scene);
    REQUIRE(Scene.FindEntityByID(id).IsNull());
}

TEST_CASE_METHOD(ProjectFixture, "Save As rejects nested and existing destinations and cleans staging", "[project]")
{
    const auto source = Root / "Cube";
    Store.Create(source, Scene);
    REQUIRE_THROWS(Store.SaveAs(source / "Assets/New", Scene));
    REQUIRE_THROWS(Store.SaveAs(Root, Scene));
    const auto entity = Scene.CreateEntity("Cannot save");
    Scene.GetRegistry().AddComponent<Engine::Scene::ScriptComponent>(entity).Source.assign(8192, 'x');
    REQUIRE_THROWS(Store.SaveAs(Root / "Copy", Scene));
    REQUIRE(Store.Root() == source);
    REQUIRE_FALSE(fs::exists(Root / "Copy"));
    for (const auto& entry : fs::directory_iterator(Root))
        REQUIRE(entry.path() == source);
}
