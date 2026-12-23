#include "Engine/Scene/Terrain.h"
#include <algorithm>
#include <cmath>

namespace Engine::Scene
{
    MeshData BuildTerrainData(const TerrainComponent& terrain)
    {
        constexpr int n = TerrainComponent::Resolution;
        auto height = [&](int x, int z)
        {
            return terrain.Heights[static_cast<size_t>(std::clamp(z, 0, n - 1) * n + std::clamp(x, 0, n - 1))];
        };
        MeshData data;
        for (int z = 0; z < n; ++z)
        for (int x = 0; x < n; ++x)
        {
            const float dx = static_cast<float>(std::min(x + 1, n - 1) - std::max(x - 1, 0));
            const float dz = static_cast<float>(std::min(z + 1, n - 1) - std::max(z - 1, 0));
            const Math::Vec3 normal = Math::Vec3(
                -(height(x + 1, z) - height(x - 1, z)) / dx, 1.0f,
                -(height(x, z + 1) - height(x, z - 1)) / dz).Normalized();
            data.Vertices.push_back({{static_cast<float>(x) - 8, height(x, z), static_cast<float>(z) - 8},
                normal, {static_cast<float>(x) * 0.25f, static_cast<float>(z) * 0.25f}});
            if (x < n - 1 && z < n - 1)
            {
                const auto a = static_cast<uint32_t>(z * n + x);
                data.Indices.insert(data.Indices.end(), {a, a + n, a + 1, a + 1, a + n, a + n + 1});
            }
        }
        return data;
    }

    void SculptTerrain(TerrainComponent& terrain, float x, float z, float radius, float strength)
    {
        if (radius <= 0) return;
        constexpr int n = TerrainComponent::Resolution;
        for (int iz = 0; iz < n; ++iz)
        for (int ix = 0; ix < n; ++ix)
        {
            const float dx = static_cast<float>(ix) - 8 - x, dz = static_cast<float>(iz) - 8 - z;
            const float falloff = std::max(0.0f, 1.0f - std::sqrt(dx * dx + dz * dz) / radius);
            terrain.Heights[static_cast<size_t>(iz * n + ix)] += strength * falloff;
        }
        ++terrain.Revision;
    }
}
