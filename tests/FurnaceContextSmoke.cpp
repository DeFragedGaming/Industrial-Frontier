#define DrawText DrawTextA
#include "industrial_frontier/ui/UIRenderer.hpp"
#include "industrial_frontier/ui/FurnaceContextMenu.hpp"
#ifndef DrawText
#error Windows DrawText alias was not restored
#endif
#undef DrawText

#include <cassert>
#include <iostream>

using namespace industrial_frontier;

int main()
{
    constexpr int width = 1280;
    constexpr int height = 720;
    const float x = FurnaceContextMenu::Left(width) + 30.0f;
    const float y = FurnaceContextMenu::Top(height) + FurnaceContextMenu::HeaderHeight;
    const auto hit = [&](int i)
    {
        return FurnaceContextMenu::Hit(width, height, x,
            y + FurnaceContextMenu::RowHeight * i + 14.0f);
    };
    assert(hit(0) == FurnaceMenuAction::LoadOre);
    assert(hit(1) == FurnaceMenuAction::AddFuel);
    assert(hit(2) == FurnaceMenuAction::PourMetal);
    assert(hit(3) == FurnaceMenuAction::Collect);
    assert(hit(4) == FurnaceMenuAction::NextOre);
    assert(hit(5) == FurnaceMenuAction::ClearResidue);
    assert(hit(6) == FurnaceMenuAction::Dismantle);
    assert(hit(7) == FurnaceMenuAction::Close);
    assert(FurnaceContextMenu::Hit(width, height, x, y - 10.0f) ==
        FurnaceMenuAction::None);
    assert(FurnaceContextMenu::Hit(width, height, 0.0f, y) ==
        FurnaceMenuAction::None);

    HUDWorldState hud{};
    assert(!FurnaceContextMenu::Enabled(FurnaceMenuAction::LoadOre, hud));
    hud.furnaceTarget = true;
    hud.furnaceCanLoad = true;
    assert(FurnaceContextMenu::Enabled(FurnaceMenuAction::LoadOre, hud));
    assert(!FurnaceContextMenu::Enabled(FurnaceMenuAction::PourMetal, hud));
    hud.furnaceCanLoad = false;
    hud.furnaceCanPour = true;
    assert(!FurnaceContextMenu::Enabled(FurnaceMenuAction::LoadOre, hud));
    assert(FurnaceContextMenu::Enabled(FurnaceMenuAction::PourMetal, hud));
    hud.furnaceCanCollect = true;
    assert(FurnaceContextMenu::Enabled(FurnaceMenuAction::Collect, hud));
    hud.furnaceCanFuel = true;
    assert(FurnaceContextMenu::Enabled(FurnaceMenuAction::AddFuel, hud));
    hud.furnaceCanCycle = true;
    assert(FurnaceContextMenu::Enabled(FurnaceMenuAction::NextOre, hud));
    hud.furnaceCanClear = true;
    assert(FurnaceContextMenu::Enabled(FurnaceMenuAction::ClearResidue, hud));
    assert(FurnaceContextMenu::Enabled(FurnaceMenuAction::Close, hud));

    std::cout << "Furnace context menu smoke test passed\n";
}
