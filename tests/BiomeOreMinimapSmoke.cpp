#include "industrial_frontier/resources/GeologyGenerator.hpp"
#include "industrial_frontier/world/TerrainGenerator.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <unordered_map>

using namespace industrial_frontier;

int main(int argc, char** argv)
{
    if (argc < 2)
        return 2;
    TerrainSettings terrainSettings;
    terrainSettings.seed = 12345;
    TerrainGenerator terrain(terrainSettings);
    GeologyGenerator geology(terrainSettings.seed, &terrain);
    std::string error;
    if (!geology.LoadCatalog(argv[1], error))
    {
        std::cerr << error << '\n';
        return 3;
    }
    const auto first = geology.FindSurfaceDeposits(-900.0f, 900.0f, -900.0f, 900.0f);
    const auto second = geology.FindSurfaceDeposits(-900.0f, 900.0f, -900.0f, 900.0f);
    if (first.size() != second.size())
        return 4;
    int tinTotal = 0;
    int copperTotal = 0;
    int valleyTin = 0;
    int uplandTin = 0;
    int mineralLabels = 0;
    std::unordered_map<int,int> biomeCounts;
    for (std::size_t i = 0; i < first.size(); ++i)
    {
        const auto& deposit = first[i];
        const auto& matching = second[i];
        if (deposit.id != matching.id || deposit.mineralId != matching.mineralId)
            return 5;
        const auto* mineral = geology.FindMineral(deposit.mineralId);
        if (!mineral)
            return 6;
        if (!mineral->targetElements.empty())
            ++mineralLabels;
        const auto biome = terrain.GetBiome(deposit.x, deposit.z);
        ++biomeCounts[static_cast<int>(biome)];
        if (mineral->commodity == "Tin")
        {
            ++tinTotal;
            if (biome == WorldBiome::RiverValley) ++valleyTin;
            if (biome == WorldBiome::Highlands || biome == WorldBiome::RockyFoothills) ++uplandTin;
        }
        if (mineral->commodity == "Copper") ++copperTotal;
    }
    for (const auto& [biome,count] : biomeCounts) std::cout << WorldBiomeName(static_cast<WorldBiome>(biome)) << ": " << count << "\n";
    std::cout << "Surface deposits " << first.size() << " tin " << tinTotal
              << " copper " << copperTotal << " valley-tin " << valleyTin
              << " upland-tin " << uplandTin << " label-ready " << mineralLabels
              << " biomes " << biomeCounts.size() << '\n';
    if (first.size() < 150 || tinTotal < 12 || copperTotal < 20 ||
        valleyTin + uplandTin < 8 || biomeCounts.size() < 4 || mineralLabels < 100)
        return 7;
    const auto* copperOre = geology.FindMineral("malachite");
    const auto* tinOre = geology.FindMineral("cassiterite");
    if (!copperOre || !tinOre || copperOre->targetElements.empty() ||
        tinOre->targetElements.empty() || copperOre->targetElements.front() != "Cu" ||
        tinOre->targetElements.front() != "Sn")
        return 9;
    if (std::string(WorldBiomeName(WorldBiome::RiverValley)) != "RIVER VALLEY" ||
        terrain.GetBiome(15.0f, 20.0f) != terrain.GetBiome(15.0f, 20.0f))
        return 8;
    return 0;
}
