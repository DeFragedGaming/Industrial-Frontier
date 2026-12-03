#define DrawText DrawTextA
#include "industrial_frontier/ui/UIRenderer.hpp"
#include "industrial_frontier/ui/MachineContextMenu.hpp"
#ifndef DrawText
#error Windows text macro was not restored
#endif
#undef DrawText

#include <cassert>
#include <iostream>

using namespace industrial_frontier;

int main()
{
    constexpr int width = 1280;
    constexpr int height = 720;
    for (const InteractionMachine kind : {
        InteractionMachine::Furnace, InteractionMachine::Crusher,
        InteractionMachine::Mill, InteractionMachine::Sluice,
        InteractionMachine::Campfire})
    {
        const float x = MachineContextMenu::Left(width) + 50.0f;
        const float row = MachineContextMenu::Top(height,kind) +
            MachineContextMenu::HeaderHeight;
        const std::size_t count = MachineContextMenu::Count(kind);
        assert(count > 0);
        assert(MachineContextMenu::At(kind,0) != MachineMenuAction::None);
        assert(MachineContextMenu::At(kind,count - 1) == MachineMenuAction::Close);
        for (std::size_t i = 0; i < count; ++i)
        {
            const auto action = MachineContextMenu::At(kind,i);
            assert(MachineContextMenu::Hit(width,height,kind,x,
                row + i * MachineContextMenu::RowHeight + 12.0f) == action);
        }
        assert(MachineContextMenu::Hit(width,height,kind,
            x,row - 12.0f) == MachineMenuAction::None);
        assert(MachineContextMenu::Contains(width,height,kind,
            x,row - 12.0f));
        assert(MachineContextMenu::Hit(width,height,kind,
            0.0f,row) == MachineMenuAction::None);
        MachineContextState state{};
        state.kind = kind;
        assert(MachineContextMenu::Enabled(MachineMenuAction::Close,state));
        assert(!MachineContextMenu::Enabled(MachineMenuAction::Dismantle,state));
        state.canDismantle = true;
        assert(MachineContextMenu::Enabled(MachineMenuAction::Dismantle,state));
    }

    const auto furnace = InteractionMachine::Furnace;
    assert(MachineContextMenu::At(furnace,0) == MachineMenuAction::Load);
    assert(MachineContextMenu::At(furnace,2) == MachineMenuAction::Pour);
    assert(MachineContextMenu::At(furnace,6) == MachineMenuAction::Alloy);
    assert(MachineContextMenu::At(furnace,8) == MachineMenuAction::Close);
    MachineContextState alloyState{};
    alloyState.kind = furnace;
    assert(!MachineContextMenu::Enabled(MachineMenuAction::Alloy, alloyState));
    alloyState.canAlloy = true;
    assert(MachineContextMenu::Enabled(MachineMenuAction::Alloy, alloyState));
    assert(MachineContextMenu::At(InteractionMachine::Crusher,2) == MachineMenuAction::Crank);
    assert(MachineContextMenu::At(InteractionMachine::Mill,2) == MachineMenuAction::Crank);
    assert(MachineContextMenu::At(InteractionMachine::Sluice,2) == MachineMenuAction::Collect);
    assert(MachineContextMenu::At(InteractionMachine::Campfire,0) == MachineMenuAction::Interact);
    assert(MachineContextMenu::Count(InteractionMachine::None) == 0);
    for (int viewportHeight : {360, 480, 600, 720, 1080})
    {
        for (const auto kind : {InteractionMachine::Furnace,
            InteractionMachine::Crusher, InteractionMachine::Mill,
            InteractionMachine::Sluice, InteractionMachine::Campfire})
        {
            const auto panel = MachineContextMenu::Geometry(800,viewportHeight,kind);
            assert(panel.top >= 0.0f);
            assert(panel.top + panel.height <= viewportHeight + 0.01f);
            for (std::size_t i=0;i<MachineContextMenu::Count(kind);++i)
            {
                const float y=panel.top+panel.header+(i+0.5f)*panel.row;
                assert(MachineContextMenu::Hit(800,viewportHeight,kind,
                    panel.left+panel.width*0.5f,y) == MachineContextMenu::At(kind,i));
            }
            assert(MachineContextMenu::Contains(800,viewportHeight,kind,
                panel.left+20.0f,panel.top+panel.height-8.0f));
        }
    }
    std::cout << "Machine menu layout and click tests passed\n";
}
