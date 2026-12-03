#pragma once

#include "industrial_frontier/resources/PlayerInventory.hpp"

#include <cmath>
#include <cstddef>
#include <vector>

namespace industrial_frontier
{
    struct FurnaceOreSelection
    {
        template <typename FeedPredicate>
        static std::vector<std::size_t> Indices(
            const std::vector<InventoryOreBatch>& batches,
            FeedPredicate accepts)
        {
            std::vector<std::size_t> indices;
            for (std::size_t i = 0; i < batches.size(); ++i)
            {
                const auto& batch = batches[i];
                if (batch.processingStage == OreProcessingStage::Tailings ||
                    !std::isfinite(batch.massKg) || batch.massKg <= 0.0f)
                    continue;
                if (accepts(batch))
                    indices.push_back(i);
            }
            return indices;
        }
    };
}
