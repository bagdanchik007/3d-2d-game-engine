#include "Engine/Scene/BehaviorScript.h"
#include "Engine/Scene/SceneSerializer.h"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <filesystem>

TEST_CASE("Behavior scripts validate and update transforms", "[behavior]")
{
    using namespace Engine::Scene;
    std::vector<BehaviorCommand> commands;
    std::string error;
    REQUIRE(CompileBehavior("move 2 0 0\nrotate 0 1 0 90\npulse 0.2 1\n", commands, error));
    REQUIRE(commands.size() == 3);
    TransformComponent initial, transform;
    UpdateBehavior(commands, transform, initial, 0.25f, 0.25f);
    REQUIRE(transform.Position.x == Catch::Approx(0.5f));
    REQUIRE(transform.Scale.x == Catch::Approx(1.2f));
    REQUIRE(transform.Rotation.y > 0.0f);
    REQUIRE_FALSE(CompileBehavior("rotate 0 0 0 90", commands, error));
    REQUIRE(error.find("Line 1") != std::string::npos);
    REQUIRE_FALSE(CompileBehavior("move 1 2 3 extra", commands, error));
}

TEST_CASE("Scene round trips appearance and script", "[behavior][scene]")
{
    using namespace Engine::Scene;
    Scene scene;
    const auto entity = scene.CreateEntity("Scripted cube");
    scene.GetRegistry().AddComponent<RenderableComponent>(entity, Engine::Math::Vec3(0.1f, 0.2f, 0.3f));
    scene.GetRegistry().AddComponent<ScriptComponent>(entity).Source = "move 1 0 0\n";
    scene.GetRegistry().AddComponent<MeshComponent>(entity).AssetPath = "Assets/example.obj";
    const auto id = scene.GetRegistry().GetComponent<IDComponent>(entity).ID;
    const auto path = std::filesystem::temp_directory_path() / ("behavior_" + std::to_string(id.Value()) + ".yaml");
    struct Cleanup { std::filesystem::path Path; ~Cleanup() { std::error_code ec; std::filesystem::remove(Path, ec); } } cleanup{path};
    SceneSerializer(scene).SerializeToFile(path.string());
    Scene loaded;
    REQUIRE(SceneSerializer(loaded).DeserializeFromFile(path.string()));
    const auto restored = loaded.FindEntityByID(id);
    REQUIRE(loaded.GetRegistry().HasComponent<RenderableComponent>(restored));
    REQUIRE(loaded.GetRegistry().GetComponent<RenderableComponent>(restored).Color.y == Catch::Approx(0.2f));
    REQUIRE(loaded.GetRegistry().GetComponent<ScriptComponent>(restored).Source == "move 1 0 0\n");
    REQUIRE(loaded.GetRegistry().GetComponent<MeshComponent>(restored).AssetPath == "Assets/example.obj");
}

TEST_CASE("Verse subset round trips behavior nodes", "[behavior][verse]")
{
    using namespace Engine::Scene;
    std::vector<BehaviorCommand> commands, restored;
    std::string error;
    REQUIRE(CompileBehavior("move 1 2 3\nrotate 0 1 0 45\npulse 0.15 1\n", commands, error));
    const auto verse = FormatBehavior(commands, true);
    REQUIRE(CompileBehavior(verse, restored, error));
    REQUIRE(restored.size() == 3);
    REQUIRE(restored[0].Vector.y == Catch::Approx(2));
    REQUIRE(restored[1].Amount == Catch::Approx(45));
    REQUIRE(restored[2].Frequency == Catch::Approx(1));
    REQUIRE_FALSE(CompileBehavior("OnBegin<override>()<suspends>:void =\n    loop:\n        Sleep(0.0)\n        Unknown()\n", restored, error));
}

TEST_CASE("Terrain sculpting updates heights and mesh", "[terrain]")
{
    Engine::Scene::TerrainComponent terrain;
    auto flat = Engine::Scene::BuildTerrainData(terrain);
    REQUIRE(flat.Vertices.size() == 289);
    REQUIRE(flat.Indices.size() == 1536);
    Engine::Scene::SculptTerrain(terrain, 0, 0, 3, 2);
    auto raised = Engine::Scene::BuildTerrainData(terrain);
    REQUIRE(terrain.Revision == 1);
    REQUIRE(raised.Vertices[144].Position.y == Catch::Approx(2));
    REQUIRE(raised.Vertices[0].Position.y == Catch::Approx(0));
    REQUIRE(raised.Vertices[144].Normal.y > 0.0f);
}
