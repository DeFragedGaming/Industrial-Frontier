#pragma once

#include "industrial_frontier/world/TerrainGenerator.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace industrial_frontier
{
    struct WorldTerrainMapImage
    {
        static constexpr int Width = 192;
        static constexpr float WorldRadius = 384.0f;
        std::vector<std::uint8_t> pixels;
    };

    inline WorldTerrainMapImage BuildWorldTerrainMap(
        const TerrainGenerator& terrain, float centerX, float centerZ, int seed)
    {
        constexpr int side = WorldTerrainMapImage::Width;
        constexpr float radius = WorldTerrainMapImage::WorldRadius;
        constexpr float step = radius * 2.0f / static_cast<float>(side);
        constexpr std::array<std::array<float, 3>, 7> colors{{
            {{92.0f, 125.0f, 67.0f}},
            {{53.0f, 104.0f, 65.0f}},
            {{152.0f, 133.0f, 83.0f}},
            {{99.0f, 135.0f, 79.0f}},
            {{131.0f, 127.0f, 109.0f}},
            {{112.0f, 123.0f, 117.0f}},
            {{190.0f, 199.0f, 201.0f}}
        }};
        std::vector<float> heights(static_cast<std::size_t>(side) * side);
        std::vector<std::uint8_t> biomes(static_cast<std::size_t>(side) * side);
        std::vector<std::uint8_t> water(static_cast<std::size_t>(side) * side);
        WorldTerrainMapImage map;
        map.pixels.resize(static_cast<std::size_t>(side) * side * 4, 255);

        for (int row = 0; row < side; ++row)
        {
            for (int col = 0; col < side; ++col)
            {
                const std::size_t index = static_cast<std::size_t>(row) * side + col;
                const float x = centerX + (static_cast<float>(col) + 0.5f -
                    static_cast<float>(side) * 0.5f) * step;
                const float z = centerZ + (static_cast<float>(row) + 0.5f -
                    static_cast<float>(side) * 0.5f) * step;
                heights[index] = terrain.GetHeight(x, z);
                biomes[index] = static_cast<std::uint8_t>(terrain.GetBiome(x, z));
                float surface = 0.0f;
                float flowX = 0.0f;
                float flowZ = 0.0f;
                float speed = 0.0f;
                water[index] = terrain.GetRiverWater(x, z, surface, flowX, flowZ, speed) ? 1 : 0;
            }
        }

        for (int row = 0; row < side; ++row)
        {
            for (int col = 0; col < side; ++col)
            {
                const std::size_t index = static_cast<std::size_t>(row) * side + col;
                const std::size_t left = static_cast<std::size_t>(row) * side + std::max(0, col - 1);
                const std::size_t right = static_cast<std::size_t>(row) * side + std::min(side - 1, col + 1);
                const std::size_t up = static_cast<std::size_t>(std::max(0, row - 1)) * side + col;
                const std::size_t down = static_cast<std::size_t>(std::min(side - 1, row + 1)) * side + col;
                const float dx = (heights[right] - heights[left]) / (2.0f * step);
                const float dz = (heights[down] - heights[up]) / (2.0f * step);
                const float slope = std::sqrt(dx * dx + dz * dz);
                const float light = std::clamp(0.90f - dx * 0.22f + dz * 0.27f, 0.56f, 1.22f);
                const std::uint8_t biome = std::min<std::uint8_t>(6, biomes[index]);
                auto base = colors[biome];
                const int cellX = static_cast<int>(std::floor(
                    centerX * 0.37f + static_cast<float>(col) * step * 0.37f));
                const int cellZ = static_cast<int>(std::floor(
                    centerZ * 0.37f + static_cast<float>(row) * step * 0.37f));
                std::uint32_t hash = static_cast<std::uint32_t>(seed);
                hash ^= static_cast<std::uint32_t>(cellX) * 0x9e3779b9u;
                hash ^= static_cast<std::uint32_t>(cellZ) * 0x85ebca6bu;
                hash ^= hash >> 16;
                hash *= 0x7feb352du;
                hash ^= hash >> 15;
                const float noise = static_cast<float>((hash >> 8) & 255u) / 255.0f;
                if (water[index])
                {
                    base = {46.0f, 110.0f, 145.0f};
                    if (noise > 0.75f)
                        base = {59.0f, 127.0f, 158.0f};
                }
                else if (slope > 0.70f && biome != 6)
                {
                    base = {125.0f, 119.0f, 106.0f};
                }
                else if (slope > 0.35f && biome <= 3)
                {
                    base = {118.0f, 130.0f, 91.0f};
                }
                else if (biome == 1 && noise > 0.70f)
                {
                    base = {37.0f, 83.0f, 46.0f};
                }
                const float shade = std::clamp(light * (0.93f + noise * 0.13f), 0.53f, 1.23f);
                for (int channel = 0; channel < 3; ++channel)
                {
                    map.pixels[index * 4 + channel] = static_cast<std::uint8_t>(
                        std::clamp(base[channel] * shade, 0.0f, 255.0f));
                }
            }
        }
        return map;
    }
}
