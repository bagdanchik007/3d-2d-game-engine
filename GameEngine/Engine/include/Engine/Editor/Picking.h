#pragma once

#include "Engine/Math/Math.h"
#include <cmath>
#include <cstdint>
#include <span>

namespace Engine::Editor
{
    // Keep t in [0,1] between the clip planes, even for scaled objects.
    struct PickSegment
    {
        Math::Vec3 Start;
        Math::Vec3 Delta;

        static PickSegment FromViewport(const Math::Mat4& inverseViewProjection, float u, float v)
        {
            const auto point = [&](float z)
            {
                const auto p = inverseViewProjection * Math::Vec4(2 * u - 1, 1 - 2 * v, z, 1);
                return p.XYZ() / p.w;
            };
            const auto start = point(-1);
            return {start, point(1) - start};
        }

        bool Hit(const Math::Mat4& model, std::span<const Math::Vec3> positions,
                 std::span<const uint32_t> indices, float& nearest) const
        {
            const auto world = [&](uint32_t index)
            {
                return (model * Math::Vec4(positions[index], 1)).XYZ();
            };
            bool hit = false;
            for (std::size_t i = 0; i + 2 < indices.size(); i += 3)
            {
                const auto a = indices[i], b = indices[i + 1], c = indices[i + 2];
                if (a >= positions.size() || b >= positions.size() || c >= positions.size()) continue;
                const auto first = world(a);
                const auto edge1 = world(b) - first;
                const auto edge2 = world(c) - first;
                const auto h = Math::Cross(Delta, edge2);
                const float det = Math::Dot(edge1, h);
                if (std::abs(det) < 1e-8f) continue;
                const auto relative = Start - first;
                const float u = Math::Dot(relative, h) / det;
                if (u < 0 || u > 1) continue;
                const auto q = Math::Cross(relative, edge1);
                const float v = Math::Dot(Delta, q) / det;
                if (v < 0 || u + v > 1) continue;
                const float t = Math::Dot(edge2, q) / det;
                if (t >= 0 && t < nearest && t <= 1)
                {
                    nearest = t;
                    hit = true;
                }
            }
            return hit;
        }
    };
}
