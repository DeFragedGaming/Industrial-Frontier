#include "industrial_frontier/resources/FurnaceOreSelection.hpp"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

using namespace industrial_frontier;

int main()
{
    const auto make = [](const char* name, OreProcessingStage stage, float mass)
    {
        InventoryOreBatch batch;
        batch.displayName = name;
        batch.massKg = mass;
        batch.processingStage = stage;
        return batch;
    };

    const std::vector<InventoryOreBatch> batches{
        make("Copper ore", OreProcessingStage::Raw, 2.0f),
        make("Copper tailings", OreProcessingStage::Tailings, 8.0f),
        make("Unsupported hematite", OreProcessingStage::Raw, 3.0f),
        make("Copper concentrate", OreProcessingStage::Concentrate, 4.0f),
        make("Empty ore", OreProcessingStage::Raw, 0.0f)
    };
    const auto options = FurnaceOreSelection::Indices(batches,
        [](const InventoryOreBatch& batch)
        {
            return batch.displayName == "Copper ore" ||
                batch.displayName == "Copper concentrate" ||
                batch.displayName == "Copper tailings";
        });
    assert(options.size() == 2);
    assert(options[0] == 0);
    assert(options[1] == 3);
    for (const auto i : options)
        assert(batches[i].processingStage != OreProcessingStage::Tailings);

    const auto none = FurnaceOreSelection::Indices(batches,
        [](const InventoryOreBatch&)
        {
            return false;
        });
    assert(none.empty());
    std::cout << "Furnace eligible-ore selection test passed\n";
}
