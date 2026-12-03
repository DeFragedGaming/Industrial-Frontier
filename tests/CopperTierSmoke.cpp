#include "industrial_frontier/resources/PrimitiveItems.hpp"
#include "industrial_frontier/resources/PrimitiveTier.hpp"
#include "industrial_frontier/resources/PlayerInventory.hpp"
#include <cstdlib>
#include <iostream>
#include <string>
using namespace industrial_frontier;
void Require(bool ok, const char* label)
{
    if (!ok) { std::cerr << "Copper tier failed: " << label << '\n'; std::exit(1); }
}
int main()
{
    Require(PrimitiveRecipes.size() >= 23, "bronze and metalworking recipes");
    Require(FindPrimitiveItem("copper_axe")->maximumDurability == 160, "axe durability");
    Require(FindPrimitiveItem("copper_pickaxe")->maximumDurability == 230, "pickaxe durability");
    Require(FindPrimitiveItem("copper_shovel")->maximumDurability == 145, "shovel durability");
    Require(CanMineMineral("stone_pickaxe", "malachite"), "primitive copper oxide");
    Require(!CanMineMineral("stone_pickaxe", "chalcopyrite"), "stone tier cap");
    Require(CanMineMineral("copper_pickaxe", "chalcopyrite"), "copper sulfide mining");
    Require(CanMineMineral("copper_pickaxe", "chalcocite"), "chalcocite");
    Require(CanMineMineral("copper_pickaxe", "galena"), "galena");
    Require(CanMineMineral("copper_pickaxe", "sphalerite"), "sphalerite");
    Require(!CanMineMineral("copper_pickaxe", "hematite"), "iron ore restricted");
    Require(CanMineMineral("copper_pickaxe", "cassiterite"), "tin mining unlocked");
    Require(!CanMineMineral("copper_pickaxe", "quartz"), "hard stone restricted");
    Require(!CanMineMineral("copper_pickaxe", "uraninite"), "rare material restricted");
    Require(!CanMineMineral("copper_pickaxe", "enargite"), "arsenic-rich restricted");
    Require(!CanMineMineral("no_pickaxe", "malachite"), "equipped tool required");
    Require(IsUsableAxeId("copper_axe") && IsUsableShovelId("copper_shovel"),
        "copper tools categorized correctly");
    PlayerInventory inventory;
    std::string message;
    Require(inventory.AddItem("copper_ingot", 6), "ingots");
    Require(inventory.AddItem("stick", 6), "sticks");
    Require(inventory.Craft("copper_axe_recipe", message), "axe recipe");
    Require(inventory.Craft("copper_pickaxe_recipe", message), "pick recipe");
    Require(inventory.Craft("copper_shovel_recipe", message), "shovel recipe");
    Require(inventory.ItemCount("copper_ingot") == 0, "correct ingot consumption");
    Require(inventory.ItemCount("stick") == 0, "correct handle consumption");
    Require(inventory.HasUsableTool("copper_pickaxe"), "tools work");
    const auto data = inventory.Capture();
    Require(PlayerInventory::IsValidState(data), "save state valid");
    PlayerInventory restored;
    Require(restored.Restore(data) && restored.HasUsableTool("copper_axe"), "tool save roundtrip");
    Require(!inventory.Craft("copper_pickaxe_recipe", message), "no free crafting");
    PlayerInventory caster;
    Require(caster.AddItem("raw_stone", 12) &&
        caster.AddItem("clay_soil", 16) && caster.AddItem("stick", 2),
        "casting tray supplies");
    Require(caster.Craft("multi_ingot_mold_recipe", message), "casting tray recipe");
    Require(caster.ItemCount("multi_ingot_mold") == 1, "one casting tray");
    Require(PlayerInventory::IsValidState(caster.Capture()), "casting tray saves");
    std::cout << "Copper crafting, mining caps, casting tray and persistence passed\n";
}
