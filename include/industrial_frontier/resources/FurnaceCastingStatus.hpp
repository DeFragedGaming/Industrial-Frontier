#pragma once

#include "industrial_frontier/resources/EarlyMetallurgy.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace industrial_frontier
{
    struct FurnaceCastingStatus
    {
        int readyGrams = 0;
        int missingGrams = 0;
        int availableIngots = 0;
        std::string reason;
    };

    inline std::string FurnaceMetalSwitchBlock(const ClayFurnaceState& furnace,
        const std::string& nextMetal)
    {
        if (furnace.metalId == nextMetal)
            return {};
        if (furnace.castCount > 0)
            return "COLLECT THE EXISTING " +
                std::string(PrimitiveMetalName(furnace.metalId)) +
                " INGOTS BEFORE SWITCHING METALS";
        if (furnace.readyCopperKg > 0.00001f)
        {
            if (furnace.readyCopperKg + 0.0001f < ClayFurnaceWorld::IngotMassKg)
                return "COOL FURNACE AND CLEAR SMALL " +
                    std::string(PrimitiveMetalName(furnace.metalId)) +
                    " RESIDUE BEFORE LOADING " +
                    PrimitiveMetalName(nextMetal);
            return "POUR AND COLLECT REMAINING " +
                std::string(PrimitiveMetalName(furnace.metalId)) +
                " BEFORE LOADING " + PrimitiveMetalName(nextMetal);
        }
        return {};
    }

    inline FurnaceCastingStatus InspectFurnaceCasting(const ClayFurnaceState& furnace)
    {
        FurnaceCastingStatus result;
        result.readyGrams = std::max(0, static_cast<int>(
            std::lround(furnace.readyCopperKg * 1000.0f)));
        const float available = furnace.readyCopperKg + 0.0001f;
        result.availableIngots = std::max(0, static_cast<int>(
            std::floor(available / ClayFurnaceWorld::IngotMassKg)));
        result.missingGrams = result.availableIngots > 0 ? 0 :
            std::max(0, static_cast<int>(std::ceil(
                (ClayFurnaceWorld::IngotMassKg - available) * 1000.0f)));

        const std::string metal = PrimitiveMetalName(furnace.metalId);
        if (furnace.castCount > 0)
            result.reason = furnace.castingCoolingSeconds > 0.0f ?
                "INGOTS ARE COOLING - COLLECT AFTER 30 SECONDS" :
                "COLLECT THE FINISHED INGOTS BEFORE POURING AGAIN";
        else if (result.availableIngots == 0 && furnace.chargeCopperKg > 0.0f)
            result.reason = metal + " IS STILL SMELTING - ADD CHARCOAL AND WAIT";
        else if (result.availableIngots == 0 && result.readyGrams > 0)
            result.reason = metal + ": " + std::to_string(result.readyGrams) +
                "G READY, NEED " + std::to_string(result.missingGrams) +
                "G MORE. SMELT MORE " +
                (furnace.metalId == "tin" ? "CASSITERITE" : "OF THE SAME METAL");
        else if (result.availableIngots == 0)
            result.reason = furnace.metalId == "tin" ?
                "NO TIN READY - LOAD CASSITERITE AND ADD CHARCOAL" :
                "NO MELTED METAL READY - LOAD ORE AND ADD CHARCOAL";
        return result;
    }
}
