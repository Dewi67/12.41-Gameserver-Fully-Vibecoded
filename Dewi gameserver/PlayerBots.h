#pragma once
#include "ue.h"
#include "BotNames.h"
#include <vector>
#include <string>
#include <cfloat>
#include <cmath>
#include <ctime>

// Player-like bots ported from Spectra 10.40 and adapted to Dewi 12.41.

namespace PlayerBots {

static bool IsZeroVec(const FVector& V)
{
	return V.X == 0.f && V.Y == 0.f && V.Z == 0.f;
}

static bool IsPawnDead(APawn* P)
{
	return !P || ((AFortPawn*)P)->IsDead();
}

enum class EBotHealingType
{
	Health,
	Shield,
	Both,
	MAX
};

enum class EBotStrafeType
{
	StrafeLeft,
	StrafeRight
};

enum class EBotWarmupChoice
{
	Emote,
	ApproachPlayersAndEmote,
	LookAtRandomPlayers,
	PickaxeOtherPlayers,
	FightOtherPlayers,
	MAX
};

enum class EBotState
{
	Warmup,
	PreBus,
	Bus,
	Skydiving,
	Gliding,
	Landed,
	Looting,
	MovingToSafeZone,
	Combat,
	Healing,
	MAX
};

enum class ELootableType
{
	None = -1,
	Chest = 0,
	Pickup = 1
};

// Cosmetics and world lists collected once from GObjects / level actors.
	static std::vector<std::string> InitialBotDisplayNames;
static std::vector<UAthenaCharacterItemDefinition*> Characters;
static std::vector<UAthenaPickaxeItemDefinition*> Pickaxes;
static std::vector<UAthenaBackpackItemDefinition*> Backpacks;
static std::vector<UAthenaGliderItemDefinition*> Gliders;
static std::vector<UAthenaSkyDiveContrailItemDefinition*> Contrails;
static std::vector<UAthenaDanceItemDefinition*> Dances;

struct SpawnWeaponEntry
{
	UFortWeaponRangedItemDefinition* Def;
	int LoadedAmmo;
};
static std::vector<SpawnWeaponEntry> SpawnWeapons;

struct CachedChestInfo
{
	ABuildingContainer* Actor;
	FVector Location;
};
struct CachedPickupInfo
{
	AFortPickup* Actor;
	FVector Location;
};
static std::vector<CachedChestInfo> CachedChests;
static std::vector<CachedPickupInfo> CachedPickups;
static float LastLootCacheRefresh = 0.f;
static bool bLootCacheReady = false;

static inline float DistSqVec(const FVector& A, const FVector& B)
{
	float DX = A.X - B.X;
	float DY = A.Y - B.Y;
	float DZ = A.Z - B.Z;
	return DX * DX + DY * DY + DZ * DZ;
}

static std::vector<AActor*> PlayerStarts;
static std::vector<AActor*> BuildingFoundations;
static bool bListsCollected = false;

static UFortWeaponMeleeItemDefinition* PickDef = nullptr;
static UFortBuildingItemDefinition* Floor = nullptr;
static UFortBuildingItemDefinition* Roof = nullptr;
static UFortBuildingItemDefinition* Stair = nullptr;
static UFortBuildingItemDefinition* Wall = nullptr;
static UFortEditToolItemDefinition* EditTool = nullptr;

static const int TargetTotalPlayers = 100;
static const float BotSpawnInterval = 0.04f;
static const float EngageRange = 10000.f;
static const float DisengageRange = 14000.f;
static int NextBotTeam = 50;
static float NextSpawnTime = 0.f;
static int SpawnedBots = 0;

struct PlayerBot;
static std::vector<PlayerBot*> PlayerBotArray{};

struct PlayerBot
{
public:
	EBotWarmupChoice WarmupChoice = EBotWarmupChoice::MAX;
	EBotHealingType CurrentHealingType = EBotHealingType::MAX;
	bool bPauseTicking = false;
	uint64_t tick_counter = 0;
	AFortPlayerPawnAthena* Pawn = nullptr;
	AFortAthenaAIBotController* PC = nullptr;
	AFortPlayerStateAthena* PlayerState = nullptr;
	EBotState BotState = EBotState::Warmup;
	FVector LastUpdatedBotLocation = FVector();
	bool bIsCurrentlyStrafing = false;
	EBotStrafeType StrafeType = EBotStrafeType::StrafeLeft;
	float StrafeEndTime = 0.f;
	bool bPotentiallyUnderAttack = false;
	APawn* NearestPlayerPawn = nullptr;
	AFortPickup* NearestPickup = nullptr;
	ABuildingContainer* NearestChest = nullptr;
	FVector ClosestLootableLoc = FVector();
	ELootableType ClosestLootableType = ELootableType::None;
	APawn* CurrentlyFocusedPawn = nullptr;
	bool bHasCompletedCurrentAction = false;
	bool bNeedsRescan = true;
	FVector TargetDropZone = FVector();
	float ClosestDistToDropZone = FLT_MAX;
	float GlideStartTime = 0.f;
	bool bHasThankedBusDriver = false;
	bool bHasJumpedFromBus = false;
	bool bInBusAircraft = false;
	float TimeToNextAction = 0.f;
	float HealingStartTime = 0.f;
	float LootTargetStartTime = 0.f;
	AActor* TargetLootable = nullptr;
	float LastLootTargetDistance = 0.f;
	float ZoneTargetStartTime = 0.f;
	float LastZoneTargetDistance = 0.f;
	float NearestPlayerDist = FLT_MAX;
	float NextRoamTime = 0.f;
	float RoamStartTime = 0.f;
	float LastRoamDistance = 0.f;
	FVector RoamTarget = FVector();
	bool bSpawnWeaponGiven = false;
	bool bIsStressed = false;
	bool bIsInSafeZone = true;
	int DropIndex = -1;
	float NextBuildTime = 0.f;
	int BuildPlanStep = 0;
	int BuildAnchorCellX = 0;
	int BuildAnchorCellY = 0;
	int BuildAnchorDirX = 1;
	int BuildAnchorDirY = 0;
	float BuildAnchorZ = 0.f;
	UFortItemDefinition* ReloadDef = nullptr;
	FGuid ReloadGuid{};
	float ReloadEndTime = 0.f;
	float NextCombatHealTime = 0.f;
	float NextShotTime = 0.f;
	bool bCombatHealing = false;
	float CombatTargetLostTime = 0.f;
	FVector LastSeenTargetLoc = FVector();
	FVector LastStuckCheckLoc = FVector();
	float LastStuckCheckTime = 0.f;

	PlayerBot(AFortPlayerPawnAthena* InPawn, AFortAthenaAIBotController* InPC, AFortPlayerStateAthena* InPlayerState)
	{
		Pawn = InPawn;
		PC = InPC;
		PlayerState = InPlayerState;
		PlayerBotArray.push_back(this);
	}

	void GiveItem(UFortItemDefinition* Def, int Count = 1, int LoadedAmmo = 0)
	{
		if (!Def || !PC || !PC->Inventory)
			return;

		UFortWorldItem* Item = (UFortWorldItem*)Def->CreateTemporaryItemInstanceBP(Count, 0);
		if (!Item)
			return;

		Item->OwnerInventory = PC->Inventory;
		if (LoadedAmmo != 0)
			Item->ItemEntry.LoadedAmmo = LoadedAmmo;
		else if (Def->IsA(UFortWeaponRangedItemDefinition::StaticClass()))
			Item->ItemEntry.LoadedAmmo = GetAmmoForDef((UFortWeaponItemDefinition*)Def);

		PC->Inventory->Inventory.ReplicatedEntries.Add(Item->ItemEntry);
		PC->Inventory->Inventory.ItemInstances.Add(Item);
		PC->Inventory->Inventory.MarkItemDirty(Item->ItemEntry);
		PC->Inventory->HandleInventoryLocalUpdate();
	}

	void Emote()
	{
		if (!Pawn || !PlayerState)
			return;

		int DanceCount = Pawn->CosmeticLoadout.Dances.Num();
		if (DanceCount <= 0)
			return;

		int DanceIndex = GetMath()->RandomIntegerInRange(0, DanceCount - 1);
		UAthenaDanceItemDefinition* EmoteDef = Pawn->CosmeticLoadout.Dances[DanceIndex];
		if (!EmoteDef)
			return;

		// Use the native AI bot emote path. Manual ability activation crashed the 12.41 client.
		UKismetSystemLibrary* Kismet = (UKismetSystemLibrary*)UKismetSystemLibrary::StaticClass()->DefaultObject;
		if (!Kismet)
			return;

		FPrimaryAssetId EmoteAssetId = Kismet->GetPrimaryAssetIdFromObject(EmoteDef);
		if (EmoteAssetId.PrimaryAssetType.Name.ComparisonIndex == 0 || EmoteAssetId.PrimaryAssetName.ComparisonIndex == 0)
		{
			static bool bLoggedBadEmoteId = false;
			if (!bLoggedBadEmoteId)
			{
				bLoggedBadEmoteId = true;
				Log("PlayerBots: Emote asset id invalid, emote skipped");
			}
			return;
		}

		PC->PlayEmote(EmoteAssetId);
	}

	void LaunchIntoAir()
	{
		if (!Pawn)
			return;

		FVector BotLoc = LastUpdatedBotLocation;
		BotLoc.Z += 15000.f;
		FRotator Rot{};
		Pawn->K2_TeleportTo(BotLoc, Rot);
		Pawn->BeginSkydiving(false);
	}

	FFortItemEntry* GetEntry(UFortItemDefinition* Def)
	{
		if (!Def || !PC || !PC->Inventory)
			return nullptr;

		for (int i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			if (PC->Inventory->Inventory.ReplicatedEntries[i].ItemDefinition == Def)
				return &PC->Inventory->Inventory.ReplicatedEntries[i];
		}
		return nullptr;
	}

	void EquipPickaxe()
	{
		if (!Pawn || !PC || !PC->Inventory)
			return;

		for (int i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			FFortItemEntry& Entry = PC->Inventory->Inventory.ReplicatedEntries[i];
			if (Entry.ItemDefinition && Entry.ItemDefinition->IsA(UFortWeaponMeleeItemDefinition::StaticClass()))
			{
				Pawn->EquipWeaponDefinition((UFortWeaponItemDefinition*)Entry.ItemDefinition, Entry.ItemGuid);
				break;
			}
		}
	}

	ABuildingContainer* GetNearestChest(float MaxRange = 7000.f)
	{
		if (!Pawn)
			return nullptr;

		FVector MyLoc = LastUpdatedBotLocation;
		if (IsZeroVec(MyLoc))
			MyLoc = Pawn->K2_GetActorLocation();

		ABuildingContainer* Best = nullptr;
		float BestDistSq = MaxRange * MaxRange;

		for (size_t i = 0; i < CachedChests.size(); i++)
		{
			ABuildingContainer* Chest = CachedChests[i].Actor;
			if (!Chest || Chest->IsActorBeingDestroyed() || Chest->bHidden || Chest->bAlreadySearched)
				continue;

			float DistSq = DistSqVec(MyLoc, CachedChests[i].Location);
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				Best = Chest;
			}
		}

		return Best;
	}

	APawn* GetNearestPawn()
	{
		if (!Pawn || !PlayerState)
			return nullptr;

		AFortGameModeAthena* GameMode = GetGameMode();
		if (!GameMode)
			return nullptr;

		FVector MyLoc = LastUpdatedBotLocation;
		if (IsZeroVec(MyLoc))
			MyLoc = Pawn->K2_GetActorLocation();

		uint8 MyTeam = *(uint8*)(__int64(PlayerState) + 0xE60);
		APawn* NearestPlayer = nullptr;
		float NearestDistanceSq = FLT_MAX;

		for (int i = 0; i < GameMode->AlivePlayers.Num(); i++)
		{
			AFortPlayerControllerAthena* OtherPC = GameMode->AlivePlayers[i];
			if (!OtherPC || !OtherPC->Pawn)
				continue;

			AFortPlayerStateAthena* PS = (AFortPlayerStateAthena*)OtherPC->PlayerState;
			if (!PS)
				continue;

			if (*(uint8*)(__int64(PS) + 0xE60) == MyTeam)
				continue;

			if (PS->bInAircraft)
				continue;

			if (IsPawnDead(OtherPC->Pawn))
				continue;

			if (OtherPC->Pawn == Pawn)
				continue;

			FVector OtherLoc = OtherPC->Pawn->K2_GetActorLocation();
			float DistSq = DistSqVec(MyLoc, OtherLoc);
			if (DistSq < NearestDistanceSq)
			{
				NearestDistanceSq = DistSq;
				NearestPlayer = OtherPC->Pawn;
			}
		}

		for (int i = 0; i < GameMode->AliveBots.Num(); i++)
		{
			AFortAthenaAIBotController* OtherPC = GameMode->AliveBots[i];
			if (!OtherPC || !OtherPC->Pawn || OtherPC->Pawn == Pawn)
				continue;

			AFortPlayerStateAthena* PS = (AFortPlayerStateAthena*)OtherPC->PlayerState;
			if (!PS)
				continue;

			if (*(uint8*)(__int64(PS) + 0xE60) == MyTeam)
				continue;

			if (PS->bInAircraft || IsPawnDead(OtherPC->Pawn))
				continue;

			FVector OtherLoc = OtherPC->Pawn->K2_GetActorLocation();
			float DistSq = DistSqVec(MyLoc, OtherLoc);
			if (DistSq < NearestDistanceSq)
			{
				NearestDistanceSq = DistSq;
				NearestPlayer = OtherPC->Pawn;
			}
		}

		NearestPlayerDist = NearestPlayer ? sqrtf(NearestDistanceSq) : FLT_MAX;
		return NearestPlayer;
	}

	APawn* GetRandomPawn()
	{
		AFortGameModeAthena* GameMode = GetGameMode();
		if (!GameMode)
			return nullptr;

		std::vector<APawn*> Candidates;
		for (int i = 0; i < GameMode->AlivePlayers.Num(); i++)
		{
			if (GameMode->AlivePlayers[i] && GameMode->AlivePlayers[i]->Pawn && GameMode->AlivePlayers[i]->Pawn != Pawn)
			{
				if (!IsPawnDead(GameMode->AlivePlayers[i]->Pawn))
					Candidates.push_back(GameMode->AlivePlayers[i]->Pawn);
			}
		}
		for (int i = 0; i < GameMode->AliveBots.Num(); i++)
		{
			if (GameMode->AliveBots[i] && GameMode->AliveBots[i]->Pawn && GameMode->AliveBots[i]->Pawn != Pawn)
			{
				if (!IsPawnDead(GameMode->AliveBots[i]->Pawn))
					Candidates.push_back(GameMode->AliveBots[i]->Pawn);
			}
		}

		if (Candidates.empty())
			return nullptr;

		int Index = GetMath()->RandomIntegerInRange(0, (int)Candidates.size() - 1);
		return Candidates[Index];
	}

	void ForceStrafe(bool bOverride)
	{
		if (!Pawn)
			return;

		if (!bIsCurrentlyStrafing && bOverride)
		{
			bIsCurrentlyStrafing = true;
			StrafeType = GetMath()->RandomBool() ? EBotStrafeType::StrafeLeft : EBotStrafeType::StrafeRight;
			StrafeEndTime = GetStatics()->GetTimeSeconds(GetWorld()) + GetMath()->RandomFloatInRange(2.f, 5.f);
		}
		else if (bIsCurrentlyStrafing)
		{
			if (GetStatics()->GetTimeSeconds(GetWorld()) < StrafeEndTime)
			{
				FVector Right = Pawn->GetActorRightVector();
				if (StrafeType == EBotStrafeType::StrafeLeft)
				{
					FVector Left = GetMath()->NegateVector(Right);
					Pawn->AddMovementInput(Left, 1.5f, true);
				}
				else
				{
					Pawn->AddMovementInput(Right, 1.5f, true);
				}
			}
			else
			{
				bIsCurrentlyStrafing = false;
			}
		}
	}

	void LookAt(AActor* Actor)
	{
		if (!Pawn || !PC)
			return;

		if (PC->GetFocusActor() == Actor)
			return;

		if (!Actor)
		{
			PC->K2_ClearFocus();
			return;
		}

		PC->K2_SetFocus(Actor);
	}

	bool IsPickaxeEquiped()
	{
		if (!Pawn || !Pawn->CurrentWeapon || !Pawn->CurrentWeapon->WeaponData)
			return false;

		return Pawn->CurrentWeapon->WeaponData->IsA(UFortWeaponMeleeItemDefinition::StaticClass());
	}

	bool HasGun()
	{
		if (!PC || !PC->Inventory)
			return false;

		for (int i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			UFortItemDefinition* Def = PC->Inventory->Inventory.ReplicatedEntries[i].ItemDefinition;
			if (Def && Def->ItemType == EFortItemType::WeaponRanged)
				return true;
		}
		return false;
	}

	void SimpleSwitchToWeapon()
	{
		if (!Pawn || !PC || !PC->Inventory)
			return;

		if (!Pawn->CurrentWeapon || !Pawn->CurrentWeapon->WeaponData || !Pawn->CurrentWeapon->WeaponData->IsA(UFortWeaponMeleeItemDefinition::StaticClass()))
			return;

		for (int i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			FFortItemEntry& Entry = PC->Inventory->Inventory.ReplicatedEntries[i];
			if (Entry.ItemDefinition && Entry.ItemDefinition->ItemType == EFortItemType::WeaponRanged)
			{
				Pawn->EquipWeaponDefinition((UFortWeaponItemDefinition*)Entry.ItemDefinition, Entry.ItemGuid);
				break;
			}
		}
	}

	bool EquipBestRanged(float Distance, bool bRequireAmmo)
	{
		if (!Pawn || !PC || !PC->Inventory)
			return false;
		bool bWantShotgun = Distance < 1300.f;
		UFortWeaponItemDefinition* CurDef = Pawn->CurrentWeapon ? Pawn->CurrentWeapon->WeaponData : nullptr;
		FFortItemEntry* Best = nullptr;
		int BestScore = -1000;
		for (int i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			FFortItemEntry& Entry = PC->Inventory->Inventory.ReplicatedEntries[i];
			if (!Entry.ItemDefinition || !Entry.ItemDefinition->IsA(UFortWeaponRangedItemDefinition::StaticClass()))
				continue;
			int Ammo = 0;
			if (CurDef && Entry.ItemDefinition == (UFortItemDefinition*)CurDef)
				Ammo = Pawn->CurrentWeapon->AmmoCount;
			else
				Ammo = Entry.LoadedAmmo;
			if (bRequireAmmo && Ammo <= 0)
				continue;
			std::string Name = Entry.ItemDefinition->GetName();
			bool bShotgun = Name.find("Shotgun") != std::string::npos;
			int Score = 0;
			if (bShotgun == bWantShotgun)
				Score += 4;
			if (Ammo > 0)
				Score += 2;
			if (CurDef && Entry.ItemDefinition == (UFortItemDefinition*)CurDef)
				Score += 1;
			if (Score > BestScore)
			{
				BestScore = Score;
				Best = &Entry;
			}
		}
		if (!Best)
			return false;
		Pawn->EquipWeaponDefinition((UFortWeaponItemDefinition*)Best->ItemDefinition, Best->ItemGuid);
		return true;
	}
};

class BotsBTService_InventoryManager
{
public:
	static void Update(AFortAthenaAIBotController* PC, FFortItemEntry* ItemEntry = nullptr)
	{
		if (!PC || !PC->Inventory)
			return;

		PC->Inventory->HandleInventoryLocalUpdate();
		PC->Inventory->bRequiresLocalUpdate = true;
		PC->Inventory->ForceNetUpdate();
		if (ItemEntry == nullptr)
			PC->Inventory->Inventory.MarkArrayDirty();
		else
			PC->Inventory->Inventory.MarkItemDirty(*ItemEntry);
	}

	static UFortWorldItem* GiveItem(AFortAthenaAIBotController* PC, UFortItemDefinition* ItemDefinition, int Count, int LoadedAmmo = 0)
	{
		if (!PC || !PC->Inventory || !ItemDefinition)
			return nullptr;

		UFortWorldItem* NewInstance = (UFortWorldItem*)ItemDefinition->CreateTemporaryItemInstanceBP(Count, 1);
		if (!NewInstance)
			return nullptr;

		NewInstance->OwnerInventory = PC->Inventory;
		NewInstance->ItemEntry.Count = Count;
		if (LoadedAmmo != 0)
			NewInstance->ItemEntry.LoadedAmmo = LoadedAmmo;
		else if (ItemDefinition->IsA(UFortWeaponRangedItemDefinition::StaticClass()))
			NewInstance->ItemEntry.LoadedAmmo = GetAmmoForDef((UFortWeaponItemDefinition*)ItemDefinition);

		PC->Inventory->Inventory.ReplicatedEntries.Add(NewInstance->ItemEntry);
		PC->Inventory->Inventory.ItemInstances.Add(NewInstance);
		PC->Inventory->Inventory.MarkItemDirty(NewInstance->ItemEntry);
		return NewInstance;
	}

	static FFortItemEntry* FindItemEntry(AFortAthenaAIBotController* PC, UFortItemDefinition* ItemDefinition)
	{
		if (!PC || !PC->Inventory || !ItemDefinition)
			return nullptr;

		for (int i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			FFortItemEntry* Entry = &PC->Inventory->Inventory.ReplicatedEntries[i];
			if (Entry && Entry->ItemDefinition == ItemDefinition)
				return Entry;
		}
		return nullptr;
	}

	void RemoveItem(AFortAthenaAIBotController* PC, UFortItemDefinition* ItemDefinition, int Count = 1)
	{
		if (!PC || !PC->Inventory || !ItemDefinition)
			return;

		for (int i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			FFortItemEntry* Entry = &PC->Inventory->Inventory.ReplicatedEntries[i];
			if (!Entry || Entry->ItemDefinition != ItemDefinition)
				continue;

			if (Entry->Count > Count)
			{
				Entry->Count -= Count;
				Update(PC, Entry);
			}
			else
			{
				FGuid RemovedGuid = Entry->ItemGuid;
				PC->Inventory->Inventory.ReplicatedEntries.RemoveSingle(i);
				for (int j = 0; j < PC->Inventory->Inventory.ItemInstances.Num(); j++)
				{
					UFortWorldItem* Inst = PC->Inventory->Inventory.ItemInstances[j];
					if (Inst && Inst->ItemEntry.ItemGuid == RemovedGuid)
					{
						PC->Inventory->Inventory.ItemInstances.RemoveSingle(j);
						break;
					}
				}
				Update(PC);
			}
			break;
		}
	}

	static bool IsPrimary(UFortItemDefinition* Def)
	{
		if (!Def || IsKeycardDef(Def))
			return false;
		if (!Def->IsA(UFortWeaponMeleeItemDefinition::StaticClass()) && !Def->IsA(UFortEditToolItemDefinition::StaticClass()) &&
			!Def->IsA(UFortBuildingItemDefinition::StaticClass()) && !Def->IsA(UFortAmmoItemDefinition::StaticClass()) &&
			!Def->IsA(UFortResourceItemDefinition::StaticClass()) && !Def->IsA(UFortTrapItemDefinition::StaticClass()))
			return true;
		return false;
	}

	static EFortQuickBars GetQuickBars(UFortItemDefinition* Def)
	{
		return IsPrimary(Def) ? EFortQuickBars::Primary : EFortQuickBars::Secondary;
	}

	int PrimaryCount(AFortAthenaAIBotController* PC)
	{
		int Count = 0;
		if (!PC || !PC->Inventory)
			return Count;

		for (int i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			UFortItemDefinition* Def = PC->Inventory->Inventory.ReplicatedEntries[i].ItemDefinition;
			if (Def && GetQuickBars(Def) == EFortQuickBars::Primary)
				Count++;
		}
		return Count;
	}

	bool IsFullInventory(AFortAthenaAIBotController* PC)
	{
		return PrimaryCount(PC) >= 5;
	}

	bool FindLowestRarityPrimary(AFortAthenaAIBotController* PC, UFortItemDefinition*& OutDef)
	{
		OutDef = nullptr;
		if (!PC || !PC->Inventory)
			return false;

		EFortRarity Lowest = EFortRarity::Mythic;
		bool bFound = false;
		for (int i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			UFortItemDefinition* Def = PC->Inventory->Inventory.ReplicatedEntries[i].ItemDefinition;
			if (!Def || GetQuickBars(Def) != EFortQuickBars::Primary)
				continue;
			if (Def->ItemType != EFortItemType::WeaponRanged && Def->ItemType != EFortItemType::Consumable)
				continue;
			if (!bFound || Def->Rarity < Lowest)
			{
				bFound = true;
				Lowest = Def->Rarity;
				OutDef = Def;
			}
		}
		return bFound;
	}

	void DropItem(PlayerBot* bot, UFortItemDefinition* ItemDef)
	{
		if (!bot || !bot->PC || !ItemDef)
			return;

		FFortItemEntry* Entry = FindItemEntry(bot->PC, ItemDef);
		if (!Entry)
			return;

		FVector Drop = bot->Pawn->K2_GetActorLocation();
		FVector Fwd = bot->Pawn->GetActorForwardVector();
		Drop.X += Fwd.X * 100.f;
		Drop.Y += Fwd.Y * 100.f;
		Drop.Z += Fwd.Z * 100.f;

		int Count = Entry->Count;
		int LoadedAmmo = Entry->LoadedAmmo;
		SpawnPickup(Drop, ItemDef, Count, LoadedAmmo, EFortPickupSourceTypeFlag::Player, EFortPickupSpawnSource::Unset, bot->Pawn);
		RemoveItem(bot->PC, ItemDef, Count);
		Update(bot->PC);
	}

	bool ShouldTakePickup(PlayerBot* bot, UFortItemDefinition* Def)
	{
		if (!bot || !Def || !bot->Pawn)
			return false;

		if (Def->ItemType == EFortItemType::Ammo)
			return true;

		if (Def->IsA(UFortResourceItemDefinition::StaticClass()))
		{
			FFortItemEntry* ResourceEntry = FindItemEntry(bot->PC, Def);
			return !ResourceEntry || ResourceEntry->Count < 400;
		}

		if (IsKeycardDef(Def))
			return false;

		if (Def->ItemType == EFortItemType::WeaponRanged)
		{
			if (!bot->HasGun())
				return true;
			if (!IsFullInventory(bot->PC))
				return true;

			UFortItemDefinition* Lowest = nullptr;
			if (FindLowestRarityPrimary(bot->PC, Lowest) && Lowest)
				return Def->Rarity > Lowest->Rarity;
			return false;
		}

		std::string ItemName = Def->GetName();

		if (ItemName.contains("Medkit") || ItemName.contains("Bandage"))
			return bot->Pawn->GetHealth() < 100.f;

		if (ItemName.contains("Shield") || ItemName.contains("Slurp") || ItemName.contains("ChugJug"))
			return bot->Pawn->GetShield() < 100.f || bot->Pawn->GetHealth() < 100.f;

		return false;
	}

	AFortPickup* GetNearestFilteredPickup(PlayerBot* bot, float MaxRange = 7000.f)
	{
		if (!bot || !bot->Pawn || !bot->PC)
			return nullptr;

		FVector MyLoc = bot->LastUpdatedBotLocation;
		if (IsZeroVec(MyLoc))
			MyLoc = bot->Pawn->K2_GetActorLocation();

		AFortPickup* Best = nullptr;
		float BestDistSq = MaxRange * MaxRange;

		for (size_t i = 0; i < CachedPickups.size(); i++)
		{
			AFortPickup* Pickup = CachedPickups[i].Actor;
			if (!Pickup || Pickup->IsActorBeingDestroyed() || Pickup->bHidden || Pickup->bPickedUp)
				continue;

			UFortItemDefinition* Def = Pickup->PrimaryPickupItemEntry.ItemDefinition;
			if (!Def)
				continue;

			float DistSq = DistSqVec(MyLoc, CachedPickups[i].Location);
			if (DistSq >= BestDistSq)
				continue;

			if (!ShouldTakePickup(bot, Def))
				continue;

			BestDistSq = DistSq;
			Best = Pickup;
		}

		return Best;
	}

	void TakePickup(PlayerBot* bot, AFortPickup* Pickup)
	{
		if (!bot || !Pickup || !bot->PC || !bot->PC->Inventory)
			return;

		UFortItemDefinition* Def = Pickup->PrimaryPickupItemEntry.ItemDefinition;
		int Count = Pickup->PrimaryPickupItemEntry.Count;
		int LoadedAmmo = Pickup->PrimaryPickupItemEntry.LoadedAmmo;
		if (!Def || Count <= 0)
		{
			Pickup->K2_DestroyActor();
			return;
		}

		if (IsKeycardDef(Def) && FindItemEntry(bot->PC, Def))
			return;

		if (Def->IsStackable())
		{
			FFortItemEntry* Entry = FindItemEntry(bot->PC, Def);
			if (Entry)
			{
				Entry->Count += Count;
				Update(bot->PC, Entry);
			}
			else
			{
				GiveItem(bot->PC, Def, Count, LoadedAmmo);
				Update(bot->PC);
			}
			Pickup->K2_DestroyActor();
			return;
		}

		if (GetQuickBars(Def) == EFortQuickBars::Primary && IsFullInventory(bot->PC))
		{
			UFortItemDefinition* Lowest = nullptr;
			if (!FindLowestRarityPrimary(bot->PC, Lowest) || !Lowest || Def->Rarity <= Lowest->Rarity)
			{
				return;
			}
			DropItem(bot, Lowest);
		}

		UFortWorldItem* NewItem = GiveItem(bot->PC, Def, Count, LoadedAmmo);
		Update(bot->PC);
		if (NewItem && Def->ItemType == EFortItemType::WeaponRanged)
		{
			bot->Pawn->EquipWeaponDefinition((UFortWeaponItemDefinition*)Def, NewItem->ItemEntry.ItemGuid);
		}
		Pickup->K2_DestroyActor();
	}
};

class BotsBTService_Healing
{
public:
	bool IsMaximumHealingReached(PlayerBot* bot, UFortItemDefinition* Def)
	{
		if (!bot || !bot->Pawn || !Def)
			return true;

		std::string ItemName = Def->GetName();
		float Health = bot->Pawn->GetHealth();
		float Shield = bot->Pawn->GetShield();

		if (ItemName.contains("Medkit") && Health >= 100.f)
			return true;
		if (ItemName.contains("Bandage") && Health >= 75.f)
			return true;
		if (ItemName.contains("Shield") && !ItemName.contains("Small") && !ItemName.contains("Mini") && Shield >= 100.f)
			return true;
		if ((ItemName.contains("Small") || ItemName.contains("Mini")) && Shield >= 50.f)
			return true;
		return false;
	}

	FFortItemEntry* GetCurrentHealingItemEntry(PlayerBot* bot)
	{
		if (!bot || !bot->PC || !bot->PC->Inventory)
			return nullptr;

		float Health = bot->Pawn->GetHealth();
		float Shield = bot->Pawn->GetShield();

		for (int i = 0; i < bot->PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			FFortItemEntry& Entry = bot->PC->Inventory->Inventory.ReplicatedEntries[i];
			if (!Entry.ItemDefinition)
				continue;

			std::string ItemName = Entry.ItemDefinition->GetName();
			bool bFound = false;

			if (bot->CurrentHealingType == EBotHealingType::Health || bot->CurrentHealingType == EBotHealingType::Both)
			{
				if (Health >= 75.f)
				{
					if (ItemName.contains("Medkit"))
						bFound = true;
				}
				else if (ItemName.contains("Medkit") || ItemName.contains("Bandage"))
				{
					bFound = true;
				}
			}

			if (bot->CurrentHealingType == EBotHealingType::Shield || bot->CurrentHealingType == EBotHealingType::Both)
			{
				if (ItemName.contains("Shield"))
					bFound = true;
			}

			if (bFound)
				return &Entry;
		}
		return nullptr;
	}

	bool ShouldHeal(PlayerBot* bot)
	{
		float Health = bot->Pawn->GetHealth();
		float Shield = bot->Pawn->GetShield();

		if (Health != 100.f && Shield != 100.f)
			bot->CurrentHealingType = EBotHealingType::Both;
		else if (Health != 100.f)
			bot->CurrentHealingType = EBotHealingType::Health;
		else if (Shield != 100.f)
			bot->CurrentHealingType = EBotHealingType::Shield;
		else
		{
			bot->CurrentHealingType = EBotHealingType::MAX;
			return false;
		}
		return true;
	}

	bool CanHeal(PlayerBot* bot, bool bAllowUnderAttack = false)
	{
		if (!ShouldHeal(bot))
			return false;
		if (bot->bPotentiallyUnderAttack && !bAllowUnderAttack)
			return false;

		FFortItemEntry* Entry = GetCurrentHealingItemEntry(bot);
		if (!Entry || !Entry->ItemDefinition)
			return false;
		if (IsMaximumHealingReached(bot, Entry->ItemDefinition))
			return false;
		return true;
	}

	void StartHealing(PlayerBot* bot)
	{
		bool bWasCombatHeal = bot->bCombatHealing;
		if (!CanHeal(bot, bWasCombatHeal))
		{
			bot->HealingStartTime = 0.f;
			bot->Pawn->PawnStopFire(0);
			if (bWasCombatHeal || (bot->bPotentiallyUnderAttack && bot->HasGun()))
				bot->BotState = EBotState::Combat;
			else
			{
				bot->EquipPickaxe();
				bot->BotState = EBotState::Looting;
			}
			bot->bCombatHealing = false;
			return;
		}

		FFortItemEntry* Entry = GetCurrentHealingItemEntry(bot);
		if (!Entry || !Entry->ItemDefinition)
		{
			bot->HealingStartTime = 0.f;
			bot->EquipPickaxe();
			bot->BotState = bWasCombatHeal ? EBotState::Combat : EBotState::Looting;
			bot->bCombatHealing = false;
			return;
		}

		float CurrentTime = GetStatics()->GetTimeSeconds(GetWorld());
		if (bot->HealingStartTime == 0.f)
			bot->HealingStartTime = CurrentTime;

		// Failsafe: if the consumable fire did not apply the heal, apply it after 2.5s.
		if (CurrentTime - bot->HealingStartTime > 2.5f)
		{
			UFortItemDefinition* HealDef = Entry->ItemDefinition;
			std::string ItemName = HealDef->GetName();
			float Health = bot->Pawn->GetHealth();
			float Shield = bot->Pawn->GetShield();

			if (ItemName.contains("Medkit"))
				Health = 100.f;
			else if (ItemName.contains("Bandage"))
			{
				Health += 15.f;
				if (Health > 75.f) Health = 75.f;
			}
			else if (ItemName.contains("Shield") || ItemName.contains("Slurp") || ItemName.contains("ChugJug"))
			{
				bool bSmall = ItemName.contains("Small") || ItemName.contains("Mini");
				if (ItemName.contains("Small") || ItemName.contains("Mini"))
				{
					Shield += 25.f;
					if (Shield > 50.f) Shield = 50.f;
				}
				else
				{
					Shield = 100.f;
				}
				if (ItemName.contains("Slurp") || ItemName.contains("ChugJug"))
				{
					Health += 75.f;
					if (Health > 100.f) Health = 100.f;
				}
				(void)bSmall;
			}

			bot->Pawn->SetHealth(Health);
			bot->Pawn->SetShield(Shield);
			bot->Pawn->PawnStopFire(0);
			BotsBTService_InventoryManager InventoryManager;
			InventoryManager.RemoveItem(bot->PC, HealDef, 1);
			bot->HealingStartTime = 0.f;
			if (bWasCombatHeal)
			{
				bot->bCombatHealing = false;
				bot->BotState = EBotState::Combat;
				bot->SimpleSwitchToWeapon();
			}
			else
			{
				bot->EquipPickaxe();
				bot->BotState = EBotState::Looting;
			}
			return;
		}

		bot->Pawn->EquipWeaponDefinition((UFortWeaponItemDefinition*)Entry->ItemDefinition, Entry->ItemGuid);
		bot->Pawn->PawnStartFire(0);
	}
};

class BotsBTService_AIEvaluator
{
public:
	bool IsStressed(AFortPlayerPawnAthena* Pawn)
	{
		return Pawn && Pawn->GetHealth() <= 75.f;
	}

	EBotWarmupChoice PickWarmupChoice()
	{
		float R = GetMath()->RandomFloatInRange(0.f, 1.f);
		if (R < 0.45f)
			return EBotWarmupChoice::FightOtherPlayers;
		if (R < 0.65f)
			return EBotWarmupChoice::PickaxeOtherPlayers;
		if (R < 0.80f)
			return EBotWarmupChoice::ApproachPlayersAndEmote;
		if (R < 0.90f)
			return EBotWarmupChoice::LookAtRandomPlayers;
		return EBotWarmupChoice::Emote;
	}

	void Tick(PlayerBot* bot)
	{
		if (!bot || !bot->Pawn || !bot->PC || !bot->PlayerState)
			return;
		if (bot->PlayerState->IsPlayerDead() || bot->Pawn->IsDead())
			return;

		bot->LastUpdatedBotLocation = bot->Pawn->K2_GetActorLocation();
		FVector Vel = bot->Pawn->GetVelocity();
		float Speed = sqrtf(Vel.X * Vel.X + Vel.Y * Vel.Y);

		// Validate cached target pointers every tick so services never dereference stale actors.
		if (bot->NearestPlayerPawn)
		{
			AFortPlayerStateAthena* NearestPS = (AFortPlayerStateAthena*)bot->NearestPlayerPawn->PlayerState;
			if (IsPawnDead(bot->NearestPlayerPawn) || bot->NearestPlayerPawn->IsActorBeingDestroyed() || (NearestPS && NearestPS->bInAircraft))
			{
				bot->NearestPlayerPawn = nullptr;
				bot->NearestPlayerDist = FLT_MAX;
			}
		}
		if (bot->CurrentlyFocusedPawn && (IsPawnDead(bot->CurrentlyFocusedPawn) || bot->CurrentlyFocusedPawn->IsActorBeingDestroyed()))
			bot->CurrentlyFocusedPawn = nullptr;
		if (bot->NearestPickup && (bot->NearestPickup->IsActorBeingDestroyed() || bot->NearestPickup->bPickedUp || !bot->NearestPickup->PrimaryPickupItemEntry.ItemDefinition))
			bot->NearestPickup = nullptr;
		if (bot->NearestChest && (bot->NearestChest->IsActorBeingDestroyed() || bot->NearestChest->bAlreadySearched))
			bot->NearestChest = nullptr;

		if (bot->tick_counter % 30 == 0)
		{
			bot->NearestPlayerPawn = bot->GetNearestPawn();
			if (bot->NearestPlayerPawn)
			{
				AFortPlayerStateAthena* NearestPS = (AFortPlayerStateAthena*)bot->NearestPlayerPawn->PlayerState;
				if (IsPawnDead(bot->NearestPlayerPawn) || (NearestPS && NearestPS->bInAircraft))
				{
					bot->NearestPlayerPawn = nullptr;
					bot->NearestPlayerDist = FLT_MAX;
				}
			}
		}

		if ((bot->tick_counter % 60 == 0) || bot->bNeedsRescan)
		{
			bot->bNeedsRescan = false;
			AActor* OldTarget = bot->TargetLootable;
			BotsBTService_InventoryManager InventoryManager;
			bot->NearestChest = bot->GetNearestChest();
			bot->NearestPickup = InventoryManager.GetNearestFilteredPickup(bot);
			bot->TargetLootable = nullptr;
			bot->ClosestLootableType = ELootableType::None;

			if (bot->NearestChest && bot->NearestPickup)
			{
				if (bot->NearestChest->GetDistanceTo(bot->Pawn) > bot->NearestPickup->GetDistanceTo(bot->Pawn))
				{
					bot->ClosestLootableLoc = bot->NearestPickup->K2_GetActorLocation();
					bot->ClosestLootableType = ELootableType::Pickup;
					bot->TargetLootable = bot->NearestPickup;
				}
				else
				{
					bot->ClosestLootableLoc = bot->NearestChest->K2_GetActorLocation();
					bot->ClosestLootableType = ELootableType::Chest;
					bot->TargetLootable = bot->NearestChest;
				}
			}
			else if (bot->NearestChest)
			{
				bot->ClosestLootableLoc = bot->NearestChest->K2_GetActorLocation();
				bot->ClosestLootableType = ELootableType::Chest;
				bot->TargetLootable = bot->NearestChest;
			}
			else if (bot->NearestPickup)
			{
				bot->ClosestLootableLoc = bot->NearestPickup->K2_GetActorLocation();
				bot->ClosestLootableType = ELootableType::Pickup;
				bot->TargetLootable = bot->NearestPickup;
			}

			if (bot->TargetLootable != OldTarget)
			{
				bot->LootTargetStartTime = 0.f;
				bot->TimeToNextAction = 0.f;
				if (bot->Pawn->bStartedInteractSearch)
				{
					bot->Pawn->bStartedInteractSearch = false;
					bot->Pawn->OnRep_StartedInteractSearch();
				}
			}
		}

		if (bot->tick_counter % 30 == 0 && bot->BotState >= EBotState::Landed)
		{
			BotsBTService_Healing HealingManager;
			if (HealingManager.CanHeal(bot) && bot->BotState != EBotState::Healing)
			{
				bot->bCombatHealing = false;
				bot->HealingStartTime = 0.f;
				bot->BotState = EBotState::Healing;
			}
		}

		if (bot->tick_counter % 4 == 0 && bot->bHasJumpedFromBus)
		{
			bot->bPotentiallyUnderAttack = false;
			if (bot->NearestPlayerPawn && bot->NearestPlayerDist < EngageRange + 2000.f)
				bot->bPotentiallyUnderAttack = bot->PC->LineOfSightTo(bot->NearestPlayerPawn, bot->LastUpdatedBotLocation, true);

			if (bot->bPotentiallyUnderAttack)
			{
				if (bot->BotState == EBotState::Healing && bot->bCombatHealing)
				{
					// Let combat healing finish before re-engaging.
				}
				else if (bot->HasGun())
					bot->BotState = EBotState::Combat;
				else
					bot->PC->K2_SetFocus(bot->NearestPlayerPawn);
			}
		}

		if (bot->tick_counter % 10 == 0)
		{
			if (bot->Pawn->bIsCrouched && GetMath()->RandomBoolWithWeight(0.025f))
				bot->Pawn->UnCrouch(false);

			bot->bHasCompletedCurrentAction = false;
			bot->bIsStressed = IsStressed(bot->Pawn);

			AFortGameStateAthena* GameState = GetGameState();
			if (GameState && GameState->GamePhase >= EAthenaGamePhase::SafeZones)
			{
				if (GameState->SafeZoneIndicator && !IsZeroVec(GameState->SafeZoneIndicator->NextCenter))
				{
					float DistanceToZone = GetMath()->Vector_Distance(bot->LastUpdatedBotLocation, GameState->SafeZoneIndicator->NextCenter);
					bot->bIsInSafeZone = DistanceToZone < GameState->SafeZoneIndicator->NextRadius;
				}
			}
		}

		(void)Speed;
	}
};

class BotsBTService_Warmup
{
public:
	void Tick(PlayerBot* bot)
	{
		if (!bot || !bot->Pawn || !bot->PC)
			return;

		if (bot->WarmupChoice == EBotWarmupChoice::MAX)
			return;

		BotsBTService_InventoryManager InventoryManager;

		if (bot->WarmupChoice == EBotWarmupChoice::Emote)
		{
			bot->Pawn->PawnStopFire(0);
			if (bot->tick_counter % 300 == 0)
				bot->Emote();
		}
		else if (bot->WarmupChoice == EBotWarmupChoice::ApproachPlayersAndEmote)
		{
			bot->Pawn->PawnStopFire(0);
			if (bot->tick_counter % 200 == 0 && bot->NearestPlayerPawn)
			{
				FVector BotPos = bot->Pawn->K2_GetActorLocation();
				FVector Nearest = bot->NearestPlayerPawn->K2_GetActorLocation();
				float Dist = GetMath()->Vector_Distance(BotPos, Nearest);
				bot->LookAt(bot->NearestPlayerPawn);
				if (Dist < 200.f + rand() % 300)
				{
					if (GetMath()->RandomBool())
						bot->Emote();
				}
				else
				{
					bot->PC->MoveToActor(bot->NearestPlayerPawn, 100, true, false, true, nullptr, true);
				}
			}
		}
		else if (bot->WarmupChoice == EBotWarmupChoice::LookAtRandomPlayers)
		{
			bot->Pawn->PawnStopFire(0);
			if (bot->tick_counter % 90 == 0)
			{
				APawn* RandomPawn = bot->GetRandomPawn();
				if (RandomPawn)
					bot->LookAt(RandomPawn);
			}
		}
		else if (bot->WarmupChoice == EBotWarmupChoice::PickaxeOtherPlayers)
		{
			if (bot->tick_counter % 200 == 0)
			{
				FVector BotPos = bot->Pawn->K2_GetActorLocation();
				if (!bot->CurrentlyFocusedPawn)
					bot->CurrentlyFocusedPawn = bot->GetRandomPawn();

				if (bot->CurrentlyFocusedPawn && IsPawnDead(bot->CurrentlyFocusedPawn))
					bot->CurrentlyFocusedPawn = nullptr;
				if (bot->CurrentlyFocusedPawn)
				{
					FVector TargetPos = bot->CurrentlyFocusedPawn->K2_GetActorLocation();
					float Dist = GetMath()->Vector_Distance(BotPos, TargetPos);
					bot->LookAt(bot->CurrentlyFocusedPawn);
					if (Dist < 180.f)
					{
						if (GetMath()->RandomBool())
						{
							bot->EquipPickaxe();
							bot->Pawn->PawnStartFire(0);
						}
					}
					else
					{
						bot->Pawn->PawnStopFire(0);
						bot->PC->MoveToActor(bot->CurrentlyFocusedPawn, 100, true, false, true, nullptr, true);
					}
				}
			}
		}
		else if (bot->WarmupChoice == EBotWarmupChoice::FightOtherPlayers)
		{
			FVector BotPos = bot->Pawn->K2_GetActorLocation();
			if (!bot->HasGun())
			{
				bot->Pawn->PawnStopFire(0);
				if (bot->NearestPickup && (bot->NearestPickup->IsActorBeingDestroyed() || bot->NearestPickup->bPickedUp))
				{
					bot->NearestPickup = nullptr;
					bot->bNeedsRescan = true;
				}
				if (bot->NearestPickup)
				{
					FVector TargetPos = bot->NearestPickup->K2_GetActorLocation();
					float Dist = GetMath()->Vector_Distance(BotPos, TargetPos);
					if (Dist < 200.f)
					{
						InventoryManager.TakePickup(bot, bot->NearestPickup);
						bot->NearestPickup = nullptr;
						bot->bNeedsRescan = true;
					}
					else
					{
						bot->LookAt(bot->NearestPickup);
						bot->PC->MoveToActor(bot->NearestPickup, 100, true, false, true, nullptr, true);
					}
				}
				else if (bot->NearestPlayerPawn)
				{
					bot->LookAt(bot->NearestPlayerPawn);
					FVector TargetPos = bot->NearestPlayerPawn->K2_GetActorLocation();
					float Dist = sqrtf(DistSqVec(BotPos, TargetPos));
					if (Dist < 180.f)
					{
						if (bot->tick_counter % 15 == 0)
						{
							bot->EquipPickaxe();
							bot->Pawn->PawnStartFire(0);
						}
					}
					else
					{
						bot->PC->MoveToActor(bot->NearestPlayerPawn, 100, true, false, true, nullptr, true);
					}
				}
			}
			else
			{
				if (bot->IsPickaxeEquiped())
					bot->SimpleSwitchToWeapon();

				if (bot->NearestPlayerPawn)
				{
					bot->LookAt(bot->NearestPlayerPawn);
					if (bot->PC->LineOfSightTo(bot->NearestPlayerPawn, BotPos, true))
					{
						bot->Pawn->PawnStartFire(0);
						bot->PC->MoveToActor(bot->NearestPlayerPawn, 300, true, false, true, nullptr, true);
						bot->ForceStrafe(true);
					}
					else
					{
						bot->Pawn->PawnStopFire(0);
						bot->PC->MoveToActor(bot->NearestPlayerPawn, 300, true, false, true, nullptr, true);
					}
				}
				else
				{
					bot->Pawn->PawnStopFire(0);
				}
			}
		}
	}
};

class BotsBTService_AIDropZone
{
public:
	void ChooseDropZone(PlayerBot* bot)
	{
		if (bot->TargetDropZone.X != 0.f || bot->TargetDropZone.Y != 0.f || bot->TargetDropZone.Z != 0.f)
			return;

		if (BuildingFoundations.size() > 0)
		{
			int Count = (int)BuildingFoundations.size();
			int Seed = bot->DropIndex >= 0 ? bot->DropIndex : (int)(rand() % Count);
			int Idx = Seed % Count;
			AActor* DropZone = BuildingFoundations[Idx];
			if (DropZone)
			{
				// Round-robin foundations and spread the landing point around the foundation.
				bot->TargetDropZone = DropZone->K2_GetActorLocation();
				float Angle = (float)(Seed % 12) * 0.5235988f;
				float Offset = 250.f + (float)(Seed % 5) * 130.f;
				bot->TargetDropZone.X += cosf(Angle) * Offset;
				bot->TargetDropZone.Y += sinf(Angle) * Offset;
			}
		}
		else if (PlayerStarts.size() > 0)
		{
			AActor* Start = PlayerStarts[GetMath()->RandomIntegerInRange(0, (int)PlayerStarts.size() - 1)];
			if (Start)
				bot->TargetDropZone = Start->K2_GetActorLocation();
		}
		else
		{
			bot->TargetDropZone.X = 0.f;
			bot->TargetDropZone.Y = 0.f;
			bot->TargetDropZone.Z = 5000.f;
		}

		bot->TargetDropZone.X += GetMath()->RandomFloatInRange(-120.f, 120.f);
		bot->TargetDropZone.Y += GetMath()->RandomFloatInRange(-120.f, 120.f);
	}

	void EnterBus(PlayerBot* bot)
	{
		if (!bot || !bot->Pawn || bot->bInBusAircraft)
			return;
		bot->bInBusAircraft = true;
		if (bot->PlayerState)
		{
			bot->PlayerState->bInAircraft = true;
			bot->PlayerState->ForceNetUpdate();
		}
		bot->Pawn->SetActorHiddenInGame(true);
		bot->Pawn->SetActorEnableCollision(false);
		if (bot->PC)
			bot->PC->StopMovement();
	}

	void LeaveBus(PlayerBot* bot, FVector DropLoc)
	{
		if (!bot || !bot->Pawn)
			return;
		if (bot->PlayerState)
		{
			bot->PlayerState->bInAircraft = false;
			bot->PlayerState->ForceNetUpdate();
		}
		if (bot->PC)
			bot->PC->StopMovement();
		if (bot->bInBusAircraft)
		{
			bot->bInBusAircraft = false;
			bot->Pawn->SetActorHiddenInGame(false);
			bot->Pawn->SetActorEnableCollision(true);
		}
		FRotator Rot{};
		bot->Pawn->K2_TeleportTo(DropLoc, Rot);
		bot->Pawn->BeginSkydiving(true);
		bot->BotState = EBotState::Skydiving;
		bot->bHasJumpedFromBus = true;
	}

	void Tick(PlayerBot* bot)
	{
		AFortGameStateAthena* GameState = GetGameState();
		AFortGameModeAthena* GameMode = GetGameMode();
		if (!GameState || !GameMode || !bot || !bot->Pawn || !bot->PC)
			return;

		if (IsZeroVec(bot->TargetDropZone))
		{
			ChooseDropZone(bot);
			return;
		}

		if (GameState->GamePhase == EAthenaGamePhase::Aircraft && (bot->BotState == EBotState::PreBus || bot->BotState == EBotState::Bus))
			EnterBus(bot);

		if (bot->BotState == EBotState::PreBus)
		{
			if (!bot->bHasThankedBusDriver && GameState->GamePhase == EAthenaGamePhase::Aircraft && GetMath()->RandomBoolWithWeight(0.0005f))
			{
				bot->bHasThankedBusDriver = true;
				bot->PlayerState->bThankedBusDriver = true;
				bot->PlayerState->OnRep_ThankedBusDriver();
			}

			if (GameState->GamePhase > EAthenaGamePhase::Aircraft)
			{
				FVector DropTarget = bot->TargetDropZone;
				AFortAthenaAircraft* Bus = GameState->GetAircraft(0);
				if (Bus)
				{
					FVector BusLoc = Bus->K2_GetActorLocation();
					if (BusLoc.Z > DropTarget.Z)
						DropTarget.Z = BusLoc.Z;
				}
				else
				{
					DropTarget.Z += 10000.f;
				}
				LeaveBus(bot, DropTarget);
			}
			return;
		}

		if (bot->BotState == EBotState::Bus)
		{
			bot->Pawn->SetShield(0.f);
			bot->Pawn->PawnStopFire(0);
			bot->CurrentlyFocusedPawn = nullptr;
			bot->bHasCompletedCurrentAction = false;
			bot->EquipPickaxe();

			if (bot->bHasJumpedFromBus)
			{
				bot->BotState = EBotState::Skydiving;
				return;
			}

			if (!bot->bHasThankedBusDriver && GameState->GamePhase == EAthenaGamePhase::Aircraft && GetMath()->RandomBoolWithWeight(0.0005f))
			{
				bot->bHasThankedBusDriver = true;
				bot->PlayerState->bThankedBusDriver = true;
				bot->PlayerState->OnRep_ThankedBusDriver();
			}

			AFortAthenaAircraft* Bus = GameState->GetAircraft(0);

			if (GameState->GamePhase > EAthenaGamePhase::Aircraft)
			{
				FVector DropTarget = bot->TargetDropZone;
				if (Bus)
				{
					FVector BusLoc = Bus->K2_GetActorLocation();
					if (BusLoc.Z > DropTarget.Z)
						DropTarget.Z = BusLoc.Z;
				}
				else
				{
					DropTarget.Z += 10000.f;
				}
				LeaveBus(bot, DropTarget);
				return;
			}

			if (!Bus)
				return;

			FVector BusLocation = Bus->K2_GetActorLocation();
			FVector DropTarget = bot->TargetDropZone;
			DropTarget.Z = BusLocation.Z;

			float DistanceToDrop = GetMath()->Vector_Distance(BusLocation, DropTarget);
			if (DistanceToDrop < bot->ClosestDistToDropZone)
			{
				bot->ClosestDistToDropZone = DistanceToDrop;
			}
			else
			{
				if (!bot->bHasThankedBusDriver && GetMath()->RandomBoolWithWeight(0.5f))
				{
					bot->bHasThankedBusDriver = true;
					bot->PlayerState->bThankedBusDriver = true;
					bot->PlayerState->OnRep_ThankedBusDriver();
				}
				if (GetMath()->RandomBoolWithWeight(0.75f))
				{
					FVector BusLoc = Bus->K2_GetActorLocation();
					LeaveBus(bot, BusLoc);
				}
			}
			return;
		}

		FVector BotPos = bot->Pawn->K2_GetActorLocation();
		bot->TargetDropZone.Z = BotPos.Z;

		if (bot->BotState == EBotState::Skydiving)
		{
			if (!bot->Pawn->bIsSkydiving)
				bot->BotState = EBotState::Gliding;

			FVector Up = GetMath()->NegateVector(bot->Pawn->GetActorUpVector());
			bot->Pawn->AddMovementInput(Up, 1.f, true);

			FRotator Rot = GetMath()->FindLookAtRotation(BotPos, bot->TargetDropZone);
			bot->PC->SetControlRotation(Rot);
			bot->PC->K2_SetActorRotation(Rot, true);

			FVector Dest = bot->TargetDropZone;
			bot->PC->MoveToLocation(Dest, 200.f, true, false, false, true, nullptr, true);
		}
		else if (bot->BotState == EBotState::Gliding)
		{
			if (bot->Pawn->bIsSkydiving)
				bot->BotState = EBotState::Skydiving;

			if (bot->GlideStartTime == 0.f)
				bot->GlideStartTime = GetStatics()->GetTimeSeconds(GetWorld());

			FVector Vel = bot->Pawn->GetVelocity();
			if (Vel.Z == 0.f || bot->Pawn->bIsInWaterVolume || GetStatics()->GetTimeSeconds(GetWorld()) - bot->GlideStartTime > 30.f)
			{
				bot->PC->StopMovement();
				bot->BotState = EBotState::Landed;
			}

			float Dist = GetMath()->Vector_Distance(BotPos, bot->TargetDropZone);
			if (Dist < 300.f)
			{
				AActor* TargetLocationToTravel = nullptr;
				if (bot->ClosestLootableType == ELootableType::Chest)
					TargetLocationToTravel = bot->NearestChest;
				else if (bot->ClosestLootableType == ELootableType::Pickup)
					TargetLocationToTravel = bot->NearestPickup;

				if (TargetLocationToTravel)
				{
					FVector TargetLoc = TargetLocationToTravel->K2_GetActorLocation();
					FRotator Rot = GetMath()->FindLookAtRotation(BotPos, TargetLoc);
					bot->PC->SetControlRotation(Rot);
					bot->PC->K2_SetActorRotation(Rot, true);
					bot->LookAt(TargetLocationToTravel);
					bot->PC->MoveToLocation(TargetLoc, 200.f, true, false, false, true, nullptr, true);
				}
			}
			else
			{
				FRotator Rot = GetMath()->FindLookAtRotation(BotPos, bot->TargetDropZone);
				bot->PC->SetControlRotation(Rot);
				bot->PC->K2_SetActorRotation(Rot, true);
				FVector Dest = bot->TargetDropZone;
				bot->PC->MoveToLocation(Dest, 100.f, true, false, false, true, nullptr, true);
			}
		}
	}
};

class BotsBTService_Loot
{
public:
	void Roam(PlayerBot* bot)
	{
		if (!bot || !bot->Pawn || !bot->PC)
			return;

		float CurrentTime = GetStatics()->GetTimeSeconds(GetWorld());
		FVector BotLoc = bot->LastUpdatedBotLocation;
		if (IsZeroVec(BotLoc))
			BotLoc = bot->Pawn->K2_GetActorLocation();

		if (bot->NextRoamTime == 0.f || IsZeroVec(bot->RoamTarget) || CurrentTime >= bot->NextRoamTime)
		{
			FVector Dest = BotLoc;
			bool bPicked = false;

			if (BuildingFoundations.size() > 0 && GetMath()->RandomBoolWithWeight(0.65f))
			{
				AActor* Foundation = BuildingFoundations[GetMath()->RandomIntegerInRange(0, (int)BuildingFoundations.size() - 1)];
				if (Foundation && !Foundation->IsActorBeingDestroyed())
				{
					Dest = Foundation->K2_GetActorLocation();
					Dest.X += GetMath()->RandomFloatInRange(-800.f, 800.f);
					Dest.Y += GetMath()->RandomFloatInRange(-800.f, 800.f);
					bPicked = true;
				}
			}

			if (!bPicked)
			{
				float Angle = GetMath()->RandomFloatInRange(0.f, 6.2831853f);
				float Dist = GetMath()->RandomFloatInRange(1500.f, 3500.f);
				Dest.X += cosf(Angle) * Dist;
				Dest.Y += sinf(Angle) * Dist;
			}

			bot->RoamTarget = Dest;
			bot->NextRoamTime = CurrentTime + GetMath()->RandomFloatInRange(10.f, 18.f);
			bot->RoamStartTime = 0.f;
			bot->LastRoamDistance = 0.f;
		}

		float DistToRoam = sqrtf(DistSqVec(BotLoc, bot->RoamTarget));
		if (DistToRoam < 300.f)
		{
			bot->RoamTarget = FVector();
			bot->NextRoamTime = 0.f;
			bot->RoamStartTime = 0.f;
			bot->LastRoamDistance = 0.f;
			return;
		}

		if (bot->RoamStartTime == 0.f)
		{
			bot->RoamStartTime = CurrentTime;
			bot->LastRoamDistance = DistToRoam;
		}
		else if (CurrentTime - bot->RoamStartTime > 8.f && DistToRoam > bot->LastRoamDistance - 100.f)
		{
			// Stuck while roaming: move to the roam point so the bot does not freeze.
			FVector Dest = bot->RoamTarget;
			FRotator ZeroRot{};
			if (!bot->Pawn->K2_TeleportTo(Dest, ZeroRot))
			{
				FHitResult HitResult{};
				bot->Pawn->K2_SetActorLocation(Dest, false, &HitResult, true);
			}
			bot->RoamTarget = FVector();
			bot->NextRoamTime = 0.f;
			bot->RoamStartTime = 0.f;
			bot->LastRoamDistance = 0.f;
			return;
		}
		bot->LastRoamDistance = DistToRoam;

		FRotator Rot = GetMath()->FindLookAtRotation(BotLoc, bot->RoamTarget);
		bot->PC->SetControlRotation(Rot);
		bot->PC->K2_SetActorRotation(Rot, true);
		FVector Dest = bot->RoamTarget;
		bot->PC->MoveToLocation(Dest, 100.f, true, false, false, true, nullptr, true);
	}

	void Tick(PlayerBot* bot)
	{
		if (!bot || !bot->Pawn || !bot->PC)
			return;

		AActor* TargetLootable = bot->TargetLootable;
		if (!TargetLootable || TargetLootable->IsActorBeingDestroyed())
		{
			if (bot->TargetLootable != nullptr)
				bot->bNeedsRescan = true;
			bot->TargetLootable = nullptr;
			Roam(bot);
			return;
		}

		if (bot->ClosestLootableType == ELootableType::Chest)
		{
			ABuildingContainer* C = (ABuildingContainer*)TargetLootable;
			if (C->bAlreadySearched)
			{
				bot->TargetLootable = nullptr;
				bot->NearestChest = nullptr;
				bot->bNeedsRescan = true;
				bot->TimeToNextAction = 0.f;
				bot->LootTargetStartTime = 0.f;
				return;
			}
		}
		else if (bot->ClosestLootableType == ELootableType::Pickup)
		{
			AFortPickup* P = (AFortPickup*)TargetLootable;
			if (P->bPickedUp || !P->PrimaryPickupItemEntry.ItemDefinition)
			{
				bot->TargetLootable = nullptr;
				bot->NearestPickup = nullptr;
				bot->bNeedsRescan = true;
				return;
			}
		}

		FVector BotLoc = bot->LastUpdatedBotLocation;
		if (IsZeroVec(BotLoc))
			BotLoc = bot->Pawn->K2_GetActorLocation();
		bot->ClosestLootableLoc = TargetLootable->K2_GetActorLocation();
		float Dist = sqrtf(DistSqVec(BotLoc, bot->ClosestLootableLoc));

		FRotator Rot = GetMath()->FindLookAtRotation(BotLoc, bot->ClosestLootableLoc);
		bot->PC->SetControlRotation(Rot);
		bot->PC->K2_SetActorRotation(Rot, true);
		bot->LookAt(TargetLootable);

		float CurrentTime = GetStatics()->GetTimeSeconds(GetWorld());

		if (bot->LootTargetStartTime == 0.f)
		{
			bot->LootTargetStartTime = CurrentTime;
			bot->LastLootTargetDistance = Dist;
		}

		float Elapsed = CurrentTime - bot->LootTargetStartTime;
		if (Elapsed > 8.f && Dist > bot->LastLootTargetDistance - 100.f)
		{
			bot->Pawn->PawnStopFire(0);
			FRotator ZeroRot{};
			if (!bot->Pawn->K2_TeleportTo(bot->ClosestLootableLoc, ZeroRot))
			{
				FHitResult HitResult{};
				bot->Pawn->K2_SetActorLocation(bot->ClosestLootableLoc, false, &HitResult, true);
			}
			bot->LootTargetStartTime = 0.f;
			return;
		}

		if (Dist < 300.f)
			bot->LootTargetStartTime = 0.f;
		bot->LastLootTargetDistance = Dist;

		if (Dist < 300.f)
		{
			bot->PC->StopMovement();
			bot->Pawn->PawnStopFire(0);

			if (bot->ClosestLootableType == ELootableType::Pickup)
			{
				AFortPickup* Pickup = (AFortPickup*)TargetLootable;
				if (Pickup && !Pickup->bPickedUp && Pickup->PrimaryPickupItemEntry.ItemDefinition)
				{
					BotsBTService_InventoryManager InventoryManager;
					InventoryManager.TakePickup(bot, Pickup);
				}
				bot->NearestPickup = nullptr;
				bot->TargetLootable = nullptr;
				bot->TimeToNextAction = 0.f;
				bot->bNeedsRescan = true;
			}
			else if (bot->ClosestLootableType == ELootableType::Chest)
			{
				ABuildingContainer* Chest = (ABuildingContainer*)TargetLootable;
				if (!bot->TimeToNextAction)
				{
					bot->TimeToNextAction = CurrentTime;
					if (!bot->Pawn->bStartedInteractSearch)
					{
						bot->Pawn->bStartedInteractSearch = true;
						bot->Pawn->OnRep_StartedInteractSearch();
					}
				}
				else if (CurrentTime - bot->TimeToNextAction >= 1.5f)
				{
					if (Chest && !Chest->bAlreadySearched)
					{
						SpawnLoot(Chest);
						Chest->bAlreadySearched = true;
						Chest->OnRep_bAlreadySearched();
					}
					bot->Pawn->bStartedInteractSearch = false;
					bot->Pawn->OnRep_StartedInteractSearch();
					bot->TimeToNextAction = 0.f;
					bot->NearestChest = nullptr;
					bot->TargetLootable = nullptr;
					bot->bNeedsRescan = true;
				}
			}
			return;
		}

		bot->PC->MoveToActor(TargetLootable, 50, true, false, true, nullptr, true);
	}
};

class BotsBTService_Combat
{
public:
	void Tick(PlayerBot* bot)
	{
		if (!bot || !bot->Pawn || !bot->PC)
			return;

		float Now = GetStatics()->GetTimeSeconds(GetWorld());

		if (!bot->HasGun())
		{
			bot->Pawn->PawnStopFire(0);
			bot->BotState = EBotState::Looting;
			return;
		}

		if (!bot->NearestPlayerPawn)
		{
			bot->Pawn->PawnStopFire(0);
			return;
		}

		FVector BotLoc = bot->Pawn->K2_GetActorLocation();
		FVector TargetPos = bot->NearestPlayerPawn->K2_GetActorLocation();
		float Dist = GetMath()->Vector_Distance(BotLoc, TargetPos);
		bot->LastSeenTargetLoc = TargetPos;
		bot->CombatTargetLostTime = 0.f;

		// Heal during a fight when health is low, then go back to combat.
		if (!bot->bCombatHealing && bot->Pawn->GetHealth() <= 45.f && Now >= bot->NextCombatHealTime && !bot->ReloadDef)
		{
			BotsBTService_Healing HealingManager;
			if (HealingManager.CanHeal(bot, true))
			{
				bot->NextCombatHealTime = Now + 8.f;
				bot->bCombatHealing = true;
				bot->HealingStartTime = 0.f;
				bot->Pawn->PawnStopFire(0);
				bot->BotState = EBotState::Healing;
				return;
			}
		}

		BotsBTService_InventoryManager InventoryManager;

		if (bot->ReloadDef)
		{
			bot->Pawn->PawnStopFire(0);
			if (Now >= bot->ReloadEndTime)
			{
				FFortItemEntry* Entry = InventoryManager.FindItemEntry(bot->PC, bot->ReloadDef);
				if (Entry)
				{
					UFortWeaponRangedItemDefinition* RangedDef = (UFortWeaponRangedItemDefinition*)bot->ReloadDef;
					UFortItemDefinition* AmmoDef = RangedDef ? (UFortItemDefinition*)RangedDef->GetAmmoWorldItemDefinition_BP() : nullptr;
					FFortItemEntry* AmmoEntry = AmmoDef ? InventoryManager.FindItemEntry(bot->PC, AmmoDef) : nullptr;
					int Mag = GetAmmoForDef((UFortWeaponItemDefinition*)bot->ReloadDef);
					if (Mag <= 0)
						Mag = 30;
					int Needed = Mag - Entry->LoadedAmmo;
					if (Needed < 0)
						Needed = 0;
					int Available = AmmoEntry ? AmmoEntry->Count : 0;
					int ToLoad = Needed < Available ? Needed : Available;
					if (ToLoad > 0)
					{
						FGuid WeaponGuid = Entry->ItemGuid;
						Entry->LoadedAmmo += ToLoad;
						InventoryManager.Update(bot->PC, Entry);
						if (AmmoDef)
							InventoryManager.RemoveItem(bot->PC, AmmoDef, ToLoad);
						bot->Pawn->EquipWeaponDefinition((UFortWeaponItemDefinition*)bot->ReloadDef, WeaponGuid);
					}
				}
				bot->ReloadDef = nullptr;
				bot->NextShotTime = Now + 0.3f;
			}
		}

		AFortWeapon* Cur = bot->Pawn->CurrentWeapon;
		bool bCurRanged = Cur && Cur->WeaponData && Cur->WeaponData->IsA(UFortWeaponRangedItemDefinition::StaticClass());
		if (!bot->ReloadDef && (!bCurRanged || Cur->AmmoCount <= 0))
		{
			if (bot->EquipBestRanged(Dist, true))
			{
				if (bot->Pawn->CurrentWeapon != Cur)
					bot->NextShotTime = Now + 0.4f;
			}
			else
			{
				if (!bot->EquipBestRanged(Dist, false))
				{
					bot->Pawn->PawnStopFire(0);
					return;
				}
				AFortWeapon* EmptyW = bot->Pawn->CurrentWeapon;
				if (EmptyW && EmptyW->WeaponData && EmptyW->WeaponData->IsA(UFortWeaponRangedItemDefinition::StaticClass()))
				{
					FFortItemEntry* Entry = InventoryManager.FindItemEntry(bot->PC, EmptyW->WeaponData);
					UFortWeaponRangedItemDefinition* EmptyDef = (UFortWeaponRangedItemDefinition*)EmptyW->WeaponData;
					UFortItemDefinition* AmmoDef = EmptyDef ? (UFortItemDefinition*)EmptyDef->GetAmmoWorldItemDefinition_BP() : nullptr;
					FFortItemEntry* AmmoEntry = AmmoDef ? InventoryManager.FindItemEntry(bot->PC, AmmoDef) : nullptr;
					if (Entry && AmmoEntry && AmmoEntry->Count > 0)
					{
						bot->ReloadDef = EmptyW->WeaponData;
						bot->ReloadGuid = Entry->ItemGuid;
						bot->ReloadEndTime = Now + 1.5f;
					}
					bot->Pawn->PawnStopFire(0);
				}
			}
		}

		TargetPos = bot->NearestPlayerPawn->K2_GetActorLocation();
		bot->LookAt(bot->NearestPlayerPawn);

		if (!bot->PC->LineOfSightTo(bot->NearestPlayerPawn, BotLoc, true))
		{
			bot->Pawn->PawnStopFire(0);
			FRotator ChaseRot = GetMath()->FindLookAtRotation(BotLoc, TargetPos);
			bot->PC->SetControlRotation(ChaseRot);
			bot->PC->MoveToActor(bot->NearestPlayerPawn, 300, true, false, true, nullptr, true);
			return;
		}

		{
			float RandomXmod = GetMath()->RandomFloatInRange(-150.f, 150.f);
			float RandomYmod = GetMath()->RandomFloatInRange(-150.f, 150.f);
			float RandomZmod = GetMath()->RandomFloatInRange(-150.f, 150.f);

			FVector TargetPosMod{};
			TargetPosMod.X = TargetPos.X + RandomXmod;
			TargetPosMod.Y = TargetPos.Y + RandomYmod;
			TargetPosMod.Z = TargetPos.Z + RandomZmod;

			FRotator Rot = GetMath()->FindLookAtRotation(BotLoc, TargetPosMod);
			bot->PC->SetControlRotation(Rot);
			bot->PC->K2_SetActorRotation(Rot, true);

			if (GetMath()->RandomBoolWithWeight(0.001f))
			{
				FRotator ExactRot = GetMath()->FindLookAtRotation(BotLoc, TargetPos);
				bot->PC->SetControlRotation(ExactRot);
				bot->PC->K2_SetActorRotation(ExactRot, true);
			}

			if (!bot->Pawn->bIsCrouched && GetMath()->RandomBoolWithWeight(0.025f))
				bot->Pawn->Crouch(false);

			bot->ForceStrafe(true);

			float DistNow = GetMath()->Vector_Distance(BotLoc, TargetPos);
			if (DistNow < 1000.f)
			{
				FVector BackVector = GetMath()->NegateVector(bot->Pawn->GetActorForwardVector());
				bot->Pawn->AddMovementInput(BackVector, 1.1f, true);
			}

			if (!bot->bIsStressed)
			{
				bot->PC->MoveToActor(bot->NearestPlayerPawn, GetMath()->RandomFloatInRange(400.f, 1500.f), true, false, true, nullptr, true);
			}
			else
			{
				FVector BackVector = GetMath()->NegateVector(bot->Pawn->GetActorForwardVector());
				bot->Pawn->AddMovementInput(BackVector, 1.2f, true);
			}

			if (!bot->ReloadDef)
				bot->Pawn->PawnStartFire(0);
			else
				bot->Pawn->PawnStopFire(0);
		}
	}
};

static void CollectLists()
{
	if (bListsCollected)
		return;
	bListsCollected = true;

	for (int32 i = 0; i < UObject::GObjects->Num(); i++)
	{
		UObject* Obj = UObject::GObjects->GetByIndex(i);
		if (!Obj || !Obj->Class)
			continue;
		if (Obj->Class->DefaultObject == Obj)
			continue;

		std::string Name = Obj->GetName();
		if (Name.rfind("Default__", 0) == 0)
			continue;

		if (Obj->IsA(UAthenaCharacterItemDefinition::StaticClass()))
		{
			UAthenaCharacterItemDefinition* Char = (UAthenaCharacterItemDefinition*)Obj;
			if (Name.find("CID_") != std::string::npos && Name.find("NPC") == std::string::npos &&
				Name.find("VIP") == std::string::npos && Name.find("TBD") == std::string::npos &&
				Name.find("Dev") == std::string::npos && Name.find("Test") == std::string::npos &&
				Char->HeroDefinition && Char->HeroDefinition->Specializations.Num() > 0)
			{
				Characters.push_back(Char);
			}
		}
		else if (Obj->IsA(UAthenaPickaxeItemDefinition::StaticClass()))
		{
			UAthenaPickaxeItemDefinition* Pick = (UAthenaPickaxeItemDefinition*)Obj;
			if (Pick->WeaponDefinition && Name.find("NPC") == std::string::npos &&
				Name.find("Dev") == std::string::npos && Name.find("Test") == std::string::npos)
			{
				Pickaxes.push_back(Pick);
			}
		}
		else if (Obj->IsA(UAthenaBackpackItemDefinition::StaticClass()))
		{
			UAthenaBackpackItemDefinition* Bag = (UAthenaBackpackItemDefinition*)Obj;
			if (Name.find("NPC") == std::string::npos && Name.find("Dev") == std::string::npos && Name.find("Test") == std::string::npos)
				Backpacks.push_back(Bag);
		}
		else if (Obj->IsA(UAthenaGliderItemDefinition::StaticClass()))
		{
			UAthenaGliderItemDefinition* Glider = (UAthenaGliderItemDefinition*)Obj;
			if (Name.find("NPC") == std::string::npos && Name.find("Dev") == std::string::npos && Name.find("Test") == std::string::npos)
				Gliders.push_back(Glider);
		}
		else if (Obj->IsA(UAthenaSkyDiveContrailItemDefinition::StaticClass()))
		{
			UAthenaSkyDiveContrailItemDefinition* Contrail = (UAthenaSkyDiveContrailItemDefinition*)Obj;
			if (Name.find("NPC") == std::string::npos && Name.find("Dev") == std::string::npos && Name.find("Test") == std::string::npos)
				Contrails.push_back(Contrail);
		}
		else if (Obj->IsA(UAthenaDanceItemDefinition::StaticClass()))
		{
			UAthenaDanceItemDefinition* Dance = (UAthenaDanceItemDefinition*)Obj;
			if (Name.find("EID_") != std::string::npos && Name.find("NPC") == std::string::npos &&
				Name.find("Dev") == std::string::npos && Name.find("Test") == std::string::npos)
			{
				Dances.push_back(Dance);
			}
		}
	}

	// Starting ranged weapons: reuse the validated floor loot table so every bot can fight.
	if (SpawnWeapons.empty())
	{
		const char* TierNames[] = { "Loot_AthenaFloorLoot", "Loot_AthenaFloorLoot_Warmup" };
		for (int t = 0; t < 2; t++)
		{
			auto It = LootForTiers.find(TierNames[t]);
			if (It == LootForTiers.end())
				continue;
			for (size_t r = 0; r < It->second.size(); r++)
			{
				ItemRow& Row = It->second[r];
				if (!Row.Def || !Row.Def->IsA(UFortWeaponRangedItemDefinition::StaticClass()) || Row.LoadedAmmo <= 0)
					continue;
				bool bDup = false;
				for (size_t w = 0; w < SpawnWeapons.size(); w++)
				{
					if (SpawnWeapons[w].Def == (UFortWeaponRangedItemDefinition*)Row.Def)
					{
						bDup = true;
						break;
					}
				}
				if (!bDup)
				{
					SpawnWeaponEntry Entry{};
					Entry.Def = (UFortWeaponRangedItemDefinition*)Row.Def;
					Entry.LoadedAmmo = Row.LoadedAmmo;
					SpawnWeapons.push_back(Entry);
				}
			}
		}
	}
	if (SpawnWeapons.empty())
	{
		UFortWeaponRangedItemDefinition* Fallback = StaticLoadObject<UFortWeaponRangedItemDefinition>("/Game/Athena/Items/Weapons/WID_Assault_Auto_Athena_UC_Ore_T03.WID_Assault_Auto_Athena_UC_Ore_T03");
		int Ammo = Fallback ? GetAmmoForDef((UFortWeaponItemDefinition*)Fallback) : 0;
		if (!Fallback || Ammo <= 0)
		{
			Fallback = StaticLoadObject<UFortWeaponRangedItemDefinition>("/Game/Athena/Items/Weapons/WID_Assault_Auto_Athena_C_Ore_T02.WID_Assault_Auto_Athena_C_Ore_T02");
			Ammo = Fallback ? GetAmmoForDef((UFortWeaponItemDefinition*)Fallback) : 0;
		}
		if (Fallback && Ammo > 0)
		{
			SpawnWeaponEntry Entry{};
			Entry.Def = Fallback;
			Entry.LoadedAmmo = Ammo;
			SpawnWeapons.push_back(Entry);
		}
	}

	// Building items and default pickaxe.
	PickDef = StaticLoadObject<UFortWeaponMeleeItemDefinition>("/Game/Athena/Items/Weapons/WID_Harvest_Pickaxe_Athena_C_T01.WID_Harvest_Pickaxe_Athena_C_T01");
	Floor = StaticLoadObject<UFortBuildingItemDefinition>("/Game/Items/Weapons/BuildingTools/BuildingItemData_Floor.BuildingItemData_Floor");
	Roof = StaticLoadObject<UFortBuildingItemDefinition>("/Game/Items/Weapons/BuildingTools/BuildingItemData_RoofS.BuildingItemData_RoofS");
	Stair = StaticLoadObject<UFortBuildingItemDefinition>("/Game/Items/Weapons/BuildingTools/BuildingItemData_Stair_W.BuildingItemData_Stair_W");
	Wall = StaticLoadObject<UFortBuildingItemDefinition>("/Game/Items/Weapons/BuildingTools/BuildingItemData_Wall.BuildingItemData_Wall");
	EditTool = StaticLoadObject<UFortEditToolItemDefinition>("/Game/Items/Weapons/BuildingTools/EditTool.EditTool");

	// World actors.
	TArray<AActor*> Starts;
	GetStatics()->GetAllActorsOfClass(GetWorld(), AFortPlayerStartWarmup::StaticClass(), &Starts);
	for (int32 i = 0; i < Starts.Num(); i++)
	{
		if (Starts[i])
			PlayerStarts.push_back(Starts[i]);
	}
	Starts.FreeArray();

	TArray<AActor*> Foundations;
	GetStatics()->GetAllActorsOfClass(GetWorld(), ABuildingFoundation::StaticClass(), &Foundations);
	for (int32 i = 0; i < Foundations.Num(); i++)
	{
		if (Foundations[i])
			BuildingFoundations.push_back(Foundations[i]);
	}
	Foundations.FreeArray();

	Log("PlayerBots: Collected " + std::to_string(Characters.size()) + " characters, " +
		std::to_string(Pickaxes.size()) + " pickaxes, " + std::to_string(Dances.size()) + " dances, " +
		std::to_string(SpawnWeapons.size()) + " spawn weapons, " +
		std::to_string(PlayerStarts.size()) + " starts, " + std::to_string(BuildingFoundations.size()) + " foundations.");
}

static void RefreshLootCache(float CurrentTime)
{
	if (PlayerBotArray.empty())
	{
		bLootCacheReady = false;
		return;
	}

	if (bLootCacheReady && CurrentTime - LastLootCacheRefresh < 1.5f)
		return;

	LastLootCacheRefresh = CurrentTime;
	bLootCacheReady = true;
	CachedChests.clear();
	CachedPickups.clear();

	TArray<AActor*> ChestArray;
	GetStatics()->GetAllActorsOfClass(GetWorld(), ABuildingContainer::StaticClass(), &ChestArray);
	for (int32 i = 0; i < ChestArray.Num(); i++)
	{
		ABuildingContainer* Chest = (ABuildingContainer*)ChestArray[i];
		if (!Chest || Chest->IsActorBeingDestroyed() || Chest->bHidden || Chest->bAlreadySearched)
			continue;
		CachedChestInfo Info{};
		Info.Actor = Chest;
		Info.Location = Chest->K2_GetActorLocation();
		CachedChests.push_back(Info);
	}
	ChestArray.FreeArray();

	TArray<AActor*> PickupArray;
	GetStatics()->GetAllActorsOfClass(GetWorld(), AFortPickup::StaticClass(), &PickupArray);
	for (int32 i = 0; i < PickupArray.Num(); i++)
	{
		AFortPickup* Pickup = (AFortPickup*)PickupArray[i];
		if (!Pickup || Pickup->IsActorBeingDestroyed() || Pickup->bHidden || Pickup->bPickedUp)
			continue;
		if (!Pickup->PrimaryPickupItemEntry.ItemDefinition)
			continue;
		CachedPickupInfo Info{};
		Info.Actor = Pickup;
		Info.Location = Pickup->K2_GetActorLocation();
		CachedPickups.push_back(Info);
	}
	PickupArray.FreeArray();
}

static void TrimExcessBots(float CurrentTime)
{
	static float NextTrimTime = 0.f;
	if (CurrentTime < NextTrimTime)
		return;

	AFortGameModeAthena* GameMode = GetGameMode();
	if (!GameMode || !GameMode->ServerBotManager)
		return;

	bool HumanTeams[256] = {};
	for (int i = 0; i < GameMode->AlivePlayers.Num(); i++)
	{
		auto HPC = GameMode->AlivePlayers[i];
		if (HPC && HPC->PlayerState)
			HumanTeams[*(uint8*)(__int64(HPC->PlayerState) + 0xE60)] = true;
	}

	// First remove a bot that shares a team with a human, then remove any last bot.
	for (int Pass = 0; Pass < 2; Pass++)
	{
		for (int i = (int)PlayerBotArray.size() - 1; i >= 0; i--)
		{
			PlayerBot* Bot = PlayerBotArray[i];
			if (!Bot || !Bot->PlayerState || !Bot->PC)
				continue;
			if (Bot->Pawn && Bot->Pawn->IsDead())
				continue;

			uint8 Team = *(uint8*)(__int64(Bot->PlayerState) + 0xE60);
			if (Pass == 0 && !HumanTeams[Team])
				continue;

			GameMode->ServerBotManager->KillBots(false, false, Team, nullptr);
			NextTrimTime = CurrentTime + 0.2f;
			return;
		}
	}
}

static int GetNeededBotCount()
{
	AFortGameModeAthena* GameMode = GetGameMode();
	if (!GameMode)
		return 0;

	int Humans = GameMode->AlivePlayers.Num();
	int OursInAliveBots = 0;
	for (int i = 0; i < GameMode->AliveBots.Num(); i++)
	{
		AFortAthenaAIBotController* BotPC = GameMode->AliveBots[i];
		if (!BotPC)
			continue;
		for (size_t j = 0; j < PlayerBotControllers.size(); j++)
		{
			if (PlayerBotControllers[j] == BotPC)
			{
				OursInAliveBots++;
				break;
			}
		}
	}

	int OursNotInAlive = (int)PlayerBotArray.size() - OursInAliveBots;
	if (OursNotInAlive < 0)
		OursNotInAlive = 0;

	int Total = Humans + GameMode->AliveBots.Num() + OursNotInAlive;
	return TargetTotalPlayers - Total;
}

static void RefreshFoundationsIfEmpty()
{
	if (BuildingFoundations.size() > 0)
		return;

	TArray<AActor*> Foundations;
	GetStatics()->GetAllActorsOfClass(GetWorld(), ABuildingFoundation::StaticClass(), &Foundations);
	for (int32 i = 0; i < Foundations.Num(); i++)
	{
		if (Foundations[i])
			BuildingFoundations.push_back(Foundations[i]);
	}
	Foundations.FreeArray();

	if (PlayerStarts.size() == 0)
	{
		TArray<AActor*> Starts;
		GetStatics()->GetAllActorsOfClass(GetWorld(), AFortPlayerStartWarmup::StaticClass(), &Starts);
		for (int32 i = 0; i < Starts.Num(); i++)
		{
			if (Starts[i])
				PlayerStarts.push_back(Starts[i]);
		}
		Starts.FreeArray();
	}
}

static uint8 PickBotTeam()
{
	AFortGameModeAthena* GameMode = GetGameMode();
	if (!GameMode)
		return (uint8)NextBotTeam;

	bool Used[256] = {};
	for (int i = 0; i < GameMode->AlivePlayers.Num(); i++)
	{
		auto PC = GameMode->AlivePlayers[i];
		if (PC && PC->PlayerState)
			Used[*(uint8*)(__int64(PC->PlayerState) + 0xE60)] = true;
	}
	for (int i = 0; i < GameMode->AliveBots.Num(); i++)
	{
		auto PC = GameMode->AliveBots[i];
		if (PC && PC->PlayerState)
			Used[*(uint8*)(__int64(PC->PlayerState) + 0xE60)] = true;
	}

	int MinTeam = (int)FirstTeam;
	if (MinTeam < 3)
		MinTeam = 3;
	int MaxTeam = MinTeam + 99;
	if (MaxTeam > 254)
		MaxTeam = 254;

	int Start = (int)NextBotTeam;
	if (Start < MinTeam || Start > MaxTeam)
		Start = MaxTeam;

	int Count = MaxTeam - MinTeam + 1;
	int HighCount = MaxTeam - Start + 1;
	for (int step = 0; step < Count; step++)
	{
		// Search Start..MaxTeam upward, then wrap downward from Start-1.
		// This leaves the low teams (FirstTeam..) free for humans that join later.
		bool bDescending = step >= HighCount;
		int Team = bDescending ? (Start - 1 - (step - HighCount)) : (Start + step);
		if (!Used[Team])
		{
			if (bDescending)
				NextBotTeam = (Team - 1 < MinTeam) ? MaxTeam : Team - 1;
			else
				NextBotTeam = (Team + 1 > MaxTeam) ? MaxTeam : Team + 1;
			return (uint8)Team;
		}
	}

	uint8 Fallback = (uint8)NextBotTeam;
	NextBotTeam++;
	if (NextBotTeam > 240)
		NextBotTeam = 50;
	return Fallback;
}

// Small building actor classes used for bot defense building. They are not part of SDK.hpp.
class APBWA_S1_Solid_C : public ABuildingWall
{
public:
	static class UClass* StaticClass()
	{
		static class UClass* Clss = UObject::FindClassFast("PBWA_S1_Solid_C");
		return Clss;
	}
};

class APBWA_S1_StairW_C : public ABuildingStairs
{
public:
	static class UClass* StaticClass()
	{
		static class UClass* Clss = UObject::FindClassFast("PBWA_S1_StairW_C");
		return Clss;
	}
};

static void GiveBotLoadout(PlayerBot* Bot)
{
	if (!Bot || !Bot->PC || !Bot->PC->Inventory)
		return;

	static UFortWeaponItemDefinition* ShotgunDef = StaticLoadObject<UFortWeaponItemDefinition>("/Game/Athena/Items/Weapons/WID_Shotgun_Standard_Athena_UC_Ore_T03.WID_Shotgun_Standard_Athena_UC_Ore_T03");
	static UFortWeaponItemDefinition* RifleDef = StaticLoadObject<UFortWeaponItemDefinition>("/Game/Athena/Items/Weapons/WID_Assault_Auto_Athena_UC_Ore_T03.WID_Assault_Auto_Athena_UC_Ore_T03");
	static UFortWeaponItemDefinition* SmallShieldDef = StaticLoadObject<UFortWeaponItemDefinition>("/Game/Athena/Items/Consumables/ShieldSmall/Athena_ShieldSmall.Athena_ShieldSmall");
	static UFortWeaponItemDefinition* SlurpFishDef = StaticLoadObject<UFortWeaponItemDefinition>("/Game/Athena/Items/Consumables/Flopper/Effective/WID_Athena_Flopper_Effective.WID_Athena_Flopper_Effective");
	static UFortItemDefinition* WoodDef = StaticLoadObject<UFortItemDefinition>("/Game/Items/ResourcePickups/WoodItemData.WoodItemData");
	static UFortItemDefinition* StoneDef = StaticLoadObject<UFortItemDefinition>("/Game/Items/ResourcePickups/StoneItemData.StoneItemData");
	static UFortItemDefinition* MetalDef = StaticLoadObject<UFortItemDefinition>("/Game/Items/ResourcePickups/MetalItemData.MetalItemData");

	BotsBTService_InventoryManager InventoryManager;
	auto GiveWeapon = [&](UFortWeaponItemDefinition* Def, int AmmoCount)
	{
		if (!Def)
			return;
		if (!Bot->GetEntry((UFortItemDefinition*)Def))
			InventoryManager.GiveItem(Bot->PC, (UFortItemDefinition*)Def, 1, 0);
		UFortItemDefinition* AmmoDef = Def->GetAmmoWorldItemDefinition_BP();
		if (AmmoDef && AmmoDef != (UFortItemDefinition*)Def && !Bot->GetEntry(AmmoDef))
			InventoryManager.GiveItem(Bot->PC, AmmoDef, AmmoCount, 0);
	};

	GiveWeapon(ShotgunDef, 30);
	GiveWeapon(RifleDef, 120);

	if (SmallShieldDef && !Bot->GetEntry((UFortItemDefinition*)SmallShieldDef))
		InventoryManager.GiveItem(Bot->PC, (UFortItemDefinition*)SmallShieldDef, 6, 0);
	if (SlurpFishDef && !Bot->GetEntry((UFortItemDefinition*)SlurpFishDef))
		InventoryManager.GiveItem(Bot->PC, (UFortItemDefinition*)SlurpFishDef, 3, 0);
	if (WoodDef && !Bot->GetEntry(WoodDef))
		InventoryManager.GiveItem(Bot->PC, WoodDef, 300, 0);
	if (StoneDef && !Bot->GetEntry(StoneDef))
		InventoryManager.GiveItem(Bot->PC, StoneDef, 200, 0);
	if (MetalDef && !Bot->GetEntry(MetalDef))
		InventoryManager.GiveItem(Bot->PC, MetalDef, 150, 0);

	InventoryManager.Update(Bot->PC);
	Log("PlayerBots: Gave full loadout to bot");
}

static AFortPlayerControllerAthena* FindBotBuildSourcePC()
{
	AFortGameModeAthena* GameMode = GetGameMode();
	if (GameMode)
	{
		for (int i = 0; i < GameMode->AlivePlayers.Num(); i++)
		{
			AFortPlayerControllerAthena* PC = GameMode->AlivePlayers[i];
			if (PC && !PC->IsActorBeingDestroyed() && PC->WorldInventory && PC->PlayerState && !((AFortPlayerStateAthena*)PC->PlayerState)->bInAircraft)
				return PC;
		}
	}
	AFortGameStateAthena* GameState = GetGameState();
	if (GameState)
	{
		for (int i = 0; i < GameState->PlayerArray.Num(); i++)
		{
			AFortPlayerStateAthena* PS = Cast<AFortPlayerStateAthena>(GameState->PlayerArray[i]);
			if (!PS)
				continue;
			AActor* Owner = PS->GetOwner();
			if (!IsHumanController(Owner))
				continue;
			AFortPlayerControllerAthena* PC = (AFortPlayerControllerAthena*)Owner;
			if (!PC->IsActorBeingDestroyed() && PC->WorldInventory)
				return PC;
		}
	}
	return nullptr;
}

static const float BuildGridXY = 512.f;
static const float BuildGridZ = 384.f;

static void GetBuildCell(const FVector& Loc, int& OutX, int& OutY)
{
	OutX = (int)floorf(Loc.X / BuildGridXY);
	OutY = (int)floorf(Loc.Y / BuildGridXY);
}

static float GetSnappedBuildZ(const FVector& Loc)
{
	return floorf((Loc.Z + 8.f) / BuildGridZ) * BuildGridZ;
}

static bool BuildBotPiece(PlayerBot* Bot, UClass* PieceClass, FVector BuildLoc, FRotator BuildRot)
{
	if (!Bot || !Bot->Pawn || !Bot->PC || !Bot->PC->Inventory || !Bot->PlayerState || !PieceClass)
		return false;

	static UFortItemDefinition* WoodDef = StaticLoadObject<UFortItemDefinition>("/Game/Items/ResourcePickups/WoodItemData.WoodItemData");
	if (!WoodDef)
		return false;

	BotsBTService_InventoryManager InventoryManager;
	FFortItemEntry* WoodEntry = InventoryManager.FindItemEntry(Bot->PC, WoodDef);
	if (!WoodEntry || WoodEntry->Count < 10)
		return false;

	// InitializeKismetSpawnedBuildingActor needs a FortPlayerController; reuse a human PC even after that human dies so bots can keep building.
	AFortPlayerControllerAthena* SrcPC = FindBotBuildSourcePC();
	if (!SrcPC)
		return false;

	char a7 = 0;
	TArray<AActor*> BuildingsToRemove;
	if (CantBuild(GetWorld(), PieceClass, BuildLoc, BuildRot, 0, &BuildingsToRemove, &a7))
	{
		BuildingsToRemove.FreeArray();
		return false;
	}

	ABuildingSMActor* NewBuilding = SpawnActor<ABuildingSMActor>(PieceClass, BuildLoc, BuildRot, Bot->Pawn);
	if (!NewBuilding)
	{
		BuildingsToRemove.FreeArray();
		return false;
	}

	uint8 Team = *(uint8*)(__int64(Bot->PlayerState) + 0xE60);
	NewBuilding->bPlayerPlaced = true;
	NewBuilding->InitializeKismetSpawnedBuildingActor(NewBuilding, SrcPC, false);
	NewBuilding->TeamIndex = Team;
	NewBuilding->Team = EFortTeam(Team);

	for (int i = 0; i < BuildingsToRemove.Num(); i++)
	{
		if (BuildingsToRemove[i])
			BuildingsToRemove[i]->K2_DestroyActor();
	}
	BuildingsToRemove.FreeArray();
	InventoryManager.RemoveItem(Bot->PC, WoodDef, 10);
	return true;
}

static bool BuildWallInDirection(PlayerBot* Bot, int CX, int CY, int DX, int DY, float Z)
{
	if (!Bot || !Bot->Pawn || (DX == 0 && DY == 0))
		return false;
	FVector BuildLoc{};
	FRotator BuildRot{};
	if (DX != 0)
	{
		float BoundaryX = (DX > 0 ? (float)(CX + 1) : (float)CX) * BuildGridXY;
		BuildLoc = FVector(BoundaryX, ((float)CY + 0.5f) * BuildGridXY, Z);
		BuildRot.Yaw = DX > 0 ? 180.f : 0.f;
	}
	else
	{
		float BoundaryY = (DY > 0 ? (float)(CY + 1) : (float)CY) * BuildGridXY;
		BuildLoc = FVector(((float)CX + 0.5f) * BuildGridXY, BoundaryY, Z);
		BuildRot.Yaw = DY > 0 ? -90.f : 90.f;
	}
	return BuildBotPiece(Bot, APBWA_S1_Solid_C::StaticClass(), BuildLoc, BuildRot);
}

static bool BuildRampInDirection(PlayerBot* Bot, int CX, int CY, int DX, int DY, float Z)
{
	if (!Bot || !Bot->Pawn || (DX == 0 && DY == 0))
		return false;
	int TX = CX + DX;
	int TY = CY + DY;
	FVector BuildLoc(((float)TX + 0.5f) * BuildGridXY, ((float)TY + 0.5f) * BuildGridXY, Z);
	FRotator BuildRot{};
	BuildRot.Yaw = atan2f((float)DY, (float)DX) * 57.29578f;
	return BuildBotPiece(Bot, APBWA_S1_StairW_C::StaticClass(), BuildLoc, BuildRot);
}

static void GetCardinalDirection(const FVector& From, const FVector& To, int& OutX, int& OutY)
{
	float DX = To.X - From.X;
	float DY = To.Y - From.Y;
	OutX = 0;
	OutY = 0;
	if (fabsf(DX) >= fabsf(DY))
		OutX = DX >= 0.f ? 1 : -1;
	else
		OutY = DY >= 0.f ? 1 : -1;
	if (OutX == 0 && OutY == 0)
		OutX = 1;
}

static void TryBotBuildDefense(PlayerBot* Bot, APawn* Target)
{
	if (!Bot || !Bot->Pawn || !Bot->PC || !Bot->PC->Inventory || !Bot->PlayerState || !Target)
		return;

	float Now = GetStatics()->GetTimeSeconds(GetWorld());
	if (Now < Bot->NextBuildTime)
		return;

	static UFortItemDefinition* WoodDef = StaticLoadObject<UFortItemDefinition>("/Game/Items/ResourcePickups/WoodItemData.WoodItemData");
	if (!WoodDef)
		return;

	BotsBTService_InventoryManager InventoryManager;
	FFortItemEntry* WoodEntry = InventoryManager.FindItemEntry(Bot->PC, WoodDef);
	if (!WoodEntry || WoodEntry->Count < 10)
	{
		Bot->NextBuildTime = Now + 1.0f;
		return;
	}

	FVector BotLoc = Bot->Pawn->K2_GetActorLocation();
	FVector TargetLoc = Target->K2_GetActorLocation();
	int CX = 0, CY = 0;
	GetBuildCell(BotLoc, CX, CY);
	int Step = Bot->BuildPlanStep % 5;
	if (Step == 0)
	{
		GetCardinalDirection(BotLoc, TargetLoc, Bot->BuildAnchorDirX, Bot->BuildAnchorDirY);
		Bot->BuildAnchorCellX = CX;
		Bot->BuildAnchorCellY = CY;
		Bot->BuildAnchorZ = GetSnappedBuildZ(BotLoc);
	}
	int AX = Bot->BuildAnchorCellX;
	int AY = Bot->BuildAnchorCellY;
	float Z = Bot->BuildAnchorZ;
	bool bBuilt = false;
	if (Step == 4)
	{
		bBuilt = BuildRampInDirection(Bot, AX, AY, Bot->BuildAnchorDirX, Bot->BuildAnchorDirY, Z);
	}
	else
	{
		int DX = Bot->BuildAnchorDirX, DY = Bot->BuildAnchorDirY;
		int Rotations = Step == 0 ? 0 : (Step == 1 ? 1 : (Step == 2 ? 3 : 2));
		for (int r = 0; r < Rotations; r++)
		{
			int TX = DX;
			DX = -DY;
			DY = TX;
		}
		bBuilt = BuildWallInDirection(Bot, AX, AY, DX, DY, Z);
	}
	Bot->BuildPlanStep = (Step + 1) % 5;
	Bot->NextBuildTime = Now + (bBuilt ? 1.0f : 0.4f);
}

static void TryBotBuildRamp(PlayerBot* Bot, FVector TowardLoc)
{
	if (!Bot || !Bot->Pawn || !Bot->PC || !Bot->PC->Inventory || !Bot->PlayerState)
		return;
	float Now = GetStatics()->GetTimeSeconds(GetWorld());
	if (Now < Bot->NextBuildTime)
		return;
	static UFortItemDefinition* WoodDef = StaticLoadObject<UFortItemDefinition>("/Game/Items/ResourcePickups/WoodItemData.WoodItemData");
	if (!WoodDef)
		return;
	BotsBTService_InventoryManager InventoryManager;
	FFortItemEntry* WoodEntry = InventoryManager.FindItemEntry(Bot->PC, WoodDef);
	if (!WoodEntry || WoodEntry->Count < 10)
		return;

	FVector BotLoc = Bot->Pawn->K2_GetActorLocation();
	int FX = 0, FY = 0;
	GetCardinalDirection(BotLoc, TowardLoc, FX, FY);
	int CX = 0, CY = 0;
	GetBuildCell(BotLoc, CX, CY);
	float Z = GetSnappedBuildZ(BotLoc);
	if (BuildRampInDirection(Bot, CX, CY, FX, FY, Z))
		Bot->NextBuildTime = Now + 1.2f;
	else
		Bot->NextBuildTime = Now + 0.8f;
}

static bool SpawnOneBot()
{
	CollectLists();
	RefreshFoundationsIfEmpty();

	AFortGameModeAthena* GameMode = GetGameMode();
	AFortGameStateAthena* GameState = GetGameState();
	if (!GameMode || !GameState || !GameMode->ServerBotManager || BuildingFoundations.size() == 0 && PlayerStarts.size() == 0)
		return false;

	static UBehaviorTree* PhoebeBehaviorTree = nullptr;
	static UClass* PhoebePawnClass = nullptr;
	static bool bStaticsLoaded = false;
	if (!bStaticsLoaded)
	{
		bStaticsLoaded = true;
		PhoebeBehaviorTree = StaticLoadObject<UBehaviorTree>("/Game/Athena/AI/Phoebe/BehaviorTrees/BT_Phoebe.BT_Phoebe");
		if (!PhoebeBehaviorTree)
			PhoebeBehaviorTree = StaticLoadObject<UBehaviorTree>("/Game/Athena/AI/Phoebe/BehaviorTrees/BT_Phoebe.BT_Phoebe_C");
		PhoebePawnClass = StaticLoadObject<UClass>("/Game/Athena/AI/Phoebe/BP_PlayerPawn_Athena_Phoebe.BP_PlayerPawn_Athena_Phoebe_C");
	}

	UFortAthenaAIBotCustomizationData* FallbackHDP = StaticLoadObject<UFortAthenaAIBotCustomizationData>("/Game/Athena/AI/MANG/BotData/BotData_MANG_POI_HDP.BotData_MANG_POI_HDP");
	if (!PhoebeBehaviorTree && FallbackHDP)
		PhoebeBehaviorTree = FallbackHDP->BehaviorTree;
	if (!PhoebeBehaviorTree)
	{
		Log("PlayerBots: Failed to load Phoebe behavior tree");
		return false;
	}

	UFortAthenaAIBotCustomizationData* BotData = (UFortAthenaAIBotCustomizationData*)GetStatics()->SpawnObject(UFortAthenaAIBotCustomizationData::StaticClass(), GameMode);
	if (!BotData)
		return false;

	UFortAthenaAIBotCharacterCustomization* BotCustomization = (UFortAthenaAIBotCharacterCustomization*)GetStatics()->SpawnObject(UFortAthenaAIBotCharacterCustomization::StaticClass(), BotData);
	UFortAthenaAIBotInventoryItems* StartupInventory = (UFortAthenaAIBotInventoryItems*)GetStatics()->SpawnObject(UFortAthenaAIBotInventoryItems::StaticClass(), BotData);
	if (!BotCustomization || !StartupInventory)
		return false;

	BotData->BehaviorTree = PhoebeBehaviorTree;
	BotData->bOverrideBehaviorTree = true;
	BotData->bOverrideCharacterCustomization = true;
	BotData->bOverrideDBNOPlayStyle = true;
	BotData->bOverrideSkillLevel = true;
	BotData->bOverrideSkillSets = false;
	BotData->bOverrideStartupInventory = true;
	BotData->PawnClass = PhoebePawnClass ? PhoebePawnClass : (FallbackHDP ? FallbackHDP->PawnClass.Get() : nullptr);
	if (!BotData->PawnClass.Get())
	{
		Log("PlayerBots: No pawn class");
		return false;
	}
	BotData->CharacterCustomization = BotCustomization;
	BotData->DBNOPlayStyle = EDBNOPlayStyle::Default;
	BotData->SkillLevel = 1.f;
	BotData->StartupInventory = StartupInventory;

	// Random cosmetics.
	UAthenaCharacterItemDefinition* ChosenCharacter = nullptr;
	if (Characters.size() > 0)
		ChosenCharacter = Characters[GetMath()->RandomIntegerInRange(0, (int)Characters.size() - 1)];
	else if (FallbackHDP && FallbackHDP->CharacterCustomization)
	{
		BotCustomization->CustomizationLoadout = FallbackHDP->CharacterCustomization->CustomizationLoadout;
		ChosenCharacter = BotCustomization->CustomizationLoadout.Character;
	}
	if (!ChosenCharacter)
	{
		Log("PlayerBots: No character found");
		return false;
	}
	BotCustomization->CustomizationLoadout.Character = ChosenCharacter;

	if (Pickaxes.size() > 0)
		BotCustomization->CustomizationLoadout.Pickaxe = Pickaxes[GetMath()->RandomIntegerInRange(0, (int)Pickaxes.size() - 1)];
	if (Backpacks.size() > 0 && GetMath()->RandomBoolWithWeight(0.65f))
		BotCustomization->CustomizationLoadout.Backpack = Backpacks[GetMath()->RandomIntegerInRange(0, (int)Backpacks.size() - 1)];
	if (Gliders.size() > 0)
		BotCustomization->CustomizationLoadout.Glider = Gliders[GetMath()->RandomIntegerInRange(0, (int)Gliders.size() - 1)];
	if (Contrails.size() > 0)
		BotCustomization->CustomizationLoadout.SkyDiveContrail = Contrails[GetMath()->RandomIntegerInRange(0, (int)Contrails.size() - 1)];

	if (Dances.size() > 0)
	{
		int MaxDances = Dances.size() > 30 ? 30 : (int)Dances.size();
		for (int i = 0; i < MaxDances; i++)
		{
			int Idx = GetMath()->RandomIntegerInRange(0, (int)Dances.size() - 1);
			if (Dances[Idx])
				BotCustomization->CustomizationLoadout.Dances.Add(Dances[Idx]);
		}
		if (BotCustomization->CustomizationLoadout.Dances.Num() == 0 && Dances[0])
			BotCustomization->CustomizationLoadout.Dances.Add(Dances[0]);
	}

	// Startup inventory: pickaxe + building items.
	UFortWeaponMeleeItemDefinition* ChosenPickDef = PickDef;
	if (Pickaxes.size() > 0)
	{
		UAthenaPickaxeItemDefinition* Pick = Pickaxes[GetMath()->RandomIntegerInRange(0, (int)Pickaxes.size() - 1)];
		if (Pick && Pick->WeaponDefinition)
			ChosenPickDef = Pick->WeaponDefinition;
	}
	UFortItemDefinition* StartItem = ChosenPickDef;
	if (StartItem) StartupInventory->Items.Add(StartItem);
	StartItem = Floor;
	if (StartItem) StartupInventory->Items.Add(StartItem);
	StartItem = Roof;
	if (StartItem) StartupInventory->Items.Add(StartItem);
	StartItem = Stair;
	if (StartItem) StartupInventory->Items.Add(StartItem);
	StartItem = Wall;
	if (StartItem) StartupInventory->Items.Add(StartItem);
	StartItem = EditTool;
	if (StartItem) StartupInventory->Items.Add(StartItem);

	AActor* SpawnLocator = nullptr;
	if (PlayerStarts.size() > 0)
	{
		int StartIdx = SpawnedBots % (int)PlayerStarts.size();
		SpawnLocator = PlayerStarts[StartIdx];
	}
	if (!SpawnLocator)
	{
		Log("PlayerBots: No spawn start found");
		return false;
	}

	FVector SpawnLoc = SpawnLocator->K2_GetActorLocation();
	FRotator SpawnRot = SpawnLocator->K2_GetActorRotation();

	// Pick the team once so runtime squad id and PlayerState team match.
	uint8 TeamIndex = PickBotTeam();

	FFortAthenaAIBotRunTimeCustomizationData RuntimeData{};
	RuntimeData.CustomSquadId = TeamIndex;
	RuntimeData.bHasCustomSquadId = true;

	bSpawningPlayerBot = true;
	AFortPlayerPawnAthena* Pawn = SpawnBot(GameMode->ServerBotManager, SpawnLoc, SpawnRot, BotData, RuntimeData);
	bSpawningPlayerBot = false;

	if (!Pawn)
	{
		Log("PlayerBots: SpawnBot returned null");
		return false;
	}

	AFortAthenaAIBotController* PC = (AFortAthenaAIBotController*)Pawn->Controller;
	if (!PC)
	{
		Log("PlayerBots: Controller null");
		return false;
	}

	AFortPlayerStateAthena* PlayerState = (AFortPlayerStateAthena*)PC->PlayerState;
	if (!PlayerState)
	{
		Log("PlayerBots: PlayerState null");
		return false;
	}

	// Cosmetics and pawn parts were applied inside the SpawnBot wrapper.
	// Do not call PlayerState->OnRep_CharacterData() for bots: it crashes the 12.41 client.

	// Name.
	if (InitialBotDisplayNames.empty())
		InitialBotDisplayNames = BotDisplayNames;
	if (BotDisplayNames.empty())
		BotDisplayNames = InitialBotDisplayNames;
	if (!BotDisplayNames.empty())
	{
		int randomIndex = rand() % (int)BotDisplayNames.size();
		std::string rdName = BotDisplayNames[randomIndex];
		BotDisplayNames.erase(BotDisplayNames.begin() + randomIndex);

		int size_needed = MultiByteToWideChar(CP_UTF8, 0, rdName.c_str(), (int)rdName.size(), NULL, 0);
		std::wstring wideString(size_needed, 0);
		MultiByteToWideChar(CP_UTF8, 0, rdName.c_str(), (int)rdName.size(), &wideString[0], size_needed);
		FString CVName(wideString.c_str());
		GameMode->ChangeName(PC, CVName, true);
		PlayerState->OnRep_PlayerName();
		Log("PlayerBots: Name set");
	}

	*(uint8*)(__int64(PlayerState) + 0xE60) = TeamIndex;
	uint8 SquadId = TeamIndex >= FirstTeam ? TeamIndex - FirstTeam : TeamIndex;
	*(uint8*)(__int64(PlayerState) + 0xFDC) = SquadId;

	PlayerState->OnRep_SquadId();
	PlayerState->OnRep_TeamIndex(0);
	PlayerState->OnRep_PlayerTeam();
	PlayerState->OnRep_PlayerTeamPrivate();

	FGameMemberInfo Member{ -1, -1, -1 };
	Member.TeamIndex = TeamIndex;
	Member.SquadId = SquadId;
	Member.MemberUniqueId = *(FUniqueNetIdRepl*)(__int64(PlayerState) + 0x248);
	GameState->GameMemberInfoArray.Members.Add(Member);
	GameState->GameMemberInfoArray.MarkItemDirty(Member);
	EnsureBotRegistered((AController*)PC);
	Log("PlayerBots: Team set");

	// Movement / combat setup. The bot manager sets up the behavior tree.
	Pawn->SetMaxHealth(100.f);
	Pawn->SetMaxShield(100.f);
	Pawn->SetHealth(100.f);
	Pawn->SetShield(0.f);

	PlayerBot* Bot = new PlayerBot(Pawn, PC, PlayerState);
	Bot->DropIndex = SpawnedBots;
	PlayerBotControllers.push_back(PC);
	if (PC->Inventory)
	{
		for (int i = 0; i < StartupInventory->Items.Num(); i++)
		{
			UFortItemDefinition* Item = StartupInventory->Items[i];
			if (Item)
				Bot->GiveItem(Item, 1, 0);
		}
		Bot->EquipPickaxe();
	}
	else
	{
		Log("PlayerBots: Inventory missing after spawn");
	}

	SpawnedBots++;
	Log("PlayerBots: Spawned bot " + PlayerState->GetName() + " team " + std::to_string((int)TeamIndex));
	return true;
}

static void TickBots()
{
	AFortGameModeAthena* GameMode = GetGameMode();
	AFortGameStateAthena* GameState = GetGameState();
	if (!GameMode || !GameState)
		return;

	float CacheTime = GetStatics()->GetTimeSeconds(GetWorld());
	RefreshLootCache(CacheTime);

	for (size_t BotIdx = 0; BotIdx < PlayerBotArray.size();)
	{
		PlayerBot* Bot = PlayerBotArray[BotIdx];
		if (!Bot || !Bot->PC || !Bot->Pawn || !Bot->PlayerState)
		{
			if (Bot && Bot->PC)
			{
				for (int i = 0; i < (int)PlayerBotControllers.size(); i++)
				{
					if (PlayerBotControllers[i] == Bot->PC)
					{
						PlayerBotControllers.erase(PlayerBotControllers.begin() + i);
						break;
					}
				}
			}
			MarkMatchEliminationPending();
			SyncMatchCounts();
			delete Bot;
			PlayerBotArray.erase(PlayerBotArray.begin() + BotIdx);
			continue;
		}

		if (Bot->Pawn->IsActorBeingDestroyed() || Bot->PC->IsActorBeingDestroyed() || Bot->PlayerState->IsActorBeingDestroyed() || Bot->PlayerState->IsPlayerDead() || Bot->Pawn->IsDead())
		{
			// Report the elimination (kill count, kill feed, DeathInfo) before cleanup.
			if (!Bot->PlayerState->DeathInfo.bInitialized || !Bot->PlayerState->DeathInfo.FinisherOrDowner)
			{
				AFortPlayerStateAthena* KillerState = nullptr;
				AActor* Finisher = Bot->PlayerState->DeathInfo.FinisherOrDowner;
				if (Finisher)
				{
					if (Finisher->IsA(AFortPlayerStateAthena::StaticClass()))
						KillerState = (AFortPlayerStateAthena*)Finisher;
					else if (Finisher->IsA(AFortPawn::StaticClass()))
						KillerState = (AFortPlayerStateAthena*)((APawn*)Finisher)->PlayerState;
				}
				if (KillerState && KillerState != Bot->PlayerState)
					ReportBotElimination(Bot->PlayerState, (AFortPawn*)Bot->Pawn, KillerState);
			}

			for (int i = 0; i < GameMode->AliveBots.Num(); i++)
			{
				if (GameMode->AliveBots[i] == Bot->PC)
				{
					GameMode->AliveBots.RemoveSingle(i);
					break;
				}
			}
			MarkMatchEliminationPending();
			SyncMatchCounts();

			if (!Bot->PC->IsActorBeingDestroyed() && Bot->PC->Inventory)
			{
				for (int i = 0; i < Bot->PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
				{
					FFortItemEntry ItemEntry = Bot->PC->Inventory->Inventory.ReplicatedEntries[i];
					UFortItemDefinition* ItemDef = ItemEntry.ItemDefinition;
					if (!ItemDef)
						continue;
					if (ItemDef->IsA(UFortWeaponMeleeItemDefinition::StaticClass()) || ItemDef->IsA(UFortEditToolItemDefinition::StaticClass()) ||
						ItemDef->IsA(UFortBuildingItemDefinition::StaticClass()) || ItemDef->IsA(UFortResourceItemDefinition::StaticClass()))
						continue;
					if (!((UFortWorldItemDefinition*)ItemDef)->bCanBeDropped)
						continue;
					SpawnPickup(Bot->LastUpdatedBotLocation, ItemDef, ItemEntry.Count, ItemEntry.LoadedAmmo, EFortPickupSourceTypeFlag::Other, EFortPickupSpawnSource::PlayerElimination);
				}
			}

			for (int i = 0; i < (int)PlayerBotControllers.size(); i++)
			{
				if (PlayerBotControllers[i] == Bot->PC)
				{
					PlayerBotControllers.erase(PlayerBotControllers.begin() + i);
					break;
				}
			}
			delete Bot;
			PlayerBotArray.erase(PlayerBotArray.begin() + BotIdx);
			continue;
		}

		if (GameState->GamePhase <= EAthenaGamePhase::Warmup)
		{
			if (Bot->tick_counter <= 150)
			{
				Bot->tick_counter++;
				BotIdx++;
				continue;
			}
		}

		if (Bot->bPauseTicking)
		{
			BotIdx++;
			continue;
		}

		BotsBTService_AIEvaluator AIEvaluator;
		AIEvaluator.Tick(Bot);

		if (GameState->GamePhase == EAthenaGamePhase::Warmup)
		{
			Bot->BotState = EBotState::Warmup;
			if (Bot->WarmupChoice == EBotWarmupChoice::MAX)
				Bot->WarmupChoice = AIEvaluator.PickWarmupChoice();
			BotsBTService_Warmup WarmupService;
			WarmupService.Tick(Bot);
		}
		else if ((GameState->GamePhase == EAthenaGamePhase::Aircraft && !Bot->bHasJumpedFromBus) || Bot->BotState == EBotState::Bus || Bot->BotState == EBotState::PreBus)
		{
			if (GameState->GamePhase == EAthenaGamePhase::Aircraft)
			{
				if (GameState->GamePhaseStep == EAthenaGamePhaseStep::BusFlying)
					Bot->BotState = EBotState::Bus;
				else
					Bot->BotState = EBotState::PreBus;
			}

			if (BuildingFoundations.size() == 0)
				RefreshFoundationsIfEmpty();
			BotsBTService_AIDropZone DropZoneService;
			DropZoneService.Tick(Bot);
		}
		else if (Bot->BotState == EBotState::Skydiving || Bot->BotState == EBotState::Gliding)
		{
			BotsBTService_AIDropZone DropZoneService;
			DropZoneService.Tick(Bot);
		}
		else if (Bot->BotState == EBotState::Landed)
		{
			if (!Bot->bSpawnWeaponGiven)
			{
				Bot->bSpawnWeaponGiven = true;
				GiveBotLoadout(Bot);
			}
			Bot->BotState = EBotState::Looting;
			Bot->bNeedsRescan = true;
		}
		else if (Bot->BotState == EBotState::Looting)
		{
			BotsBTService_Loot LootService;
			LootService.Tick(Bot);
			float NowStuck = GetStatics()->GetTimeSeconds(GetWorld());
			if (Bot->LastStuckCheckTime == 0.f)
			{
				Bot->LastStuckCheckTime = NowStuck;
				Bot->LastStuckCheckLoc = Bot->LastUpdatedBotLocation;
			}
			else if (NowStuck - Bot->LastStuckCheckTime > 1.2f)
			{
				if (Bot->TargetLootable && !IsZeroVec(Bot->LastUpdatedBotLocation) &&
					GetMath()->Vector_Distance(Bot->LastStuckCheckLoc, Bot->LastUpdatedBotLocation) < 45.f &&
					GetMath()->Vector_Distance(Bot->LastUpdatedBotLocation, Bot->ClosestLootableLoc) > 350.f)
				{
					TryBotBuildRamp(Bot, Bot->ClosestLootableLoc);
				}
				Bot->LastStuckCheckLoc = Bot->LastUpdatedBotLocation;
				Bot->LastStuckCheckTime = NowStuck;
			}
			if (Bot->HasGun() && Bot->NearestPlayerPawn && (Bot->bPotentiallyUnderAttack || Bot->NearestPlayerDist < EngageRange))
				Bot->BotState = EBotState::Combat;
			else if (!Bot->bIsInSafeZone)
				Bot->BotState = EBotState::MovingToSafeZone;
		}
		else if (Bot->BotState == EBotState::MovingToSafeZone)
		{
			Bot->Pawn->PawnStopFire(0);
			FVector BotLoc = Bot->Pawn->K2_GetActorLocation();
			if (Bot->NearestPlayerPawn)
			{
				float Dist = GetMath()->Vector_Distance(BotLoc, Bot->NearestPlayerPawn->K2_GetActorLocation());
				if (Dist < 8000.f && Bot->HasGun() && Bot->PC->LineOfSightTo(Bot->NearestPlayerPawn, BotLoc, true))
					Bot->BotState = EBotState::Combat;
			}

			if (Bot->bIsInSafeZone)
				Bot->BotState = EBotState::Looting;

			if (Bot->BotState == EBotState::MovingToSafeZone && GameState->SafeZoneIndicator)
			{
				FVector TargetLoc = GameState->SafeZoneIndicator->NextCenter;
				if (IsZeroVec(TargetLoc))
				{
					Bot->BotState = EBotState::Looting;
					Bot->tick_counter++;
					BotIdx++;
					continue;
				}
				float TargetRadius = GameState->SafeZoneIndicator->NextRadius;
				float CurrentTime = GetStatics()->GetTimeSeconds(GetWorld());
				float DistToZone = GetMath()->Vector_Distance(Bot->LastUpdatedBotLocation, TargetLoc);

				FVector BotLocNow = Bot->Pawn->K2_GetActorLocation();
				FRotator LookAtZone = GetMath()->FindLookAtRotation(BotLocNow, TargetLoc);
				Bot->PC->SetControlRotation(LookAtZone);
				Bot->PC->K2_SetActorRotation(LookAtZone, true);

				if (Bot->ZoneTargetStartTime == 0.f)
				{
					Bot->ZoneTargetStartTime = CurrentTime;
					Bot->LastZoneTargetDistance = DistToZone;
				}

				float Elapsed = CurrentTime - Bot->ZoneTargetStartTime;
				if (Elapsed > 10.f && DistToZone > Bot->LastZoneTargetDistance - 100.f)
				{
					Bot->Pawn->PawnStopFire(0);
					if (GetMath()->RandomBool())
						Bot->LaunchIntoAir();
					Bot->ZoneTargetStartTime = 0.f;
				}
				else
				{
					if (DistToZone <= TargetRadius + 150.f)
						Bot->ZoneTargetStartTime = 0.f;
					Bot->LastZoneTargetDistance = DistToZone;
					FVector Dest = TargetLoc;
					Bot->PC->MoveToLocation(Dest, TargetRadius, true, false, false, true, nullptr, true);
				}
			}
		}
		else if (Bot->BotState == EBotState::Combat)
		{
			float Now = GetStatics()->GetTimeSeconds(GetWorld());
			if (!Bot->NearestPlayerPawn)
			{
				Bot->NearestPlayerPawn = Bot->GetNearestPawn();
				if (Bot->NearestPlayerPawn && Bot->NearestPlayerDist < DisengageRange)
					Bot->CombatTargetLostTime = 0.f;
			}
			if (!Bot->NearestPlayerPawn)
			{
				Bot->Pawn->PawnStopFire(0);
				if (Bot->CombatTargetLostTime == 0.f && !IsZeroVec(Bot->LastSeenTargetLoc))
					Bot->CombatTargetLostTime = Now;
				if (Bot->CombatTargetLostTime != 0.f && Now - Bot->CombatTargetLostTime < 8.f && !IsZeroVec(Bot->LastSeenTargetLoc))
				{
					FVector ChaseLoc = Bot->LastSeenTargetLoc;
					FRotator ChaseRot = GetMath()->FindLookAtRotation(Bot->LastUpdatedBotLocation, ChaseLoc);
					ChaseRot.Pitch = 0.f;
					Bot->PC->SetControlRotation(ChaseRot);
					Bot->PC->MoveToLocation(ChaseLoc, 150.f, true, true, true, true, nullptr, true);
				}
				else
				{
					Bot->CombatTargetLostTime = 0.f;
					Bot->LastSeenTargetLoc = FVector();
					Bot->BotState = EBotState::MovingToSafeZone;
				}
			}
			else
			{
				Bot->CombatTargetLostTime = 0.f;
				Bot->LastSeenTargetLoc = Bot->NearestPlayerPawn->K2_GetActorLocation();
				if (Bot->NearestPlayerDist >= DisengageRange)
				{
					Bot->Pawn->PawnStopFire(0);
					Bot->BotState = EBotState::MovingToSafeZone;
				}
				else if (!Bot->HasGun())
				{
					Bot->Pawn->PawnStopFire(0);
					Bot->BotState = EBotState::Looting;
				}
				else
				{
					if (Bot->bPotentiallyUnderAttack && Bot->NearestPlayerDist < 4500.f && Bot->NearestPlayerPawn)
						TryBotBuildDefense(Bot, Bot->NearestPlayerPawn);
					BotsBTService_Combat CombatService;
					CombatService.Tick(Bot);
				}
			}
		}
		else if (Bot->BotState == EBotState::Healing)
		{
			if (Bot->bPotentiallyUnderAttack && !Bot->bCombatHealing)
			{
				Bot->Pawn->PawnStopFire(0);
				Bot->HealingStartTime = 0.f;
				Bot->BotState = Bot->HasGun() ? EBotState::Combat : EBotState::Looting;
			}
			if (Bot->BotState == EBotState::Healing)
			{
				BotsBTService_Healing HealingManager;
				HealingManager.StartHealing(Bot);
			}
		}

		Bot->tick_counter++;
		BotIdx++;
	}
}

static void Tick(bool bHasClients)
{
	AFortGameStateAthena* GameState = GetGameState();
	AFortGameModeAthena* GameMode = GetGameMode();
	if (!GameState || !GameMode)
		return;

	if (bHasClients)
	{
		int Needed = GetNeededBotCount();
		float CurrentTime = GetStatics()->GetTimeSeconds(GetWorld());
		if (GameState->GamePhase == EAthenaGamePhase::Warmup)
		{
			if (Needed > 0)
			{
				float Remaining = GameState->WarmupCountdownEndTime - CurrentTime;
				if (Remaining > 1.5f && CurrentTime >= NextSpawnTime)
				{
					if (SpawnOneBot())
						NextSpawnTime = CurrentTime + BotSpawnInterval;
					else
						NextSpawnTime = CurrentTime + 0.5f;
				}
			}
			else if (Needed == 0)
			{
				static bool bLoggedFull = false;
				if (!bLoggedFull)
				{
					bLoggedFull = true;
					Log("PlayerBots: Total players and bots reached " + std::to_string(TargetTotalPlayers));
				}
			}
		}
		if (Needed < 0)
			TrimExcessBots(CurrentTime);
	}

	TickBots();
}

}
