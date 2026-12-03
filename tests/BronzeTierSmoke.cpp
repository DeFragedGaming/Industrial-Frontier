#include "industrial_frontier/resources/BronzeMetallurgy.hpp"
#include "industrial_frontier/resources/FurnaceCastingStatus.hpp"
#include "industrial_frontier/ui/MachineContextMenu.hpp"
#include "industrial_frontier/resources/PrimitiveTier.hpp"
#include "industrial_frontier/resources/PrimitiveItems.hpp"
#include "industrial_frontier/ui/PrimitiveCraftingOverlay.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace industrial_frontier;

static void Require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

int main()
{
    try
    {
        Require(FindPrimitiveItem("bronze_ingot") != nullptr, "bronze ingot registered");
        Require(PrimitiveCraftingOverlay::CategoryOf(20) == 1 &&
            PrimitiveCraftingOverlay::CategoryOf(21) == 1 &&
            PrimitiveCraftingOverlay::CategoryOf(22) == 1,
            "bronze tool recipes appear under metalwork");
        Require(FindPrimitiveItem("bronze_pickaxe")->maximumDurability >
            FindPrimitiveItem("copper_pickaxe")->maximumDurability,
            "bronze pickaxe durability higher");
        Require(PickaxeTier("bronze_pickaxe") == MiningTier::Bronze,
            "bronze pickaxe category");
        Require(CanMineMineral("copper_pickaxe", "cassiterite"),
            "copper tier can unlock tin");
        Require(!CanMineMineral("copper_pickaxe", "hematite"),
            "copper cannot mine iron");
        Require(CanMineMineral("bronze_pickaxe", "hematite") &&
            CanMineMineral("bronze_pickaxe", "magnetite"),
            "bronze pickaxe unlocks iron ores");
        Require(!CanMineMineral("bronze_pickaxe", "uraninite"),
            "rare ores remain gated");
        Require(IsUsableAxeId("bronze_axe") &&
            IsUsableShovelId("bronze_shovel"), "bronze tools recognized");

        ClayFurnaceWorld tinFurnace;
        Require(tinFurnace.Place(10, 0, 10), "place tin furnace");
        const auto tinId = tinFurnace.Furnaces().front().id;
        Require(tinFurnace.AddCharge(tinId,0.16f,"First Cassiterite","tin",20.0f),
            "first small tin charge accepted");
        Require(tinFurnace.AddCharcoal(tinId), "tin charcoal");
        for (int i=0;i<85;++i) tinFurnace.Update(0.25f);
        Require(tinFurnace.Find(tinId)->chargeCopperKg == 0.0f,
            "first tin smelt complete");
        auto tinStatus = InspectFurnaceCasting(*tinFurnace.Find(tinId));
        Require(tinStatus.availableIngots == 0 && tinStatus.missingGrams == 90,
            "show missing grams for sub-250g tin batch");
        Require(tinStatus.reason.find("CASSITERITE") != std::string::npos,
            "tin casting guidance identifies correct ore");
        ClayFurnaceState copperResidue;
        copperResidue.metalId = "copper";
        copperResidue.readyCopperKg = 0.12f;
        Require(FurnaceMetalSwitchBlock(copperResidue, "tin").find("CLEAR SMALL") !=
            std::string::npos, "small uncastable copper must be cleared before tin");
        copperResidue.readyCopperKg = 0.50f;
        Require(FurnaceMetalSwitchBlock(copperResidue, "tin").find("POUR AND COLLECT") !=
            std::string::npos, "larger copper needs casting before tin");
        Require(FurnaceMetalSwitchBlock(copperResidue, "copper").empty(),
            "multiple charges of same metal are allowed");
        MachineContextState menu{};
        menu.kind = InteractionMachine::Furnace;
        menu.pourUnavailableReason = tinStatus.reason;
        Require(MachineContextMenu::UnavailableReason(MachineMenuAction::Pour, menu) ==
            tinStatus.reason,"furnace menu displays precise tin reason");
        Require(tinFurnace.InstallMold(tinId,1), "install tin mold");
        Require(tinFurnace.StartCasting(tinId) == 0,
            "cannot conjure an ingot from less than 250g tin");
        Require(tinFurnace.AddCharge(tinId,0.20f,"Second Cassiterite","tin",20.0f),
            "small tin smelts accumulate in reservoir");
        for (int i=0;i<85;++i) tinFurnace.Update(0.25f);
        tinStatus = InspectFurnaceCasting(*tinFurnace.Find(tinId));
        Require(tinStatus.availableIngots == 1 && tinStatus.reason.empty(),
            "tin becomes pourable after accumulating at least 250g");
        Require(tinFurnace.StartCasting(tinId) == 1,
            "tin can actually be poured into an ingot mold");
        for (int i=0;i<125;++i) tinFurnace.Update(0.25f);
        Require(tinFurnace.CollectCasting(tinId) == 1,
            "tin ingot can be collected after cooling");
        Require(PrimitiveIngotId(tinFurnace.Find(tinId)->metalId) ==
            std::string("tin_ingot"), "tin cast yields tin, not copper");

        ClayFurnaceWorld furnace;
        Require(furnace.Place(1, 0, 1), "place furnace");
        const auto id = furnace.Furnaces().front().id;
        PlayerInventory inventory;
        Require(inventory.AddItem("copper_ingot", 9), "add copper");
        Require(inventory.AddItem("tin_ingot", 1), "add tin");
        Require(inventory.AddItem("stick", 6), "add handles");
        const auto before = inventory.Capture();
        Require(BronzeChargeProblem(inventory, *furnace.Find(id)).empty(),
            "eligible alloy charge");
        std::string message;
        Require(LoadBronzeCharge(inventory, furnace, id, message),
            "bronze charge accepted");
        Require(inventory.ItemCount("copper_ingot") == 0 &&
            inventory.ItemCount("tin_ingot") == 0, "inputs consumed once");
        Require(furnace.Find(id)->metalId == "bronze" &&
            std::fabs(furnace.Find(id)->chargeCopperKg - 2.5f) < 0.0001f,
            "90:10 bronze produced at correct mass");
        Require(!LoadBronzeCharge(inventory, furnace, id, message),
            "cannot queue a second charge during smelt");
        Require(inventory.ItemCount("copper_ingot") == 0,
            "rejected charge never consumes inputs");
        for (int i = 0; i < 2; ++i)
            Require(furnace.AddCharcoal(id), "add charcoal");
        for (int i = 0; i < 370; ++i)
            furnace.Update(0.25f);
        Require(furnace.Find(id)->chargeCopperKg == 0.0f &&
            std::fabs(furnace.Find(id)->readyCopperKg - 2.5f) < 0.001f,
            "bronze ready after 90s and fuel");
        Require(furnace.InstallMold(id, 8), "8-ingot tray");
        Require(furnace.StartCasting(id) == 8, "first eight bronze ingots cast");
        ClayFurnaceWorld restored;
        Require(restored.Restore(furnace.Furnaces()), "bronze cast persistence");
        for (int i=0; i<121; ++i)
            restored.Update(0.25f);
        Require(restored.CollectCasting(id) == 8, "collect eight bronze ingots");
        Require(inventory.AddItem(PrimitiveIngotId(restored.Find(id)->metalId),8),
            "store bronze ingots");
        Require(restored.StartCasting(id) == 2, "cast remaining two");
        for (int i=0; i<121; ++i)
            restored.Update(0.25f);
        Require(restored.CollectCasting(id) == 2, "collect last bronze ingots");
        Require(inventory.AddItem("bronze_ingot",2), "store remainder");
        Require(inventory.ItemCount("bronze_ingot") == 10,
            "ten bronze ingots produced from 9+1 inputs");
        Require(inventory.Craft("bronze_pickaxe_recipe", message),
            "craft bronze pickaxe");
        Require(inventory.Craft("bronze_axe_recipe", message),
            "craft bronze axe");
        Require(inventory.Craft("bronze_shovel_recipe", message),
            "craft bronze shovel");
        Require(inventory.HasUsableTool("bronze_pickaxe"),
            "crafted tool usable");
        const auto savedInventory = inventory.Capture();
        PlayerInventory inventoryRestored;
        Require(inventoryRestored.Restore(savedInventory),
            "bronze inventory restore");
        Require(inventoryRestored.ItemCount("bronze_ingot") == 4 &&
            inventoryRestored.HasUsableTool("bronze_pickaxe"),
            "bronze inventory persistence");
        Require(before.items.size() > 0, "starting inventory has inputs");
        std::cout << "Bronze alloy charge, 90:10 ratio, casting, tools, progression and save roundtrip passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Bronze test failed: " << error.what() << '\n';
        return 1;
    }
}
