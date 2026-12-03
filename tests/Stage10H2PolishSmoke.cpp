#include "industrial_frontier/ui/PolishHelpers.hpp"
#include "industrial_frontier/ui/WorldTargetPresentation.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <string>

int main()
{
    using namespace industrial_frontier;
    assert(std::string(OreNextOperation(OreProcessingStage::Raw)).find("crusher") != std::string::npos);
    assert(std::string(OreNextOperation(OreProcessingStage::Crushed)).find("mill") != std::string::npos);
    assert(std::string(OreNextOperation(OreProcessingStage::Ground)).find("sluice") != std::string::npos);
    assert(std::string(OreNextOperation(OreProcessingStage::Roasted)).find("furnace") != std::string::npos);
    assert(std::string(OreNextOperation(OreProcessingStage::Tailings)).find("Leftover") != std::string::npos);
    assert(CurrentDirection(1.0f, 0.0f) == "E");
    assert(CurrentDirection(-1.0f, 0.0f) == "W");
    assert(CurrentDirection(0.0f, 1.0f) == "N");
    assert(CurrentDirection(0.0f, -1.0f) == "S");
    assert(CurrentDirection(1.0f, 1.0f) == "NE");
    assert(CurrentDirection(0.0f, 0.0f) == "STILL");
    assert(WorkPercent(12.0f, 24.0f) == 50);
    assert(WorkPercent(120.0f, 24.0f) == 100);
    assert(WorkPercent(-12.0f, 24.0f) == 0);
    assert(WorkPercent(0.0f, 0.0f) == 0);
    assert(IsResourceNotice("+2 WOODEN STICKS"));
    assert(IsResourceNotice("+2.4 KG MALACHITE"));
    assert(IsResourceNotice("COLLECTED 2 COPPER INGOTS"));
    assert(!IsResourceNotice("FURNACE CANNOT ACCEPT THIS ORE"));
    assert(TargetPresentation("CLAY FURNACE", true) == WorldTargetPresentation::Detailed);
    assert(TargetPresentation("STONE", false) == WorldTargetPresentation::Compact);
    assert(TargetPresentation("MALACHITE", true) == WorldTargetPresentation::Compact);
    assert(TargetPresentation("GRASS", false) == WorldTargetPresentation::Hidden);
    std::cout << "Stage 10H-2 polish helpers passed\n";
}
