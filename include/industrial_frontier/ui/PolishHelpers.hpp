#pragma once

#include "industrial_frontier/resources/PlayerInventory.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace industrial_frontier
{
    inline const char* OreNextOperation(OreProcessingStage stage)
    {
        switch (stage)
        {
            case OreProcessingStage::Raw: return "Next: Edge-runner crusher (E load, hold R)";
            case OreProcessingStage::Crushed: return "Next: Hand mill (E load, hold R)";
            case OreProcessingStage::Ground: return "Next: River sluice (E load, current required)";
            case OreProcessingStage::Roasted: return "Next: Check furnace suitability";
            case OreProcessingStage::Concentrate: return "Next: Check smelting and metallurgy options";
            case OreProcessingStage::Tailings: return "Leftover material from separation";
        }
        return "Check the Field Guide for processing";
    }

    inline std::string CurrentDirection(float x, float z)
    {
        if (!std::isfinite(x) || !std::isfinite(z) ||
            x * x + z * z < 0.0001f)
            return "STILL";
        const float ax = std::abs(x);
        const float az = std::abs(z);
        if (ax > az * 2.4142f)
            return x > 0.0f ? "E" : "W";
        if (az > ax * 2.4142f)
            return z > 0.0f ? "N" : "S";
        if (x > 0.0f)
            return z > 0.0f ? "NE" : "SE";
        return z > 0.0f ? "NW" : "SW";
    }

    inline bool IsResourceNotice(const std::string& text)
    {
        return (!text.empty() && text.front() == '+') ||
            text.rfind("COLLECTED ", 0) == 0 ||
            (text.find("STICKS") != std::string::npos &&
             text.find("WOOD LOGS") != std::string::npos);
    }

    inline int WorkPercent(float done, float total)
    {
        if (!(total > 0.0f) || !std::isfinite(done) || !std::isfinite(total))
            return 0;
        return static_cast<int>(std::round(
            100.0f * std::clamp(done / total, 0.0f, 1.0f)));
    }
}
