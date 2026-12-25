#include "Engine/Editor/Picking.h"
#include <catch2/catch_test_macros.hpp>

namespace
{
    using namespace Engine::Math;
    constexpr Vec3 Triangle[] = {{-1,-1,0}, {1,-1,0}, {0,1,0}};
    constexpr uint32_t Indices[] = {0,1,2};
}

TEST_CASE("Picking selects the closest transformed triangle", "[editor]")
{
    const auto ray = Engine::Editor::PickSegment::FromViewport(Mat4::Identity(), 0.5f, 0.5f);
    float nearest = 2;
    REQUIRE(ray.Hit(Mat4::Identity(), Triangle, Indices, nearest));
    REQUIRE(nearest == 0.5f);
    REQUIRE(ray.Hit(Mat4::Translate({0,0,-0.5f}) * Mat4::Scale({2,3,1}), Triangle, Indices, nearest));
    REQUIRE(nearest == 0.25f);
    REQUIRE_FALSE(ray.Hit(Mat4::Identity(), Triangle, Indices, nearest));
}

TEST_CASE("Picking rejects clipped, degenerate and invalid triangles", "[editor]")
{
    const auto ray = Engine::Editor::PickSegment::FromViewport(Mat4::Identity(), 0.5f, 0.5f);
    float nearest = 2;
    const uint32_t invalid[] = {0,1,20};
    REQUIRE_FALSE(ray.Hit(Mat4::Translate({0,0,2}), Triangle, Indices, nearest));
    REQUIRE_FALSE(ray.Hit(Mat4::Translate({0,0,-2}), Triangle, Indices, nearest));
    REQUIRE_FALSE(ray.Hit(Mat4::Scale({0,1,1}), Triangle, Indices, nearest));
    REQUIRE_FALSE(ray.Hit(Mat4::Identity(), Triangle, invalid, nearest));
}

TEST_CASE("Viewport coordinates use a top left origin", "[editor]")
{
    const auto ray = Engine::Editor::PickSegment::FromViewport(Mat4::Identity(), 0.25f, 0.25f);
    REQUIRE(ray.Start == Vec3(-0.5f, 0.5f, -1.0f));
    float nearest = 2;
    REQUIRE_FALSE(ray.Hit(Mat4::Identity(), Triangle, Indices, nearest));
    REQUIRE(ray.Hit(Mat4::Translate({-0.5f,0.5f,0}), Triangle, Indices, nearest));
}
