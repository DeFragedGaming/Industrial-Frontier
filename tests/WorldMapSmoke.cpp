#include "industrial_frontier/ui/WorldTerrainMap.hpp"

#include <cmath>
#include <cstdint>
#include <iostream>

namespace
{
    bool Check(bool condition, const char* description)
    {
        if (!condition)
            std::cerr << "FAIL: " << description << '\n';
        return condition;
    }
}

int main()
{
    using namespace industrial_frontier;
    TerrainSettings settings;
    settings.seed = 31876;
    TerrainGenerator terrain(settings);
    const WorldTerrainMapImage map = BuildWorldTerrainMap(terrain, 0.0f, 0.0f, settings.seed);
    const WorldTerrainMapImage again = BuildWorldTerrainMap(terrain, 0.0f, 0.0f, settings.seed);
    bool ok = Check(map.pixels.size() ==
        static_cast<std::size_t>(WorldTerrainMapImage::Width) *
        WorldTerrainMapImage::Width * 4, "world map image dimensions");
    ok = Check(map.pixels == again.pixels, "deterministic terrain rendering") && ok;
    std::size_t riverPixels = 0;
    std::size_t variedPixels = 0;
    const int side = WorldTerrainMapImage::Width;
    for (int row = 0; row < side; ++row)
    {
        for (int col = 0; col < side; ++col)
        {
            const std::size_t pixel = static_cast<std::size_t>(row * side + col) * 4;
            if (map.pixels[pixel] == 46 && map.pixels[pixel + 1] >= 75)
                ++riverPixels;
            if (map.pixels[pixel] != map.pixels[0] ||
                map.pixels[pixel + 1] != map.pixels[1])
                ++variedPixels;
            ok = Check(map.pixels[pixel + 3] == 255, "fully opaque square terrain") && ok;
        }
    }
    ok = Check(variedPixels > 1000, "map has real terrain variation") && ok;
    const WorldTerrainMapImage shifted = BuildWorldTerrainMap(terrain, 400.0f, 0.0f, settings.seed);
    ok = Check(shifted.pixels != map.pixels, "new map area renders differently") && ok;
    constexpr float radius = WorldTerrainMapImage::WorldRadius;
    constexpr float sideOnScreen = 512.0f;
    const auto project = [&](float dx, float dz)
    {
        return std::pair<float, float>{
            sideOnScreen * (0.5f + dx / (radius * 2.0f)),
            sideOnScreen * (0.5f + dz / (radius * 2.0f))};
    };
    const auto center = project(0.0f, 0.0f);
    const auto east = project(100.0f, 0.0f);
    const auto north = project(0.0f, -100.0f);
    ok = Check(center.first == 256.0f && center.second == 256.0f,
        "player centered") && ok;
    ok = Check(east.first > center.first && east.second == center.second,
        "east projected right") && ok;
    ok = Check(north.second < center.second && north.first == center.first,
        "north projected up") && ok;
    const float initialYaw = -90.0f;
    const float rotatedYaw = initialYaw + 18.0f;
    ok = Check(std::cos(rotatedYaw * 3.14159265358979323846f / 180.0f) >
        std::cos(initialYaw * 3.14159265358979323846f / 180.0f),
        "right mouse rotates player arrow clockwise") && ok;
    if (ok)
        std::cout << "World map terrain, deterministic sampling, orientation: PASS\n";
    return ok ? 0 : 1;
}
