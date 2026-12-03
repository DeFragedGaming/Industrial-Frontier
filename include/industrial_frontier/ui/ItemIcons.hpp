#pragma once

#include "industrial_frontier/ui/ItemLayout.hpp"
#include "industrial_frontier/resources/PrimitiveItems.hpp"
#include "industrial_frontier/ui/UIRenderer.hpp"

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace industrial_frontier
{
    inline std::string NormalizeIconId(std::string_view input)
    {
        std::string result;
        result.reserve(input.size());
        for (const unsigned char ch : input)
        {
            if (std::isalnum(ch))
                result.push_back(static_cast<char>(std::tolower(ch)));
            else if (ch == '_' || ch == '-' || ch == ' ')
            {
                if (!result.empty() && result.back() != '_')
                    result.push_back('_');
            }
        }
        if (!result.empty() && result.back() == '_')
            result.pop_back();
        return result;
    }

    inline std::string FallbackMineralIcon(std::string_view displayName)
    {
        const std::string name = NormalizeIconId(displayName);
        if (name.find("cassiterite") != std::string::npos ||
            name.find("tin_ore") != std::string::npos)
            return "cassiterite";
        if (name.find("chalcopyrite") != std::string::npos)
            return "chalcopyrite";
        if (name.find("bornite") != std::string::npos)
            return "bornite";
        if (name.find("azurite") != std::string::npos)
            return "azurite";
        if (name.find("malachite") != std::string::npos)
            return "malachite";
        if (name.find("copper") != std::string::npos)
            return "native_copper";
        if (name.find("pebble") != std::string::npos)
            return "pebble";
        return "raw_stone";
    }

    inline std::string OreStageIconSuffix(OreProcessingStage stage)
    {
        switch (stage)
        {
            case OreProcessingStage::Raw: return {};
            case OreProcessingStage::Crushed: return "_crushed";
            case OreProcessingStage::Ground: return "_ground";
            case OreProcessingStage::Roasted: return "_roasted";
            case OreProcessingStage::Concentrate: return "_concentrate";
            case OreProcessingStage::Tailings: return "_tailings";
        }
        return {};
    }

    inline std::string OreBatchIconId(const InventoryOreBatch& ore)
    {
        std::string base = NormalizeIconId(ore.primaryMineralId);
        if (base.empty() || base.size() > 60 ||
            base.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") !=
                std::string::npos)
            base = FallbackMineralIcon(ore.displayName);
        if (base == "unknown_invalid" || base == "unknown" || base == "unclassified")
            base = FallbackMineralIcon(ore.displayName);
        return base + OreStageIconSuffix(ore.processingStage);
    }

    inline std::string ItemIconId(const InventoryState& inventory,
        const std::string& key)
    {
        const int logical = ItemLayout::Resolve(inventory, key);
        if (logical < 0)
            return {};
        if (static_cast<std::size_t>(logical) < inventory.oreBatches.size())
            return OreBatchIconId(inventory.oreBatches[static_cast<std::size_t>(logical)]);
        return inventory.items[static_cast<std::size_t>(logical) -
            inventory.oreBatches.size()].itemId;
    }

    inline float ItemDurabilityRatio(const InventoryState& inventory,
        const std::string& key)
    {
        const int logical = ItemLayout::Resolve(inventory, key);
        if (logical < 0 ||
            static_cast<std::size_t>(logical) < inventory.oreBatches.size())
            return -1.0f;
        const auto& stack = inventory.items[static_cast<std::size_t>(logical) -
            inventory.oreBatches.size()];
        const auto* def = FindPrimitiveItem(stack.itemId);
        if (!def || def->maximumDurability == 0)
            return -1.0f;
        return static_cast<float>(stack.durability) /
            static_cast<float>(def->maximumDurability);
    }

    inline void DrawDurability(UIRenderer& ui, float x, float y,
        float width, float ratio)
    {
        if (ratio < 0.0f)
            return;
        ratio = std::clamp(ratio, 0.0f, 1.0f);
        ui.DrawRectangle(x, y, width, 5.0f,
            UIColor{0.05f, 0.06f, 0.07f, 1.0f});
        const UIColor color = ratio > 0.5f ? UIColor{0.33f, 0.82f, 0.44f, 1.0f} :
            ratio > 0.2f ? UIColor{0.95f, 0.72f, 0.22f, 1.0f} :
            UIColor{0.90f, 0.24f, 0.22f, 1.0f};
        ui.DrawRectangle(x, y, width * ratio, 5.0f, color);
    }
}
