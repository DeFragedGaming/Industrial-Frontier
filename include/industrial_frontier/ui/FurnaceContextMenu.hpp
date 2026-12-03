#pragma once

#ifdef DrawText
#pragma push_macro("DrawText")
#undef DrawText
#define INDUSTRIAL_FRONTIER_RESTORE_DRAWTEXT_MACRO
#endif

#include "industrial_frontier/renderer/Renderer.hpp"
#include "industrial_frontier/ui/UIRenderer.hpp"

#include <algorithm>
#include <array>
#include <string_view>

namespace industrial_frontier
{
    enum class FurnaceMenuAction
    {
        None,
        LoadOre,
        AddFuel,
        PourMetal,
        Collect,
        NextOre,
        ClearResidue,
        Dismantle,
        Close
    };

    struct FurnaceContextMenu
    {
        static constexpr float Width = 386.0f;
        static constexpr float RowHeight = 37.0f;
        static constexpr float HeaderHeight = 118.0f;
        static constexpr std::array<FurnaceMenuAction, 8> Actions{
            FurnaceMenuAction::LoadOre,
            FurnaceMenuAction::AddFuel,
            FurnaceMenuAction::PourMetal,
            FurnaceMenuAction::Collect,
            FurnaceMenuAction::NextOre,
            FurnaceMenuAction::ClearResidue,
            FurnaceMenuAction::Dismantle,
            FurnaceMenuAction::Close
        };

        static const char* Label(FurnaceMenuAction action)
        {
            switch (action)
            {
                case FurnaceMenuAction::LoadOre: return "LOAD SELECTED ORE";
                case FurnaceMenuAction::AddFuel: return "ADD CHARCOAL (+45S)";
                case FurnaceMenuAction::PourMetal: return "POUR INTO MOLD";
                case FurnaceMenuAction::Collect: return "COLLECT INGOTS / RECOVER MOLD";
                case FurnaceMenuAction::NextOre: return "NEXT ORE BATCH";
                case FurnaceMenuAction::ClearResidue: return "CLEAR METAL RESIDUE";
                case FurnaceMenuAction::Dismantle: return "DISMANTLE FURNACE";
                case FurnaceMenuAction::Close: return "CLOSE";
                case FurnaceMenuAction::None: return "";
            }
            return "";
        }

        static bool Enabled(FurnaceMenuAction action, const HUDWorldState& hud)
        {
            if (!hud.furnaceTarget)
                return false;
            switch (action)
            {
                case FurnaceMenuAction::LoadOre: return hud.furnaceCanLoad;
                case FurnaceMenuAction::AddFuel: return hud.furnaceCanFuel;
                case FurnaceMenuAction::PourMetal: return hud.furnaceCanPour;
                case FurnaceMenuAction::Collect: return hud.furnaceCanCollect ||
                    hud.furnaceSmeltLabel == "SMELTING: IDLE";
                case FurnaceMenuAction::NextOre: return hud.furnaceCanCycle;
                case FurnaceMenuAction::ClearResidue: return hud.furnaceCanClear;
                case FurnaceMenuAction::Dismantle: return true;
                case FurnaceMenuAction::Close: return true;
                case FurnaceMenuAction::None: return false;
            }
            return false;
        }

        static float Left(int width)
        {
            return (static_cast<float>(width) - Width) * 0.5f;
        }

        static float Top(int height)
        {
            const float fullHeight = HeaderHeight + RowHeight * Actions.size() + 16.0f;
            return std::max(14.0f, (static_cast<float>(height) - fullHeight) * 0.5f);
        }

        static FurnaceMenuAction Hit(int width, int height, float x, float y)
        {
            const float left = Left(width);
            const float rowTop = Top(height) + HeaderHeight;
            if (x < left || x >= left + Width || y < rowTop ||
                y >= rowTop + RowHeight * Actions.size())
                return FurnaceMenuAction::None;
            const int index = static_cast<int>((y - rowTop) / RowHeight);
            if (index < 0 || index >= static_cast<int>(Actions.size()))
                return FurnaceMenuAction::None;
            return Actions[static_cast<std::size_t>(index)];
        }

        static void Render(UIRenderer& ui, const HUDWorldState& hud,
            int width, int height, float mouseX, float mouseY,
            bool confirmDismantle = false)
        {
            const float left = Left(width);
            const float top = Top(height);
            const float fullHeight = HeaderHeight + RowHeight * Actions.size() + 16.0f;
            const UIColor bg{0.035f, 0.050f, 0.069f, 0.98f};
            const UIColor orange{0.94f, 0.53f, 0.17f, 1.0f};
            const UIColor normal{0.92f, 0.94f, 0.96f, 1.0f};
            const UIColor dim{0.45f, 0.49f, 0.53f, 1.0f};
            ui.DrawRectangle(0.0f, 0.0f, static_cast<float>(width),
                static_cast<float>(height), UIColor{0.0f, 0.0f, 0.0f, 0.46f});
            ui.DrawRectangle(left - 2.0f, top - 2.0f, Width + 4.0f,
                fullHeight + 4.0f, UIColor{0.18f, 0.23f, 0.28f, 1.0f});
            ui.DrawRectangle(left, top, Width, fullHeight, bg);
            ui.DrawRectangle(left, top, Width, 3.0f, orange);
            ui.DrawText("CLAY FURNACE", left + 18.0f, top + 13.0f, 1.30f, normal);
            ui.DrawText("R2 | RIGHT CLICK / ESC: CLOSE", left + 18.0f, top + 42.0f,
                0.80f, dim);
            ui.DrawText(hud.furnaceFuelLabel, left + 18.0f, top + 64.0f,
                0.85f, orange);
            ui.DrawText(hud.furnaceSelectedOre, left + 18.0f, top + 85.0f,
                0.83f, normal);
            for (std::size_t i = 0; i < Actions.size(); ++i)
            {
                const FurnaceMenuAction action = Actions[i];
                const bool enabled = Enabled(action, hud);
                const float y = top + HeaderHeight + i * RowHeight;
                const bool hovered = enabled && mouseX >= left &&
                    mouseX < left + Width && mouseY >= y &&
                    mouseY < y + RowHeight;
                ui.DrawRectangle(left + 9.0f, y + 2.0f, Width - 18.0f,
                    RowHeight - 4.0f, hovered ?
                    UIColor{0.23f, 0.27f, 0.31f, 1.0f} :
                    UIColor{0.08f, 0.10f, 0.12f, 1.0f});
                if (hovered)
                    ui.DrawRectangle(left + 9.0f, y + 2.0f, 3.0f,
                        RowHeight - 4.0f, orange);
                ui.DrawText(action == FurnaceMenuAction::Dismantle && confirmDismantle
                        ? "CONFIRM DISMANTLE - CLICK AGAIN" : Label(action),
                    left + 23.0f, y + 11.0f, 0.92f, enabled ? normal : dim);
            }
        }
    };
}

#ifdef INDUSTRIAL_FRONTIER_RESTORE_DRAWTEXT_MACRO
#pragma pop_macro("DrawText")
#undef INDUSTRIAL_FRONTIER_RESTORE_DRAWTEXT_MACRO
#endif
