#pragma once

#include "industrial_frontier/resources/EarlyMetallurgy.hpp"
#include "industrial_frontier/resources/PlayerInventory.hpp"

#include <string>

namespace industrial_frontier
{
    inline constexpr std::uint32_t BronzeCopperIngots = 9;
    inline constexpr std::uint32_t BronzeTinIngots = 1;
    inline constexpr std::uint32_t BronzeYieldIngots = 10;
    inline constexpr float BronzeSmeltDurationSeconds = 90.0f;

    inline std::string BronzeChargeProblem(const PlayerInventory& inventory,
        const ClayFurnaceState& furnace)
    {
        if (furnace.chargeCopperKg > 0.00001f)
            return "FINISH THE CURRENT FURNACE CHARGE FIRST";
        if ((furnace.readyCopperKg > 0.00001f || furnace.castCount != 0) &&
            furnace.metalId != "bronze")
            return "CAST AND CLEAR THE EXISTING METAL BEFORE ALLOYING";
        if (furnace.readyCopperKg +
            BronzeYieldIngots * ClayFurnaceWorld::IngotMassKg >
            ClayFurnaceWorld::MaximumReadyCopperKg + 0.0001f)
            return "FURNACE RESERVOIR IS FULL - CAST BRONZE FIRST";
        if (inventory.ItemCount("copper_ingot") < BronzeCopperIngots ||
            inventory.ItemCount("tin_ingot") < BronzeTinIngots)
            return "NEED 9 COPPER INGOTS AND 1 TIN INGOT";
        return {};
    }

    inline bool LoadBronzeCharge(PlayerInventory& inventory,
        ClayFurnaceWorld& furnaces, std::uint64_t id, std::string& feedback)
    {
        const auto* furnace = furnaces.Find(id);
        if (!furnace)
        {
            feedback = "NO CLAY FURNACE SELECTED";
            return false;
        }
        feedback = BronzeChargeProblem(inventory, *furnace);
        if (!feedback.empty())
            return false;
        PlayerInventory proposed = inventory;
        if (!proposed.RemoveItem("copper_ingot", BronzeCopperIngots) ||
            !proposed.RemoveItem("tin_ingot", BronzeTinIngots))
        {
            feedback = "BRONZE INGREDIENTS COULD NOT BE RESERVED";
            return false;
        }
        if (!furnaces.AddCharge(id,
            BronzeYieldIngots * ClayFurnaceWorld::IngotMassKg,
            "Copper and Tin Bronze Charge", "bronze", BronzeSmeltDurationSeconds))
        {
            feedback = "FURNACE CANNOT ACCEPT THE BRONZE CHARGE";
            return false;
        }
        inventory = proposed;
        feedback = "LOADED BRONZE: 9 COPPER + 1 TIN | ADD CHARCOAL";
        return true;
    }
}
