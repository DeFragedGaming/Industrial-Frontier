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
    struct TerrainMinimapImage
    {
        static constexpr int Width = 96;
        static constexpr float WorldRadius = 96.0f;
        std::vector<std::uint8_t> pixels;
    };

    inline TerrainMinimapImage BuildTerrainMinimap(
        const TerrainGenerator& terrain, float playerX, float playerZ, int seed)
    {
        constexpr int side = TerrainMinimapImage::Width;
        constexpr float radius = TerrainMinimapImage::WorldRadius;
        constexpr float step = (2.0f * radius) / side;
        std::array<float, side * side> heights{};
        std::array<std::uint8_t, side * side> biomes{};
        std::array<bool, side * side> water{};
        const std::array<std::array<float, 3>, 7> colors{{
            {{92.0f, 125.0f, 67.0f}},
            {{53.0f, 104.0f, 65.0f}},
            {{152.0f, 133.0f, 83.0f}},
            {{99.0f, 135.0f, 79.0f}},
            {{131.0f, 127.0f, 109.0f}},
            {{112.0f, 123.0f, 117.0f}},
            {{190.0f, 199.0f, 201.0f}}
        }};

        TerrainMinimapImage result;
        result.pixels.resize(side * side * 4, 0);
        for (int row = 0; row < side; ++row)
        {
            for (int col = 0; col < side; ++col)
            {
                const int index = row * side + col;
                const float worldX = playerX + (col + 0.5f - side * 0.5f) * step;
                const float worldZ = playerZ + (row + 0.5f - side * 0.5f) * step;
                heights[index] = terrain.GetHeight(worldX, worldZ);
                biomes[index] = static_cast<std::uint8_t>(terrain.GetBiome(worldX, worldZ));
                float surface = 0.0f, flowX = 0.0f, flowZ = 0.0f, speed = 0.0f;
                water[index] = terrain.GetRiverWater(worldX, worldZ,
                    surface, flowX, flowZ, speed);
            }
        }

        for (int row = 0; row < side; ++row)
        {
            for (int col = 0; col < side; ++col)
            {
                const int index = row * side + col;
                const float px = (col + 0.5f - side * 0.5f) / (side * 0.5f);
                const float py = (row + 0.5f - side * 0.5f) / (side * 0.5f);
                const float distance = std::sqrt(px * px + py * py);
                auto* pixel = &result.pixels[static_cast<std::size_t>(index) * 4];
                if (distance > 1.0f)
                {
                    continue;
                }
                if (distance >= 0.97f)
                {
                    pixel[0] = 202;
                    pixel[1] = 166;
                    pixel[2] = 91;
                    pixel[3] = 255;
                    continue;
                }
                if (distance >= 0.952f)
                {
                    pixel[0] = 31;
                    pixel[1] = 41;
                    pixel[2] = 38;
                    pixel[3] = 255;
                    continue;
                }
                const int left = row * side + std::max(0, col - 1);
                const int right = row * side + std::min(side - 1, col + 1);
                const int up = std::max(0, row - 1) * side + col;
                const int down = std::min(side - 1, row + 1) * side + col;
                const float dx = (heights[right] - heights[left]) / (2.0f * step);
                const float dz = (heights[down] - heights[up]) / (2.0f * step);
                const float slope = std::sqrt(dx * dx + dz * dz);
                const float sunlight = std::clamp(0.86f - dx * 0.22f + dz * 0.28f,
                    0.52f, 1.22f);
                const std::uint8_t biome = std::min<std::uint8_t>(6, biomes[index]);
                std::array<float, 3> base = colors[biome];
                const float worldX = playerX + (col + 0.5f - side * 0.5f) * step;
                const float worldZ = playerZ + (row + 0.5f - side * 0.5f) * step;
                const auto cellX = static_cast<std::int32_t>(std::floor(worldX * 0.62f));
                const auto cellZ = static_cast<std::int32_t>(std::floor(worldZ * 0.62f));
                std::uint32_t hash = static_cast<std::uint32_t>(seed);
                hash ^= static_cast<std::uint32_t>(cellX) * 0x9E3779B9u;
                hash ^= static_cast<std::uint32_t>(cellZ) * 0x85EBCA6Bu;
                hash ^= hash >> 16;
                hash *= 0x7feb352du;
                hash ^= hash >> 15;
                const float noise = static_cast<float>((hash >> 8) & 255u) / 255.0f;
                const float variation = 0.92f + noise * 0.15f;
                if (water[index])
                {
                    base = {46.0f, 110.0f, 145.0f};
                    if (noise > 0.77f)
                        base = {58.0f, 127.0f, 157.0f};
                }
                else if (slope > 0.78f && biome != 6)
                {
                    base = {122.0f, 117.0f, 105.0f};
                }
                else if (slope > 0.38f && biome <= 3)
                {
                    base = {118.0f, 129.0f, 89.0f};
                }
                else if (biome == 1 && noise > 0.71f)
                {
                    base = {37.0f, 83.0f, 46.0f};
                }
                const float shaded = std::clamp(sunlight * variation, 0.55f, 1.25f);
                for (int component = 0; component < 3; ++component)
                {
                    pixel[component] = static_cast<std::uint8_t>(
                        std::clamp(base[component] * shaded, 0.0f, 255.0f));
                }
                pixel[3] = 255;
            }
        }
        return result;
    }
}
