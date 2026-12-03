#pragma once

#ifdef DrawText
#pragma push_macro("DrawText")
#undef DrawText
#define INDUSTRIAL_FRONTIER_RESTORE_MACHINE_DRAWTEXT
#endif

#include "industrial_frontier/ui/MachineContextState.hpp"
#include "industrial_frontier/ui/UIRenderer.hpp"

#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace industrial_frontier
{
    enum class MachineMenuAction
    {
        None,
        Load,
        Fuel,
        Alloy,
        Pour,
        Collect,
        Cycle,
        Clear,
        Crank,
        Interact,
        Dismantle,
        Close
    };

    struct MachineContextMenu
    {
        static constexpr float Width = 432.0f;
        static constexpr float RowHeight = 40.0f;
        static constexpr float HeaderHeight = 126.0f;
        static constexpr float FooterHeight = 100.0f;

        static constexpr std::array<MachineMenuAction, 9> FurnaceActions{
            MachineMenuAction::Load, MachineMenuAction::Fuel,
            MachineMenuAction::Pour, MachineMenuAction::Collect,
            MachineMenuAction::Cycle, MachineMenuAction::Clear,
            MachineMenuAction::Alloy, MachineMenuAction::Dismantle, MachineMenuAction::Close
        };
        static constexpr std::array<MachineMenuAction, 6> CrusherActions{
            MachineMenuAction::Load, MachineMenuAction::Cycle,
            MachineMenuAction::Crank, MachineMenuAction::Collect,
            MachineMenuAction::Dismantle, MachineMenuAction::Close
        };
        static constexpr std::array<MachineMenuAction, 6> MillActions{
            MachineMenuAction::Load, MachineMenuAction::Cycle,
            MachineMenuAction::Crank, MachineMenuAction::Collect,
            MachineMenuAction::Dismantle, MachineMenuAction::Close
        };
        static constexpr std::array<MachineMenuAction, 5> SluiceActions{
            MachineMenuAction::Load, MachineMenuAction::Cycle,
            MachineMenuAction::Collect, MachineMenuAction::Dismantle,
            MachineMenuAction::Close
        };
        static constexpr std::array<MachineMenuAction, 4> CampfireActions{
            MachineMenuAction::Interact, MachineMenuAction::Collect,
            MachineMenuAction::Dismantle, MachineMenuAction::Close
        };

        static std::size_t Count(InteractionMachine machine)
        {
            switch (machine)
            {
                case InteractionMachine::Furnace: return FurnaceActions.size();
                case InteractionMachine::Crusher: return CrusherActions.size();
                case InteractionMachine::Mill: return MillActions.size();
                case InteractionMachine::Sluice: return SluiceActions.size();
                case InteractionMachine::Campfire: return CampfireActions.size();
                case InteractionMachine::None: return 0;
            }
            return 0;
        }

        static MachineMenuAction At(InteractionMachine machine, std::size_t i)
        {
            if (i >= Count(machine)) return MachineMenuAction::None;
            switch (machine)
            {
                case InteractionMachine::Furnace: return FurnaceActions[i];
                case InteractionMachine::Crusher: return CrusherActions[i];
                case InteractionMachine::Mill: return MillActions[i];
                case InteractionMachine::Sluice: return SluiceActions[i];
                case InteractionMachine::Campfire: return CampfireActions[i];
                case InteractionMachine::None: return MachineMenuAction::None;
            }
            return MachineMenuAction::None;
        }

        static const char* Label(InteractionMachine machine, MachineMenuAction action)
        {
            switch (action)
            {
                case MachineMenuAction::Load: return "LOAD SELECTED ORE";
                case MachineMenuAction::Fuel: return "ADD CHARCOAL (+45 SEC)";
                case MachineMenuAction::Alloy: return "ALLOY BRONZE (9 COPPER + 1 TIN)";
                case MachineMenuAction::Pour: return "POUR METAL INTO MOLD";
                case MachineMenuAction::Collect:
                    return machine == InteractionMachine::Furnace ? "COLLECT INGOTS / RECOVER MOLD" :
                        machine == InteractionMachine::Campfire ? "COVER / COLLECT / UNCOVER" :
                        "COLLECT PROCESSED ORE";
                case MachineMenuAction::Cycle: return "SELECT NEXT ORE BATCH";
                case MachineMenuAction::Clear: return "CLEAR METAL RESIDUE";
                case MachineMenuAction::Crank: return "TURN CRANK ONCE";
                case MachineMenuAction::Interact: return "LIGHT FIRE / ADD WOOD";
                case MachineMenuAction::Dismantle: return "DISMANTLE / RECOVER MACHINE";
                case MachineMenuAction::Close: return "CLOSE";
                case MachineMenuAction::None: return "";
            }
            return "";
        }

        static bool Enabled(MachineMenuAction action, const MachineContextState& state)
        {
            if (state.kind == InteractionMachine::None)
                return false;
            switch (action)
            {
                case MachineMenuAction::Load: return state.canLoad;
                case MachineMenuAction::Fuel: return state.canFuel;
                case MachineMenuAction::Alloy: return state.canAlloy;
                case MachineMenuAction::Pour: return state.canPour;
                case MachineMenuAction::Collect: return state.canCollect;
                case MachineMenuAction::Cycle: return state.canCycle;
                case MachineMenuAction::Clear: return state.canClear;
                case MachineMenuAction::Crank: return state.canCrank;
                case MachineMenuAction::Interact: return state.canInteract;
                case MachineMenuAction::Dismantle: return state.canDismantle;
                case MachineMenuAction::Close: return true;
                case MachineMenuAction::None: return false;
            }
            return false;
        }

        static std::string UnavailableReason(MachineMenuAction action,
            const MachineContextState& state)
        {
            switch (action)
            {
                case MachineMenuAction::Load:
                    return state.loadUnavailableReason.empty() ?
                        "NO VALID ORE, OR MACHINE ALREADY LOADED" :
                        state.loadUnavailableReason;
                case MachineMenuAction::Fuel:
                    return "NEED CHARCOAL, OR FUEL CHAMBER IS FULL";
                case MachineMenuAction::Alloy:
                    return "NEED 9 COPPER + 1 TIN INGOT; EMPTY OTHER METAL FIRST";
                case MachineMenuAction::Pour:
                    return state.pourUnavailableReason.empty() ?
                        "METAL NOT READY, OR CAST IS ALREADY IN MOLD" :
                        state.pourUnavailableReason;
                case MachineMenuAction::Collect:
                    return state.kind == InteractionMachine::Campfire ?
                        "FIRE NOT READY; LIGHT OR COVER IT FIRST" :
                        "NOTHING READY TO COLLECT YET";
                case MachineMenuAction::Cycle:
                    return "NEED TWO OR MORE ELIGIBLE ORE BATCHES";
                case MachineMenuAction::Clear:
                    return "NO COLD METAL RESIDUE TO CLEAR";
                case MachineMenuAction::Crank:
                    return "LOAD THE CORRECT ORE BEFORE CRANKING";
                case MachineMenuAction::Interact:
                    return "NEED WOOD/STARTER, OR FIRE IS COVERED";
                case MachineMenuAction::Dismantle:
                    return "EMPTY AND COOL THIS MACHINE FIRST";
                case MachineMenuAction::Close:
                case MachineMenuAction::None:
                    return "";
            }
            return "";
        }

        struct Layout
        {
            float left = 0.0f;
            float top = 0.0f;
            float width = Width;
            float header = HeaderHeight;
            float row = RowHeight;
            float footer = FooterHeight;
            float height = 0.0f;
            float textScale = 1.0f;
        };

        static Layout Geometry(int width, int height, InteractionMachine kind)
        {
            Layout result{};
            result.width = std::max(160.0f,
                std::min(Width, static_cast<float>(width) - 16.0f));
            const float baseHeight = HeaderHeight +
                RowHeight * static_cast<float>(Count(kind)) + FooterHeight;
            const float availableHeight = std::max(120.0f,
                static_cast<float>(height) - 16.0f);
            const float vertical = std::min(1.0f, availableHeight / baseHeight);
            result.header = HeaderHeight * vertical;
            result.row = RowHeight * vertical;
            result.footer = FooterHeight * vertical;
            result.height = baseHeight * vertical;
            result.textScale = std::min(vertical,
                std::min(1.0f, result.width / Width));
            result.left = std::max(8.0f,
                (static_cast<float>(width) - result.width) * 0.5f);
            result.top = std::max(8.0f,
                (static_cast<float>(height) - result.height) * 0.5f);
            return result;
        }

        static float Left(int width)
        {
            return Geometry(width, 720, InteractionMachine::Furnace).left;
        }

        static float FullHeight(InteractionMachine kind)
        {
            return HeaderHeight + RowHeight * Count(kind) + FooterHeight;
        }

        static float Top(int height, InteractionMachine kind)
        {
            return Geometry(1280, height, kind).top;
        }

        static MachineMenuAction Hit(int width, int height,
            InteractionMachine machine, float x, float y)
        {
            const Layout layout = Geometry(width, height, machine);
            const float rowTop = layout.top + layout.header;
            if (x < layout.left + 8.0f ||
                x >= layout.left + layout.width - 8.0f ||
                y < rowTop ||
                y >= rowTop + layout.row * static_cast<float>(Count(machine)))
                return MachineMenuAction::None;
            const std::size_t index = static_cast<std::size_t>((y - rowTop) / layout.row);
            return At(machine, index);
        }

        static bool Contains(int width, int height, InteractionMachine kind,
            float x, float y)
        {
            const Layout layout = Geometry(width, height, kind);
            return x >= layout.left && x < layout.left + layout.width &&
                y >= layout.top && y < layout.top + layout.height;
        }

        static std::vector<std::string> WrapText(UIRenderer& ui,
            std::string_view text, float scale, float availableWidth)
        {
            std::vector<std::string> result;
            std::string current;
            const std::string value(text);
            std::size_t start = 0;
            while (start < value.size())
            {
                const std::size_t end = value.find(' ', start);
                const std::string word = value.substr(start,
                    end == std::string::npos ? std::string::npos : end - start);
                const std::string trial = current.empty() ? word : current + " " + word;
                if (!current.empty() && ui.MeasureText(trial,scale) > availableWidth)
                {
                    result.push_back(current);
                    current = word;
                }
                else
                    current = trial;
                if (end == std::string::npos)
                    break;
                start = end + 1;
            }
            if (!current.empty())
                result.push_back(current);
            return result;
        }

        static void Render(UIRenderer& ui, const MachineContextState& state,
            int width, int height, float mouseX, float mouseY,
            std::string_view feedback = {}, bool confirmDismantle = false)
        {
            const Layout layout = Geometry(width,height,state.kind);
            const float left = layout.left;
            const float top = layout.top;
            const float scale = layout.textScale;
            const UIColor background{0.035f,0.051f,0.066f,0.99f};
            const UIColor accent{0.94f,0.54f,0.18f,1.0f};
            const UIColor text{0.98f,0.98f,0.99f,1.0f};
            const UIColor faded{0.73f,0.78f,0.81f,1.0f};
            ui.DrawRectangle(0.0f,0.0f,static_cast<float>(width),
                static_cast<float>(height),UIColor{0.0f,0.0f,0.0f,0.62f});
            ui.DrawRectangle(left-2.0f,top-2.0f,layout.width+4.0f,
                layout.height+4.0f,UIColor{0.32f,0.37f,0.40f,1.0f});
            ui.DrawRectangle(left,top,layout.width,layout.height,background);
            ui.DrawRectangle(left,top,layout.width,3.0f,accent);
            ui.DrawText(state.title,left+16.0f*scale,top+12.0f*scale,
                1.26f*scale,text);
            ui.DrawText("RIGHT CLICK / ESC TO CLOSE",
                left+16.0f*scale,top+39.0f*scale,0.90f*scale,faded);
            ui.DrawText(state.status,left+16.0f*scale,top+68.0f*scale,
                1.01f*scale,text);
            const auto detailLines = WrapText(ui,state.detail,0.86f*scale,
                layout.width-32.0f*scale);
            if (!detailLines.empty())
                ui.DrawText(detailLines.front(),left+16.0f*scale,
                    top+96.0f*scale,0.86f*scale,faded);
            ui.DrawRectangle(left+10.0f,top+layout.header-8.0f*scale,
                layout.width-20.0f,1.0f,UIColor{0.29f,0.34f,0.37f,1.0f});
            for (std::size_t i = 0; i < Count(state.kind); ++i)
            {
                const MachineMenuAction action = At(state.kind,i);
                const bool enabled = Enabled(action,state);
                const float y = top + layout.header +
                    static_cast<float>(i) * layout.row;
                const bool hovered = mouseX >= left + 8.0f &&
                    mouseX < left + layout.width - 8.0f &&
                    mouseY >= y && mouseY < y + layout.row;
                ui.DrawRectangle(left+8.0f,y+2.0f,layout.width-16.0f,
                    layout.row-4.0f,
                    hovered ? UIColor{0.23f,0.29f,0.35f,1.0f} :
                              UIColor{0.09f,0.13f,0.16f,1.0f});
                if (hovered)
                    ui.DrawRectangle(left+8.0f,y+2.0f,4.0f,
                        layout.row-4.0f,accent);
                const std::string label = action == MachineMenuAction::Dismantle &&
                    confirmDismantle ? "CLICK AGAIN TO CONFIRM DISMANTLE" :
                    action == MachineMenuAction::Pour &&
                    state.kind == InteractionMachine::Furnace &&
                    !state.furnaceMetal.empty() ?
                        "POUR " + state.furnaceMetal + " INTO MOLD" :
                        Label(state.kind,action);
                ui.DrawText(label,left+23.0f*scale,
                    y+11.0f*scale,0.94f*scale,enabled ? text : faded);
            }
            const float footerY = top + layout.header +
                layout.row * static_cast<float>(Count(state.kind));
            const bool unavailable = !feedback.empty() &&
                feedback != "CLICK DISMANTLE AGAIN TO CONFIRM";
            const std::string_view message = !feedback.empty() ? feedback :
                !state.notice.empty() ? std::string_view(state.notice) :
                std::string_view("Select an action, or press ESC to close.");
            ui.DrawRectangle(left+8.0f,footerY+5.0f,layout.width-16.0f,
                layout.footer-13.0f,
                unavailable ? UIColor{0.18f,0.075f,0.075f,1.0f} :
                    UIColor{0.085f,0.13f,0.16f,1.0f});
            ui.DrawRectangle(left+8.0f,footerY+5.0f,4.0f,
                layout.footer-13.0f,
                unavailable ? UIColor{0.98f,0.48f,0.37f,1.0f} : accent);
            ui.DrawText(unavailable ? "ACTION UNAVAILABLE" : "MACHINE MESSAGE",
                left+20.0f*scale,footerY+14.0f*scale,
                0.87f*scale,UIColor{0.99f,0.92f,0.77f,1.0f});
            const float messageScale = 0.98f*scale;
            const auto lines = WrapText(ui,message,messageScale,
                layout.width-46.0f*scale);
            const float lineSpacing = 21.0f*scale;
            for (std::size_t i = 0; i < std::min<std::size_t>(lines.size(),3); ++i)
                ui.DrawText(lines[i],left+20.0f*scale,
                    footerY+40.0f*scale+static_cast<float>(i)*lineSpacing,
                    messageScale,text);
        }
    };
}

#ifdef INDUSTRIAL_FRONTIER_RESTORE_MACHINE_DRAWTEXT
#pragma pop_macro("DrawText")
#undef INDUSTRIAL_FRONTIER_RESTORE_MACHINE_DRAWTEXT
#endif
