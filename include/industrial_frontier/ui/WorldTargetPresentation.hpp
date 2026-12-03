#pragma once

#include <string_view>

namespace industrial_frontier
{
    enum class WorldTargetPresentation
    {
        Hidden,
        Compact,
        Detailed
    };

    inline WorldTargetPresentation TargetPresentation(
        std::string_view name, bool isOre)
    {
        if (name.empty() || name == "NONE")
            return WorldTargetPresentation::Hidden;

        if (name.find("CRUSHER") != std::string_view::npos ||
            name.find("ORE MILL") != std::string_view::npos ||
            name.find("SLUICE") != std::string_view::npos ||
            name.find("FURNACE") != std::string_view::npos ||
            name.find("CAMPFIRE") != std::string_view::npos ||
            name.find("CHARCOAL CLAMP") != std::string_view::npos)
            return WorldTargetPresentation::Detailed;

        if (name.find(" PREVIEW") != std::string_view::npos)
            return WorldTargetPresentation::Detailed;

        if (name == "STONE" || name == "BEDROCK" ||
            name == "RAW STONE" || name == "LOOSE PEBBLE")
            return WorldTargetPresentation::Compact;

        if (name == "WOODEN CHEST" || name == "LOG FOUNDATION" || name == "LOG WALL" ||
            name == "LOG DOORFRAME" || name == "LOG WINDOW WALL" ||
            name == "LOG ROOF" || name == "LOG SUPPORT")
            return WorldTargetPresentation::Hidden;

        return isOre ? WorldTargetPresentation::Compact :
            WorldTargetPresentation::Hidden;
    }
}
