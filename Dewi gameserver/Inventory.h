#pragma once
#include "ue.h"
#include <unordered_set>



float GetMaxStackSize(UFortItemDefinition* Def)
{
	if (!Def->MaxStackSize.Curve.CurveTable)
		return Def->MaxStackSize.Value;
	EEvaluateCurveTableResult Result;
	float Ret;
	((UDataTableFunctionLibrary*)UDataTableFunctionLibrary::StaticClass()->DefaultObject)->EvaluateCurveTableRow(Def->MaxStackSize.Curve.CurveTable, Def->MaxStackSize.Curve.RowName, 0, &Result, &Ret, FString());
	return Ret;
}

bool IsResourceDef(UFortItemDefinition* Def)
{
	return Def && Def->IsA(UFortResourceItemDefinition::StaticClass());
}

std::unordered_set<AFortPlayerController*> PlayersWhoLeftSpawnIsland;

void MarkPlayerLeftSpawnIsland(AFortPlayerController* PC)
{
	if (PC)
		PlayersWhoLeftSpawnIsland.insert(PC);
}

bool HasPlayerLeftSpawnIsland(AFortPlayerController* PC)
{
	return PlayersWhoLeftSpawnIsland.find(PC) != PlayersWhoLeftSpawnIsland.end();
}

AFortGameStateAthena* GetGameStateSafe()
{
	UFortEngine* Engine = GetEngine();

	if (!Engine || !Engine->GameViewport)
		return nullptr;

	UWorld* World = Engine->GameViewport->World;

	if (!World)
		return nullptr;

	return (AFortGameStateAthena*)World->GameState;
}

bool IsOnSpawnIsland(AFortPlayerController* PC = nullptr)
{
	AFortGameStateAthena* GameState = GetGameStateSafe();

	if (!GameState || GameState->GamePhase >= EAthenaGamePhase::Aircraft)
		return false;

	if (PC && HasPlayerLeftSpawnIsland(PC))
		return false;

	return true;
}


void ModifyEntry(AFortPlayerControllerAthena* PC, FFortItemEntry& Entry)
{
	for (int32 i = 0; i < PC->WorldInventory->Inventory.ItemInstances.Num(); i++)
	{
		if (PC->WorldInventory->Inventory.ItemInstances[i]->ItemEntry.ItemGuid == Entry.ItemGuid)
		{
			PC->WorldInventory->Inventory.ItemInstances[i]->ItemEntry = Entry;
			break;
		}
	}
}

void UpdateInventory(AFortPlayerControllerAthena* PC, FFortItemEntry* Entry)
{
	PC->WorldInventory->bRequiresLocalUpdate = true;
	PC->WorldInventory->HandleInventoryLocalUpdate();

	if (Entry)
	{
		PC->WorldInventory->Inventory.MarkItemDirty(*Entry);
	}
	else
	{
		PC->WorldInventory->Inventory.MarkArrayDirty();
	}
}

void FreezeSpawnIslandMats()
{
	if (!bEnableLooting)
		return;

	AFortGameStateAthena* GameState = GetGameStateSafe();

	if (!GameState || GameState->GamePhase >= EAthenaGamePhase::Aircraft)
		return;

	for (int32 p = 0; p < GameState->PlayerArray.Num(); p++)
	{
		AFortPlayerStateAthena* PlayerState = (AFortPlayerStateAthena*)GameState->PlayerArray[p];
		AFortPlayerControllerAthena* PC = PlayerState ? (AFortPlayerControllerAthena*)PlayerState->Owner : nullptr;

		if (!PC || !PC->IsA(AFortPlayerControllerAthena::StaticClass()) || !PC->WorldInventory || !IsOnSpawnIsland(PC))
			continue;

		for (int32 i = 0; i < PC->WorldInventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			FFortItemEntry& Entry = PC->WorldInventory->Inventory.ReplicatedEntries[i];

			if (!IsResourceDef(Entry.ItemDefinition) || Entry.Count == 999)
				continue;

			Entry.Count = 999;
			ModifyEntry(PC, Entry);
			UpdateInventory(PC, &Entry);
		}
	}
}

EFortQuickBars GetQuickBars(UFortItemDefinition* ItemDefinition)
{
	if (!ItemDefinition->IsA(UFortWeaponMeleeItemDefinition::StaticClass()) && !ItemDefinition->IsA(UFortEditToolItemDefinition::StaticClass()) &&
		!ItemDefinition->IsA(UFortBuildingItemDefinition::StaticClass()) && !ItemDefinition->IsA(UFortAmmoItemDefinition::StaticClass()) && !ItemDefinition->IsA(UFortResourceItemDefinition::StaticClass()) && !ItemDefinition->IsA(UFortTrapItemDefinition::StaticClass()))
		return EFortQuickBars::Primary;

	return EFortQuickBars::Secondary;
}

void GiveItem(AFortPlayerControllerAthena* PC, UFortItemDefinition* Def, int Count = 1, int LoadedAmmo = 0, int Level = 0)
{
	UFortWorldItem* Item = (UFortWorldItem*)Def->CreateTemporaryItemInstanceBP(Count, Level);
	Item->SetOwningControllerForTemporaryItem(PC);
	Item->ItemEntry.LoadedAmmo = LoadedAmmo;

	PC->WorldInventory->Inventory.ReplicatedEntries.Add(Item->ItemEntry);
	PC->WorldInventory->Inventory.ItemInstances.Add(Item);

	UpdateInventory(PC, &Item->ItemEntry);
}

void GiveStartingMats(AFortPlayerControllerAthena* PC, int Count)
{
	static UFortItemDefinition* WoodDef = StaticLoadObject<UFortItemDefinition>("/Game/Items/ResourcePickups/WoodItemData.WoodItemData");
	static UFortItemDefinition* StoneDef = StaticLoadObject<UFortItemDefinition>("/Game/Items/ResourcePickups/StoneItemData.StoneItemData");
	static UFortItemDefinition* MetalDef = StaticLoadObject<UFortItemDefinition>("/Game/Items/ResourcePickups/MetalItemData.MetalItemData");

	GiveItem(PC, WoodDef, Count);
	GiveItem(PC, StoneDef, Count);
	GiveItem(PC, MetalDef, Count);
}

FName PickaxeTagName;

void Remove(AFortPlayerController* PC, FGuid Guid)
{
	for (int32 i = 0; i < PC->WorldInventory->Inventory.ReplicatedEntries.Num(); i++)
	{
		if (PC->WorldInventory->Inventory.ReplicatedEntries[i].ItemGuid == Guid)
		{
			if (IsOnSpawnIsland(PC) && IsResourceDef(PC->WorldInventory->Inventory.ReplicatedEntries[i].ItemDefinition))
				return;

			PC->WorldInventory->Inventory.ReplicatedEntries.RemoveSingle(i);
			break;
		}
	}

	for (int32 i = 0; i < PC->WorldInventory->Inventory.ItemInstances.Num(); i++)
	{
		if (!PC->WorldInventory->Inventory.ItemInstances[i])
			continue;
		if (PC->WorldInventory->Inventory.ItemInstances[i]->ItemEntry.ItemGuid == Guid)
		{
			PC->WorldInventory->Inventory.ItemInstances.RemoveSingle(i);
			break;
		}
	}

	UpdateInventory((AFortPlayerControllerAthena*)PC, nullptr);
}

void Remove(AFortPlayerController* PC, UFortItemDefinition* Def, int Count = 1)
{
	for (int32 i = 0; i < PC->WorldInventory->Inventory.ReplicatedEntries.Num(); i++)
	{
		if (PC->WorldInventory->Inventory.ReplicatedEntries[i].ItemDefinition == Def)
		{
			if (IsOnSpawnIsland(PC) && IsResourceDef(Def))
				return;

			PC->WorldInventory->Inventory.ReplicatedEntries[i].Count -= Count;
			if (PC->WorldInventory->Inventory.ReplicatedEntries[i].Count <= 0)
			{
				Remove(PC, PC->WorldInventory->Inventory.ReplicatedEntries[i].ItemGuid);
				break;
			}
			ModifyEntry((AFortPlayerControllerAthena*)PC, PC->WorldInventory->Inventory.ReplicatedEntries[i]);
			UpdateInventory((AFortPlayerControllerAthena*)PC, &PC->WorldInventory->Inventory.ReplicatedEntries[i]);
			break;
		}
	}
}

void Remove(AFortPlayerController* PC, FFortItemEntry* Entry, int Count = 1)
{
	for (int32 i = 0; i < PC->WorldInventory->Inventory.ReplicatedEntries.Num(); i++)
	{
		if (&PC->WorldInventory->Inventory.ReplicatedEntries[i] == Entry)
		{
			if (IsOnSpawnIsland(PC) && IsResourceDef(Entry->ItemDefinition))
				return;

			PC->WorldInventory->Inventory.ReplicatedEntries[i].Count -= Count;
			if (PC->WorldInventory->Inventory.ReplicatedEntries[i].Count <= 0)
			{
				Remove(PC, PC->WorldInventory->Inventory.ReplicatedEntries[i].ItemGuid);
				break;
			}
			ModifyEntry((AFortPlayerControllerAthena*)PC, PC->WorldInventory->Inventory.ReplicatedEntries[i]);
			UpdateInventory((AFortPlayerControllerAthena*)PC, &PC->WorldInventory->Inventory.ReplicatedEntries[i]);
			break;
		}
	}
}

void UpdateLoadedAmmo(AFortPlayerController* PC, AFortWeapon* Weapon)
{
	for (int32 i = 0; i < PC->WorldInventory->Inventory.ReplicatedEntries.Num(); i++)
	{
		if (PC->WorldInventory->Inventory.ReplicatedEntries[i].ItemGuid == Weapon->ItemEntryGuid)
		{
			PC->WorldInventory->Inventory.ReplicatedEntries[i].LoadedAmmo = Weapon->AmmoCount;
			ModifyEntry((AFortPlayerControllerAthena*)PC, PC->WorldInventory->Inventory.ReplicatedEntries[i]);
			UpdateInventory((AFortPlayerControllerAthena*)PC, &PC->WorldInventory->Inventory.ReplicatedEntries[i]);
			break;
		}
	}
}

void UpdateLoadedAmmo(AFortPlayerController* PC, AFortWeapon* Weapon, int AmountToAdd)
{
	for (int32 i = 0; i < PC->WorldInventory->Inventory.ReplicatedEntries.Num(); i++)
	{
		if (PC->WorldInventory->Inventory.ReplicatedEntries[i].ItemGuid == Weapon->ItemEntryGuid)
		{
			PC->WorldInventory->Inventory.ReplicatedEntries[i].LoadedAmmo += AmountToAdd;
			ModifyEntry((AFortPlayerControllerAthena*)PC, PC->WorldInventory->Inventory.ReplicatedEntries[i]);
			UpdateInventory((AFortPlayerControllerAthena*)PC, &PC->WorldInventory->Inventory.ReplicatedEntries[i]);
			break;
		}
	}
}

FFortItemEntry* FindEntry(AFortPlayerController* PC, UFortItemDefinition* Def)
{
	for (int32 i = 0; i < PC->WorldInventory->Inventory.ReplicatedEntries.Num(); i++)
	{
		if (PC->WorldInventory->Inventory.ReplicatedEntries[i].ItemDefinition == Def)
			return &PC->WorldInventory->Inventory.ReplicatedEntries[i];
	}
	return nullptr;
}

FFortItemEntry* FindEntry(AFortPlayerController* PC, FGuid& Guid)
{
	for (int32 i = 0; i < PC->WorldInventory->Inventory.ReplicatedEntries.Num(); i++)
	{
		if (PC->WorldInventory->Inventory.ReplicatedEntries[i].ItemGuid == Guid)
			return &PC->WorldInventory->Inventory.ReplicatedEntries[i];
	}
	return nullptr;
}

template<typename T>
FFortItemEntry* FindEntry(AFortPlayerController* PC)
{
	for (int32 i = 0; i < PC->WorldInventory->Inventory.ReplicatedEntries.Num(); i++)
	{
		if (PC->WorldInventory->Inventory.ReplicatedEntries[i].ItemDefinition->IsA(T::StaticClass()))
			return &PC->WorldInventory->Inventory.ReplicatedEntries[i];
	}
	return nullptr;
}

