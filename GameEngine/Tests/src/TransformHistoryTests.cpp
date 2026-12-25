#include "Engine/Editor/TransformHistory.h"
#include <catch2/catch_test_macros.hpp>

namespace
{
    struct Editing
    {
        Engine::Scene::Scene Level;
        Engine::Editor::TransformHistory History;
        Engine::ECS::Entity Cube = Level.CreateEntity("Cube");
        Engine::UUID ID = Level.GetRegistry().GetComponent<Engine::Scene::IDComponent>(Cube).ID;
        Engine::Scene::TransformComponent& Value = Level.GetRegistry().GetComponent<Engine::Scene::TransformComponent>(Cube);

        void Move(float x, bool drag = false)
        {
            const auto before = Value;
            Value.Position.x = x;
            History.Record(ID, before, Value, drag);
        }
    };
}

TEST_CASE_METHOD(Editing, "One continuous drag is one undo step", "[history]")
{
    Move(1, true);
    Move(2, true);
    History.EndGesture();
    Move(3, true);
    REQUIRE(History.Apply(Level, false) == Cube);
    REQUIRE(Value.Position.x == 2.0f);
    REQUIRE(History.Apply(Level, false) == Cube);
    REQUIRE(Value.Position.x == 0.0f);
    REQUIRE_FALSE(History.CanUndo());
    REQUIRE(History.Apply(Level, true) == Cube);
    REQUIRE(Value.Position.x == 2.0f);
    Move(4);
    REQUIRE_FALSE(History.CanRedo());
}

TEST_CASE_METHOD(Editing, "History respects locks and never edits a replacement entity", "[history]")
{
    Move(3);
    auto& appearance = Level.GetRegistry().AddComponent<Engine::Scene::RenderableComponent>(Cube);
    appearance.Locked = true;
    REQUIRE(History.Apply(Level, false).IsNull());
    REQUIRE(History.CanUndo());
    Level.DestroyEntity(Cube);
    const auto replacement = Level.CreateEntity("Replacement");
    REQUIRE(History.Apply(Level, false).IsNull());
    REQUIRE(Level.GetRegistry().GetComponent<Engine::Scene::TransformComponent>(replacement).Position.x == 0.0f);
    REQUIRE_FALSE(History.CanUndo());
}

TEST_CASE_METHOD(Editing, "History discards a cancelled drag and invalidates unexpected changes", "[history]")
{
    Move(1, true);
    Move(0, true);
    REQUIRE_FALSE(History.CanUndo());
    Move(3);
    Value.Position.x = 8;
    REQUIRE(History.Apply(Level, false).IsNull());
    REQUIRE(Value.Position.x == 8.0f);
    REQUIRE_FALSE(History.CanUndo());
}

TEST_CASE_METHOD(Editing, "Transform history retains the most recent 128 operations", "[history]")
{
    for (int i = 1; i <= 130; ++i) Move(static_cast<float>(i));
    for (int i = 0; i < 128; ++i) REQUIRE(History.Apply(Level, false) == Cube);
    REQUIRE_FALSE(History.CanUndo());
    REQUIRE(Value.Position.x == 2.0f);
    History.Clear();
    REQUIRE_FALSE(History.CanRedo());
}

TEST_CASE_METHOD(Editing, "Undo skips objects whose transform was removed", "[history]")
{
    Move(2);
    Level.GetRegistry().RemoveComponent<Engine::Scene::TransformComponent>(Cube);
    REQUIRE(History.Apply(Level, false).IsNull());
    REQUIRE_FALSE(History.CanUndo());
}
