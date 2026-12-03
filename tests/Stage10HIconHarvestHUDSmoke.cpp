#include "industrial_frontier/resources/PrimitiveItems.hpp"
#include "industrial_frontier/forest/TreeHarvestDrops.hpp"
#include "industrial_frontier/ui/ItemIcons.hpp"
#include "industrial_frontier/ui/WorldTargetPresentation.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace
{
    void Require(bool condition, const char* description)
    {
        if (!condition)
            throw std::runtime_error(description);
    }
}

int main(int argc, char** argv)
{
    using namespace industrial_frontier;
    Require(argc == 3, "assets and mineral catalog paths required");
    const std::filesystem::path icons(argv[1]);
    const std::filesystem::path minerals(argv[2]);

    const auto hasIcon = [&icons](const std::string& id) {
        return std::filesystem::is_regular_file(icons / (id + ".png")) ||
            std::filesystem::is_regular_file(icons / (id + ".bmp"));
    };
    for (const PrimitiveItemDefinition& item : PrimitiveItems)
        Require(hasIcon(std::string(item.id)), "missing primitive item icon");

    std::ifstream catalog(minerals);
    Require(catalog.good(), "mineral database missing");
    std::string line;
    Require(static_cast<bool>(std::getline(catalog, line)), "mineral database header missing");
    int mineralCount = 0;
    while (std::getline(catalog, line))
    {
        if (line.empty())
            continue;
        const std::size_t delimiter = line.find('\t');
        Require(delimiter != std::string::npos, "invalid mineral row");
        const std::string id = line.substr(0, delimiter);
        Require(hasIcon(id), "missing mineral icon");
        ++mineralCount;
    }
    Require(mineralCount >= 90, "mineral icon coverage incomplete");

    InventoryState inventory;
    InventoryOreBatch ore;
    ore.depositId = 31;
    ore.primaryMineralId = "chalcopyrite";
    ore.displayName = "Chalcopyrite-bearing rock";
    ore.massKg = 2.5f;
    ore.components.push_back({"chalcopyrite", 0.65f, false});
    inventory.oreBatches.push_back(ore);
    inventory.items.push_back({"stone_axe", 1, 100});
    Require(ItemIconId(inventory, ItemLayout::OreKey(ore)) == "chalcopyrite",
        "inventory should show mineral-specific icon");
    Require(ItemIconId(inventory, ItemLayout::ItemKey("stone_axe")) == "stone_axe",
        "primitive icon mapping changed");
    inventory.oreBatches.front().primaryMineralId = "unknown--invalid";
    inventory.oreBatches.front().displayName = "Unclassified rock";
    Require(ItemIconId(inventory, ItemLayout::OreKey(inventory.oreBatches.front())) == "raw_stone",
        "unknown mineral needs visible fallback");

    Require(TargetPresentation("GRASS", false) == WorldTargetPresentation::Hidden,
        "grass should not display target box");
    Require(TargetPresentation("PINE TREE", false) == WorldTargetPresentation::Hidden,
        "trees should not display target box");
    Require(TargetPresentation("CLAY SOIL", false) == WorldTargetPresentation::Hidden,
        "dirt should not display target box");
    Require(TargetPresentation("LOG ROOF", true) == WorldTargetPresentation::Hidden,
        "building pieces should not display target box");
    Require(TargetPresentation("STONE", false) == WorldTargetPresentation::Compact,
        "stone should have compact target box");
    Require(TargetPresentation("LOOSE PEBBLE", false) == WorldTargetPresentation::Compact,
        "pebble should have compact target box");
    Require(TargetPresentation("CHALCOPYRITE [FINITE DEPOSIT]", true) ==
        WorldTargetPresentation::Compact, "ore should have compact target box");
    Require(TargetPresentation("PRIMITIVE EDGE-RUNNER CRUSHER", true) ==
        WorldTargetPresentation::Detailed, "crusher requires detailed target box");
    Require(TargetPresentation("HAND-POWERED ORE MILL", true) ==
        WorldTargetPresentation::Detailed, "mill requires detailed target box");
    Require(TargetPresentation("FLOW-POWERED RIVER SLUICE", true) ==
        WorldTargetPresentation::Detailed, "sluice requires detailed target box");
    Require(TargetPresentation("WOODEN CHEST", true) ==
        WorldTargetPresentation::Hidden, "chest is not a machine or ore");

    int noSticks = 0;
    int withSticks = 0;
    int maximum = 0;
    for (std::uint64_t tree = 1; tree < 4001; ++tree)
    {
        const std::uint32_t sticks = FelledTreeStickDrop(tree);
        Require(sticks <= 3, "stick drop exceeded maximum");
        Require(sticks == FelledTreeStickDrop(tree), "stick drop must be deterministic");
        if (sticks == 0)
            ++noSticks;
        else
            ++withSticks;
        maximum = std::max(maximum, static_cast<int>(sticks));
    }
    Require(noSticks >= 1000 && withSticks >= 1800 && maximum == 3,
        "stick drop distribution incorrect");
    std::cout << "All " << mineralCount << " mineral icons, " << PrimitiveItems.size()
        << " item icons, tree drops and world-target categories validated\n";
}
