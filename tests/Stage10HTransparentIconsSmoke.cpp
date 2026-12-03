#include "industrial_frontier/ui/ItemIcons.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
    void Require(bool condition, const std::string& message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    void RequireTransparentPNG(const std::filesystem::path& path)
    {
        Require(std::filesystem::is_regular_file(path), "missing PNG " + path.string());
        std::ifstream input(path, std::ios::binary);
        std::array<unsigned char, 26> header{};
        input.read(reinterpret_cast<char*>(header.data()), header.size());
        Require(input.gcount() == static_cast<std::streamsize>(header.size()) &&
            header[0] == 137 && header[1] == 80 && header[2] == 78 &&
            header[3] == 71 && header[4] == 13 && header[5] == 10 &&
            header[6] == 26 && header[7] == 10 && header[25] == 6,
            "not an alpha-enabled RGBA PNG " + path.string());
    }
}

int main(int argc, char** argv)
{
    using namespace industrial_frontier;
    Require(argc == 3, "expected icons directory and minerals catalog");
    const std::filesystem::path icons(argv[1]);
    std::ifstream catalog(argv[2]);
    Require(catalog.good(), "mineral catalog unavailable");

    for (const auto& item : PrimitiveItems)
    {
        RequireTransparentPNG(icons / (std::string(item.id) + ".png"));
        InventoryState inventory;
        inventory.items.push_back({std::string(item.id), 1, 0});
        Require(ItemIconId(inventory, ItemLayout::ItemKey(std::string(item.id))) == item.id,
            "primitive item icon mapping mismatch");
    }

    const std::array<OreProcessingStage, 6> stages = {
        OreProcessingStage::Raw, OreProcessingStage::Crushed,
        OreProcessingStage::Ground, OreProcessingStage::Roasted,
        OreProcessingStage::Concentrate, OreProcessingStage::Tailings
    };
    std::string row;
    std::getline(catalog, row);
    unsigned int count = 0;
    while (std::getline(catalog, row))
    {
        if (row.empty())
            continue;
        const auto tab = row.find('\t');
        Require(tab != std::string::npos, "invalid mineral row");
        const std::string id = row.substr(0, tab);
        for (auto stage : stages)
        {
            InventoryOreBatch ore;
            ore.depositId = 42;
            ore.primaryMineralId = id;
            ore.displayName = "Same label regardless of state";
            ore.processingStage = stage;
            ore.massKg = 1.5f;
            InventoryState inventory;
            inventory.oreBatches.push_back(ore);
            const std::string expected = id + OreStageIconSuffix(stage);
            Require(ItemIconId(inventory, ItemLayout::OreKey(ore)) == expected,
                "state mapped to wrong icon: " + expected);
            RequireTransparentPNG(icons / (expected + ".png"));
        }
        RequireTransparentPNG(icons / (id + "_powdered.png"));
        ++count;
    }
    Require(count >= 90, "missing minerals in coverage test");

    InventoryOreBatch unknown;
    unknown.primaryMineralId = "unknown--invalid";
    unknown.displayName = "Unclassified rock";
    unknown.processingStage = OreProcessingStage::Ground;
    Require(OreBatchIconId(unknown) == "raw_stone_ground",
        "unknown processed material must have matching generic fallback");
    RequireTransparentPNG(icons / "raw_stone_ground.png");
    std::cout << "Verified " << count << " minerals x " << stages.size()
        << " processing stages and " << PrimitiveItems.size()
        << " primitive RGBA icons\n";
    return 0;
}
