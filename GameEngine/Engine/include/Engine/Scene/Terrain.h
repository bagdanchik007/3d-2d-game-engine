#pragma once

#include "Engine/Renderer/Mesh.h"
#include <array>

namespace Engine::Scene
{
    struct TerrainComponent
    {
        static constexpr int Resolution = 17;
        std::array<float, Resolution * Resolution> Heights{};
        uint32_t Revision = 0;
    };

    [[nodiscard]] MeshData BuildTerrainData(const TerrainComponent& terrain);
    void SculptTerrain(TerrainComponent& terrain, float x, float z, float radius, float strength);
}
