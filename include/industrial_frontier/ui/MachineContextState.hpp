#pragma once

#include <string>

namespace industrial_frontier
{
    enum class InteractionMachine
    {
        None,
        Furnace,
        Crusher,
        Mill,
        Sluice,
        Campfire
    };

    struct MachineContextState
    {
        InteractionMachine kind = InteractionMachine::None;
        std::string title;
        std::string status;
        std::string detail;
        std::string pourUnavailableReason;
        std::string loadUnavailableReason;
        std::string furnaceMetal;
        std::string notice;
        bool canLoad = false;
        bool canFuel = false;
        bool canAlloy = false;
        bool canPour = false;
        bool canCollect = false;
        bool canCycle = false;
        bool canClear = false;
        bool canCrank = false;
        bool canInteract = false;
        bool canDismantle = false;
    };

}
