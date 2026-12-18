#pragma once
#include "ue.h"
#include <intrin.h>
#include <cfloat>

vector<class Bot*> Bots{};
static bool bSpawningPlayerBot = false;

class Bot;
enum EBossId
{
	BOSS_DEADPOOL = 0,
	BOSS_MEOWSCLES,
	BOSS_MIDAS,
	BOSS_SKYE,
	BOSS_TNTINA,
	BOSS_COUNT
};
static bool BossSpawnedOnce[BOSS_COUNT] = {};
static bool BossBodyguardsSpawned[BOSS_COUNT] = {};
static int BossSpawnAttempts[BOSS_COUNT] = {};
static Bot* BossBotPtr[BOSS_COUNT] = {};
static AFortGameStateAthena* BossSpawnGameState = nullptr;
static bool bBossSpawnsFinished = false;
static bool bSpawningManagedBoss = false;
static int ManagedBossSpawnIndex = -1;
static bool bSpawningBossBodyguard = false;
static int ManagedBodyguardBossIndex = -1;
static const int BossTeamBase = 241;
static UFortAthenaAIBotCustomizationData* BossBotDataCache[BOSS_COUNT] = {};
static UFortAthenaAIBotCustomizationData* HenchmanBotDataCache = nullptr;
static float NextBossBodyguardAttemptTime = 0.f;
static bool BossKeycardDropped[BOSS_COUNT] = {};
static FGameplayTag BossKeycardTags[5] = {};
static bool bKeycardScanComplete = false;
static const char* BossName(int Idx);

// AI aim tuning. Edit these values to make bots easier or harder.
static float BotMinReactionTime = 0.7f;   // seconds before a bot takes its first shot on a new target
static float BotMaxReactionTime = 1.4f;
static float BotMinShotDelay = 0.35f;     // minimum seconds between shots
static float BotMaxShotDelay = 0.75f;     // maximum seconds between shots
static float BotNormalSpread = 14.0f;     // aim error in degrees for most shots
static float BotGoodShotChance = 0.2f;    // chance a shot gets the smaller error
static float BotGoodShotSpread = 3.0f;    // aim error in degrees for a good shot

static int BossKeycardSlot(int BossIndex)
{
	switch (BossIndex)
	{
	case BOSS_DEADPOOL: return 0;
	case BOSS_MEOWSCLES: return 0;
	case BOSS_MIDAS: return 3;
	case BOSS_SKYE: return 2;
	case BOSS_TNTINA: return 1;
	default: return -1;
	}
}

static int ClassifyKeycardDefName(const std::string& RawName)
{
	std::string N = KeycardLowerStr(RawName);
	if (N.find("yacht") != std::string::npos)
		return 0;
	if (N.find("oilrig") != std::string::npos || N.find("oil_rig") != std::string::npos || N.find("rig") != std::string::npos)
		return 1;
	if (N.find("shark") != std::string::npos)
		return 2;
	if (N.find("agency") != std::string::npos || N.find("hq") != std::string::npos)
		return 3;
	if (N.find("underground") != std::string::npos || N.find("mountain") != std::string::npos)
		return 4;
	return -1;
}

static bool IsValidKeycardTag(const FGameplayTag& Tag)
{
	return Tag.TagName.ComparisonIndex != 0;
}

static void ScanBossKeycardDefs()
{
	if (bKeycardScanComplete)
		return;

	UObject* CDO = nullptr;
	for (int32 i = 0; i < UObject::GObjects->Num(); i++)
	{
		UObject* Obj = UObject::GObjects->GetByIndex(i);
		if (!Obj || !Obj->Class)
			continue;
		if (Obj->Class->DefaultObject == Obj && Obj->Class->GetName() == "GAB_InterrogatePlayer_Search_C")
		{
			CDO = Obj;
			break;
		}
		if (Obj->GetName() == "Default__GAB_InterrogatePlayer_Search_C")
		{
			CDO = Obj;
			break;
		}
	}

	if (CDO)
	{
		int Offset = GetOffset(CDO, "KeycardItemDefinitions");
		if (Offset > 0)
		{
			TArray<UFortWorldItemDefinition*>* Defs = (TArray<UFortWorldItemDefinition*>*)((char*)CDO + Offset);
			for (int i = 0; i < Defs->Num() && i < 5; i++)
			{
				UFortWorldItemDefinition* Def = (*Defs)[i];
				if (!Def)
					continue;
				int Slot = ClassifyKeycardDefName(Def->GetName());
				if (Slot < 0)
					Slot = i;
				BossKeycardDefs[Slot] = (UFortItemDefinition*)Def;
				Log("Bosses: Keycard slot " + std::to_string(Slot) + " = " + Def->GetName());
			}
		}
	}

	// Vault locks hold the exact keycard item definition and ownership tag.
	for (int32 i = 0; i < UObject::GObjects->Num(); i++)
	{
		UObject* Obj = UObject::GObjects->GetByIndex(i);
		if (!Obj || !Obj->Class)
			continue;
		std::string ObjName = Obj->GetName();
		if (ObjName.find("BGA_Athena_Keycard_Lock_") == std::string::npos)
			continue;
		int Slot = ClassifyKeycardDefName(ObjName);
		if (Slot < 0 || Slot >= 5)
			continue;
		if (!BossKeycardDefs[Slot])
		{
			int KeyOffset = GetOffset(Obj, "KeyID");
			if (KeyOffset > 0)
			{
				UFortWorldItemDefinition* KeyDef = *(UFortWorldItemDefinition**)((char*)Obj + KeyOffset);
				if (KeyDef && KeyDef->IsA(UFortItemDefinition::StaticClass()))
				{
					BossKeycardDefs[Slot] = (UFortItemDefinition*)KeyDef;
					Log("Bosses: Keycard slot " + std::to_string(Slot) + " = " + KeyDef->GetName());
				}
			}
		}
		if (!IsValidKeycardTag(BossKeycardTags[Slot]))
		{
			int TagOffset = GetOffset(Obj, "TagToCheck");
			if (TagOffset > 0)
			{
				FGameplayTag Tag = *(FGameplayTag*)((char*)Obj + TagOffset);
				if (IsValidKeycardTag(Tag))
					BossKeycardTags[Slot] = Tag;
			}
		}
	}

	bool bAllFound = true;
	for (int i = 0; i < 5; i++)
	{
		if (!BossKeycardDefs[i])
			bAllFound = false;
	}
	if (!bAllFound)
	{
		for (int32 i = 0; i < UObject::GObjects->Num(); i++)
		{
			UObject* Obj = UObject::GObjects->GetByIndex(i);
			if (!Obj || !Obj->IsA(UFortItemDefinition::StaticClass()))
				continue;
			std::string Name = Obj->GetName();
			if (Name.rfind("Default__", 0) == 0)
				continue;
			std::string Lower = KeycardLowerStr(Name);
			if (Lower.find("keycard") == std::string::npos && Lower.find("key_card") == std::string::npos)
				continue;
			int Slot = ClassifyKeycardDefName(Name);
			if (Slot >= 0 && Slot < 5 && !BossKeycardDefs[Slot])
			{
				BossKeycardDefs[Slot] = (UFortItemDefinition*)Obj;
				Log("Bosses: Keycard slot " + std::to_string(Slot) + " = " + Name);
			}
		}
	}
	bAllFound = true;
	bool bAllTagsFound = true;
	for (int i = 0; i < 5; i++)
	{
		if (!BossKeycardDefs[i])
			bAllFound = false;
		if (!IsValidKeycardTag(BossKeycardTags[i]))
			bAllTagsFound = false;
	}
	bKeycardScanComplete = bAllFound && bAllTagsFound;
}

struct FKeycardLooseTagParams
{
	AActor* Actor;
	FGameplayTagContainer GameplayTags;
	bool ReturnValue;
	uint8 Pad[7];
};

static UClass* FindSmartObjectLibraryClass()
{
	static UClass* CachedClass = nullptr;
	if (CachedClass)
		return CachedClass;
	if (!UObject::GObjects)
		return nullptr;
	for (int32 i = 0; i < UObject::GObjects->Num(); i++)
	{
		UObject* Obj = UObject::GObjects->GetByIndex(i);
		if (!Obj || !Obj->Class)
			continue;
		if (Obj->GetName() != "SmartObjectBlueprintFunctionLibrary")
			continue;
		if (!Obj->HasTypeFlag(EClassCastFlags::Class))
			continue;
		CachedClass = (UClass*)Obj;
		break;
	}
	return CachedClass;
}

static void CallKeycardLooseTagFunction(const char* FuncName, AActor* Actor, const FGameplayTag& Tag)
{
	if (!Actor || !Actor->Class || Actor->IsActorBeingDestroyed() || !IsValidKeycardTag(Tag))
		return;
	UClass* LibClass = FindSmartObjectLibraryClass();
	if (!LibClass || !LibClass->DefaultObject)
		return;
	UFunction* Func = LibClass->GetFunction("SmartObjectBlueprintFunctionLibrary", FuncName);
	if (!Func)
		return;
	FKeycardLooseTagParams Parms{};
	Parms.Actor = Actor;
	FGameplayTag TagCopy = Tag;
	Parms.GameplayTags.GameplayTags.Add(TagCopy);
	LibClass->DefaultObject->ProcessEvent(Func, &Parms);
	Parms.GameplayTags.GameplayTags.FreeArray();
	Parms.GameplayTags.ParentTags.FreeArray();
}

static void ApplyKeycardOwnershipTag(AActor* Actor, UFortItemDefinition* Def, bool bAdd)
{
	if (!Actor || !Def)
		return;
	ScanBossKeycardDefs();
	int Slot = -1;
	for (int i = 0; i < 5; i++)
	{
		if (BossKeycardDefs[i] == Def)
		{
			Slot = i;
			break;
		}
	}
	if (Slot < 0)
		Slot = ClassifyKeycardDefName(Def->GetName());
	if (Slot < 0 || Slot >= 5 || !IsValidKeycardTag(BossKeycardTags[Slot]))
		return;
	CallKeycardLooseTagFunction(bAdd ? "K2_AddLooseGameplayTags" : "K2_RemoveLooseGameplayTags", Actor, BossKeycardTags[Slot]);
}

static int CountKeycardPickupsNear(UFortItemDefinition* Def, const FVector& Loc)
{
	if (!Def || !GetWorld())
		return 0;
	TArray<AActor*> Pickups;
	GetStatics()->GetAllActorsOfClass(GetWorld(), AFortPickup::StaticClass(), &Pickups);
	int Count = 0;
	for (int i = 0; i < Pickups.Num(); i++)
	{
		AFortPickup* Pickup = (AFortPickup*)Pickups[i];
		if (!Pickup || Pickup->IsActorBeingDestroyed() || Pickup->bPickedUp)
			continue;
		if (Pickup->PrimaryPickupItemEntry.ItemDefinition != Def)
			continue;
		FVector P = Pickup->K2_GetActorLocation();
		float DX = P.X - Loc.X, DY = P.Y - Loc.Y, DZ = P.Z - Loc.Z;
		if (DX * DX + DY * DY + DZ * DZ <= 1500.f * 1500.f)
			Count++;
	}
	Pickups.FreeArray();
	return Count;
}

static bool AIBotHasItemDef(AFortAthenaAIBotController* BotPC, UFortItemDefinition* Def)
{
	if (!BotPC || !BotPC->Inventory || !Def)
		return false;
	for (int i = 0; i < BotPC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
	{
		if (BotPC->Inventory->Inventory.ReplicatedEntries[i].ItemDefinition == Def)
			return true;
	}
	return false;
}

static void RemoveKeycardFromAIBotIfGranted(AFortAthenaAIBotController* BotPC, UFortItemDefinition* Def)
{
	if (!BotPC || !BotPC->Inventory || !Def)
		return;
	auto& Inv = BotPC->Inventory->Inventory;
	for (int i = Inv.ReplicatedEntries.Num() - 1; i >= 0; i--)
	{
		if (Inv.ReplicatedEntries[i].ItemDefinition != Def)
			continue;
		FGuid Guid = Inv.ReplicatedEntries[i].ItemGuid;
		Inv.ReplicatedEntries.RemoveSingle(i);
		for (int j = Inv.ItemInstances.Num() - 1; j >= 0; j--)
		{
			if (Inv.ItemInstances[j] && Inv.ItemInstances[j]->ItemEntry.ItemGuid == Guid)
				Inv.ItemInstances.RemoveSingle(j);
		}
	}
	BotPC->Inventory->HandleInventoryLocalUpdate();
	BotPC->Inventory->bRequiresLocalUpdate = true;
	BotPC->Inventory->ForceNetUpdate();
}

// Server-side elimination report for AI bots: kill score, kill feed and DeathInfo.
static void ReportBotElimination(AFortPlayerStateAthena* VictimState, AFortPawn* VictimPawn, AFortPlayerStateAthena* KillerState)
{
	if (!VictimState || !VictimPawn || !KillerState || KillerState == VictimState)
		return;

	static auto DeathInfoOffset = GetOffset(VictimState, "DeathInfo");
	FDeathInfo& DeathInfo = *(FDeathInfo*)(__int64(VictimState) + DeathInfoOffset);
	if (DeathInfo.bInitialized && DeathInfo.FinisherOrDowner)
		return;

	static auto KillScoreOffset = GetOffset(KillerState, "KillScore");
	static auto TeamKillScoreOffset = GetOffset(KillerState, "TeamKillScore");
	++*(int*)(__int64(KillerState) + KillScoreOffset);
	++*(int*)(__int64(KillerState) + TeamKillScoreOffset);
	if (IsHumanPlayerState(KillerState))
		KillerState->ClientReportKill(VictimState);
	else
		BroadcastKillFeed(KillerState, VictimState);
	KillerState->OnRep_Kills();
	KillerState->OnRep_TeamKillScore();

	FVector DeathLoc = VictimPawn->K2_GetActorLocation();
	static auto DeathLocationOffset = GetOffset(VictimState, "PawnDeathLocation");
	*(FVector*)(__int64(VictimState) + DeathLocationOffset) = DeathLoc;

	DeathInfo.bDBNO = ((AFortPlayerPawn*)VictimPawn)->bWasDBNOOnDeath;
	DeathInfo.bInitialized = true;
	DeathInfo.DeathLocation = DeathLoc;
	DeathInfo.DeathTags = FGameplayTagContainer{};
	DeathInfo.Downer = KillerState;
	DeathInfo.FinisherOrDowner = KillerState;
	DeathInfo.Distance = 0.f;
	AController* KillerController = Cast<AController>(KillerState->GetOwner());
	if (KillerController && KillerController->Pawn)
		DeathInfo.Distance = ((AActor*)KillerController->Pawn)->GetDistanceTo(VictimPawn);
	DeathInfo.DeathCause = VictimState->ToDeathCause(DeathInfo.DeathTags, DeathInfo.bDBNO);
	VictimState->OnRep_DeathInfo();
}

class Bot
{
public:
	ABP_PhoebePlayerController_C* PC;
	AFortPlayerPawnAthena* Pawn;
	bool bTickEnabled = false;
	AActor* CurrentTarget = nullptr;
	float NextShotTime = 0.f;
	bool bFiring = false;

	// Patrol state
	std::vector<FVector> PatrolPoints;
	int PatrolIndex = 0;
	FVector HomeLocation{};
	float PatrolPauseEndTime = 0.f;
	float PatrolMoveStartTime = 0.f;
	float PatrolNextLookTime = 0.f;
	float LastHealth = 100.f;
	float LastShield = 0.f;
	float NextHealthCheck = 0.f;
	bool bIsBoss = false;

	// Combat persistence and equipment state
	float TargetLostSince = 0.f;
	FVector LastSeenLocation{};
	float ReloadEndTime = 0.f;
	UFortWeaponItemDefinition* ReloadDef = nullptr;
	UFortItemDefinition* HealDef = nullptr;
	float HealEndTime = 0.f;
	float NextHealTime = 0.f;

	// Area and patrol state
	FVector AreaCenter{};
	float AreaRadius = 1400.f;
	float LeashRadius = 2200.f;
	float PatrolMoveTimeout = 10.f;
	FVector PatrolMoveLastLoc{};
	float PatrolStuckSince = 0.f;
	Bot* FollowBoss = nullptr;
	int BossIndex = -1;
	FVector LastGroundLocation{};
	bool bHasLastGroundLocation = false;

public:
	Bot(AFortPlayerPawnAthena* Pawn)
	{
		this->Pawn = Pawn;
		PC = (ABP_PhoebePlayerController_C*)Pawn->Controller;
		Bots.push_back(this);
	}

	bool IsSameTeam(AActor* Other)
	{
		if (!Other || !PC || !PC->PlayerState)
			return false;
		if (!Other->IsA(APawn::StaticClass()))
			return false;
		APlayerState* OtherState = ((APawn*)Other)->PlayerState;
		if (!OtherState)
			return false;
		return *(uint8*)(__int64(PC->PlayerState) + 0xE60) == *(uint8*)(__int64(OtherState) + 0xE60);
	}

	bool IsInArea(const FVector& Loc, float Extra = 0.f)
	{
		float DX = Loc.X - AreaCenter.X;
		float DY = Loc.Y - AreaCenter.Y;
		float R = AreaRadius + Extra;
		return DX * DX + DY * DY <= R * R;
	}

	FVector ClampToArea(const FVector& Loc, float Margin = 0.f)
	{
		float DX = Loc.X - AreaCenter.X;
		float DY = Loc.Y - AreaCenter.Y;
		float R = AreaRadius + Margin;
		float D2 = DX * DX + DY * DY;
		if (D2 <= R * R || D2 <= 1.f)
			return Loc;
		float S = R / sqrtf(D2);
		FVector Out = Loc;
		Out.X = AreaCenter.X + DX * S;
		Out.Y = AreaCenter.Y + DY * S;
		return Out;
	}

	FFortItemEntry* FindEntryByDef(UFortItemDefinition* Def)
	{
		if (!Def || !PC || !PC->Inventory)
			return nullptr;
		for (int32 i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			if (PC->Inventory->Inventory.ReplicatedEntries[i].ItemDefinition == Def)
				return &PC->Inventory->Inventory.ReplicatedEntries[i];
		}
		return nullptr;
	}

	FFortItemEntry* FindEntryByNameSubstring(const char* Name)
	{
		if (!Name || !PC || !PC->Inventory)
			return nullptr;
		std::string Want(Name);
		for (int32 i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			UFortItemDefinition* Def = PC->Inventory->Inventory.ReplicatedEntries[i].ItemDefinition;
			if (Def && Def->GetName().find(Want) != std::string::npos)
				return &PC->Inventory->Inventory.ReplicatedEntries[i];
		}
		return nullptr;
	}

	UFortWeaponItemDefinition* FindOtherRangedWeapon(UFortWeaponItemDefinition* Exclude, FGuid& OutGuid)
	{
		if (!PC || !PC->Inventory)
			return nullptr;
		for (int32 i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			FFortItemEntry& Entry = PC->Inventory->Inventory.ReplicatedEntries[i];
			UFortItemDefinition* Def = Entry.ItemDefinition;
			if (!Def || !Def->IsA(UFortWeaponRangedItemDefinition::StaticClass()))
				continue;
			if ((UFortWeaponItemDefinition*)Def == Exclude)
				continue;
			if (Entry.LoadedAmmo <= 0)
				continue;
			OutGuid = Entry.ItemGuid;
			return (UFortWeaponItemDefinition*)Def;
		}
		return nullptr;
	}

	void StartReload(float Now)
	{
		if (!Pawn || !Pawn->CurrentWeapon || !Pawn->CurrentWeapon->WeaponData)
			return;
		if (!Pawn->CurrentWeapon->WeaponData->IsA(UFortWeaponRangedItemDefinition::StaticClass()))
			return;
		ReloadDef = (UFortWeaponItemDefinition*)Pawn->CurrentWeapon->WeaponData;
		ReloadEndTime = Now + 1.4f;
		if (bFiring)
		{
			Pawn->PawnStopFire(0);
			bFiring = false;
		}
	}

	void FinishReload()
	{
		if (!ReloadDef || !Pawn || !PC || !PC->Inventory)
		{
			ReloadDef = nullptr;
			ReloadEndTime = 0.f;
			return;
		}
		FFortItemEntry* Entry = FindEntryByDef((UFortItemDefinition*)ReloadDef);
		if (Entry)
		{
			Entry->LoadedAmmo = GetAmmoForDef(ReloadDef);
			PC->Inventory->Inventory.MarkItemDirty(*Entry);
			PC->Inventory->HandleInventoryLocalUpdate();
			Pawn->EquipWeaponDefinition(ReloadDef, Entry->ItemGuid);
		}
		ReloadDef = nullptr;
		ReloadEndTime = 0.f;
	}

	bool EnsureRangedWeapon(float Now)
	{
		if (!Pawn || !PC || !PC->Inventory)
			return false;
		AFortWeapon* W = Pawn->CurrentWeapon;
		bool bRanged = W && W->WeaponData && W->WeaponData->IsA(UFortWeaponRangedItemDefinition::StaticClass());
		if (bRanged && W->AmmoCount > 0)
			return true;
		if (bRanged && W->AmmoCount <= 0)
		{
			FGuid Guid{};
			UFortWeaponItemDefinition* Other = FindOtherRangedWeapon((UFortWeaponItemDefinition*)W->WeaponData, Guid);
			if (Other)
			{
				Pawn->EquipWeaponDefinition(Other, Guid);
				ReloadDef = nullptr;
				ReloadEndTime = 0.f;
				return true;
			}
			if (!ReloadDef)
				StartReload(Now);
			return false;
		}
		FGuid Guid{};
		UFortWeaponItemDefinition* Other = FindOtherRangedWeapon(nullptr, Guid);
		if (Other)
		{
			Pawn->EquipWeaponDefinition(Other, Guid);
			return true;
		}
		for (int32 i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			FFortItemEntry& Entry = PC->Inventory->Inventory.ReplicatedEntries[i];
			if (Entry.ItemDefinition && Entry.ItemDefinition->IsA(UFortWeaponRangedItemDefinition::StaticClass()))
			{
				Pawn->EquipWeaponDefinition((UFortWeaponItemDefinition*)Entry.ItemDefinition, Entry.ItemGuid);
				StartReload(Now);
				return false;
			}
		}
		return false;
	}

	UFortItemDefinition* FindHealItem()
	{
		if (!PC || !PC->Inventory || !Pawn)
			return nullptr;
		float Health = Pawn->GetHealth();
		float Shield = Pawn->GetShield();
		if (Health >= 100.f && Shield >= 100.f)
			return nullptr;
		UFortItemDefinition* Backup = nullptr;
		for (int32 i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			FFortItemEntry& Entry = PC->Inventory->Inventory.ReplicatedEntries[i];
			UFortItemDefinition* Def = Entry.ItemDefinition;
			if (!Def || Entry.Count <= 0)
				continue;
			std::string N = Def->GetName();
			bool bHealthItem = N.find("Medkit") != std::string::npos || N.find("Bandage") != std::string::npos ||
				N.find("Slurp") != std::string::npos || N.find("Chug") != std::string::npos || N.find("Flopper") != std::string::npos;
			bool bShieldItem = N.find("Shield") != std::string::npos;
			if (!bHealthItem && !bShieldItem)
				continue;
			if (Health <= 45.f && bHealthItem)
				return Def;
			if (!Backup)
				Backup = Def;
		}
		if (Health <= 45.f && Backup && Backup->GetName().find("Shield") == std::string::npos)
			return Backup;
		return Backup;
	}

	void StartHeal(UFortItemDefinition* Def, float Now)
	{
		if (!Def)
			return;
		HealDef = Def;
		HealEndTime = Now + 2.0f;
		if (Pawn)
		{
			if (bFiring)
			{
				Pawn->PawnStopFire(0);
				bFiring = false;
			}
			PC->StopMovement();
		}
	}

	void RemoveOneItem(UFortItemDefinition* Def)
	{
		if (!Def || !PC || !PC->Inventory)
			return;
		for (int32 i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			FFortItemEntry& Entry = PC->Inventory->Inventory.ReplicatedEntries[i];
			if (Entry.ItemDefinition != Def)
				continue;
			if (Entry.Count > 1)
			{
				Entry.Count--;
				PC->Inventory->Inventory.MarkItemDirty(Entry);
			}
			else
			{
				FGuid RemovedGuid = Entry.ItemGuid;
				PC->Inventory->Inventory.ReplicatedEntries.RemoveSingle(i);
				for (int32 j = 0; j < PC->Inventory->Inventory.ItemInstances.Num(); j++)
				{
					UFortWorldItem* Inst = PC->Inventory->Inventory.ItemInstances[j];
					if (Inst && Inst->ItemEntry.ItemGuid == RemovedGuid)
					{
						PC->Inventory->Inventory.ItemInstances.RemoveSingle(j);
						break;
					}
				}
			}
			PC->Inventory->HandleInventoryLocalUpdate();
			break;
		}
	}

	void FinishHeal(float Now)
	{
		if (HealDef && Pawn)
		{
			std::string N = HealDef->GetName();
			float Health = Pawn->GetHealth();
			float Shield = Pawn->GetShield();
			if (N.find("Medkit") != std::string::npos)
				Health = 100.f;
			else if (N.find("Bandage") != std::string::npos)
			{
				Health += 15.f;
				if (Health > 75.f) Health = 75.f;
			}
			else if (N.find("Shield") != std::string::npos || N.find("Slurp") != std::string::npos || N.find("Chug") != std::string::npos)
			{
				if (N.find("Small") != std::string::npos || N.find("Mini") != std::string::npos)
				{
					Shield += 25.f;
					if (Shield > 50.f) Shield = 50.f;
				}
				else
					Shield = 100.f;
				if (N.find("Slurp") != std::string::npos || N.find("Chug") != std::string::npos)
				{
					Health += 75.f;
					if (Health > 100.f) Health = 100.f;
				}
			}
			else if (N.find("Flopper") != std::string::npos)
			{
				Health += 50.f;
				if (Health > 100.f) Health = 100.f;
			}
			Pawn->SetHealth(Health);
			Pawn->SetShield(Shield);
			Pawn->PawnStopFire(0);
			RemoveOneItem(HealDef);
		}
		HealDef = nullptr;
		HealEndTime = 0.f;
		NextHealTime = Now + 5.f;
		FGuid Guid{};
		UFortWeaponItemDefinition* Weapon = FindOtherRangedWeapon(nullptr, Guid);
		if (Pawn && Weapon)
			Pawn->EquipWeaponDefinition(Weapon, Guid);
	}

	void ClearTarget(float Now)
	{
		if (Pawn && bFiring)
		{
			Pawn->PawnStopFire(0);
			bFiring = false;
		}
		CurrentTarget = nullptr;
		TargetLostSince = 0.f;
		PatrolMoveStartTime = 0.f;
		PatrolStuckSince = 0.f;
		PatrolPauseEndTime = Now + 1.0f;
		PatrolIndex = 0;
		if (PatrolPoints.size() >= 1)
		{
			// Resume at the nearest patrol waypoint so the bot walks back into its area.
			FVector Loc = Pawn ? Pawn->K2_GetActorLocation() : HomeLocation;
			float Best = FLT_MAX;
			for (int i = 0; i < (int)PatrolPoints.size(); i++)
			{
				float DX = PatrolPoints[i].X - Loc.X, DY = PatrolPoints[i].Y - Loc.Y;
				float D2 = DX * DX + DY * DY;
				if (D2 < Best) { Best = D2; PatrolIndex = i; }
			}
		}
	}

	void InitPatrol(UFortAthenaAIBotCustomizationData* BotData, FVector SpawnLoc, bool bForceBoss = false, Bot* InFollowBoss = nullptr)
	{
		HomeLocation = SpawnLoc;
		AreaCenter = SpawnLoc;
		LastGroundLocation = SpawnLoc;
		bHasLastGroundLocation = true;
		FollowBoss = InFollowBoss;
		std::string DataName = BotData ? BotData->GetFullName() : std::string();
		bIsBoss = bForceBoss || DataName.find("Boss") != std::string::npos || DataName.find("BOSS") != std::string::npos;
		AreaRadius = bIsBoss ? 2400.f : 1400.f;
		LeashRadius = bIsBoss ? 3800.f : 2100.f;
		PatrolMoveTimeout = bIsBoss ? 24.f : 10.f;

		PatrolPoints.clear();
		TArray<AActor*> Paths;
		GetStatics()->GetAllActorsOfClass(GetWorld(), AFortAthenaPatrolPath::StaticClass(), &Paths);
		AFortAthenaPatrolPath* BestPath = nullptr;
		float BestDistSq = 1500.f * 1500.f;
		for (int32 i = 0; i < Paths.Num(); i++)
		{
			AFortAthenaPatrolPath* Path = (AFortAthenaPatrolPath*)Paths[i];
			if (!Path || Path->PatrolPoints.Num() < 2)
				continue;
			FVector FirstLoc = Path->PatrolPoints[0] ? Path->PatrolPoints[0]->K2_GetActorLocation() : Path->K2_GetActorLocation();
			float DX = FirstLoc.X - SpawnLoc.X;
			float DY = FirstLoc.Y - SpawnLoc.Y;
			float DistSq = DX * DX + DY * DY;
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				BestPath = Path;
			}
		}
		if (BestPath)
		{
			for (int32 i = 0; i < BestPath->PatrolPoints.Num(); i++)
			{
				if (!BestPath->PatrolPoints[i])
					continue;
				FVector Point = BestPath->PatrolPoints[i]->K2_GetActorLocation();
				float DX = Point.X - AreaCenter.X, DY = Point.Y - AreaCenter.Y;
				if (DX * DX + DY * DY <= AreaRadius * AreaRadius)
					PatrolPoints.push_back(Point);
			}
		}
		Paths.FreeArray();

		if (PatrolPoints.size() < 2)
		{
			// No native patrol path near the spawn: build a loop inside the area.
			int Count = bIsBoss ? 8 : 5;
			float Radius = bIsBoss ? (AreaRadius * 0.75f) : (500.f + (float)(rand() % 400));
			float StartAngle = (float)(rand() % 628) * 0.01f;
			for (int i = 0; i < Count; i++)
			{
				float Angle = StartAngle + (6.2831853f * (float)i) / (float)Count;
				float R = Radius * (i % 2 == 0 ? 1.f : 0.65f);
				FVector Point = HomeLocation;
				Point.X += cosf(Angle) * R;
				Point.Y += sinf(Angle) * R;
				PatrolPoints.push_back(ClampToArea(Point));
			}
		}

		PatrolIndex = 0;
		PatrolMoveStartTime = 0.f;
		PatrolStuckSince = 0.f;
		PatrolPauseEndTime = GetStatics()->GetTimeSeconds(GetWorld()) + GetMath()->RandomFloatInRange(0.5f, 2.0f);
	}

public:
	FGuid GetItem(UFortItemDefinition* Def)
	{
		for (size_t i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			if (PC->Inventory->Inventory.ReplicatedEntries[i].ItemDefinition == Def)
				return PC->Inventory->Inventory.ReplicatedEntries[i].ItemGuid;
		}
		return FGuid();
	}
	FVector FindllamaSpawn(AFortAthenaMapInfo* MapInfo, FVector Center, float Radius)
	{
		static FVector* (*PickSupplyDropLocationOriginal)(AFortAthenaMapInfo * MapInfo, FVector * outLocation, __int64 Center, float Radius) = decltype(PickSupplyDropLocationOriginal)(__int64(GetModuleHandleA(0)) + 0x18848f0);

		if (!PickSupplyDropLocationOriginal)
			return FVector(0, 0, 0);


		FVector Out = FVector(0, 0, 0);
		auto ahh = PickSupplyDropLocationOriginal(MapInfo, &Out, __int64(&Center), Radius);
		return Out;
	}
	bool spawned = false;

	void Spawnllama() {
		auto MI = GetGameState()->MapInfo;
		int numPlayers = GetGameState()->GameMemberInfoArray.Members.Num();

		FFortAthenaAIBotRunTimeCustomizationData runtimeData;
		runtimeData.CustomSquadId = 3 + numPlayers;

		FRotator RandomYawRotator{};
		RandomYawRotator.Yaw = (float)rand() * 0.010986663f;

		int Radius = 100000;
		FVector Location = FindllamaSpawn(MI, FVector(1, 1, 10000), (float)Radius);

		auto Llama = SpawnActor<AFortAthenaSupplyDrop>(MI->LlamaClass.Get(), Location, RandomYawRotator);

		auto GroundLocation = Llama->FindGroundLocationAt(Location);

		Llama->K2_DestroyActor();

		spawned = true;
	}

	void GiveItem(UFortItemDefinition* Def, int Count = 1)
	{
		if (!Def || !PC || !PC->Inventory || !Pawn)
			return;
		if (Def->GetName() == "AGID_Boss_Tina")
			Def = StaticLoadObject<UFortItemDefinition>("/Game/Athena/Items/Weapons/Boss/WID_Boss_Tina.WID_Boss_Tina");
		if (!Def)
			return;
		UFortWorldItem* Item = (UFortWorldItem*)Def->CreateTemporaryItemInstanceBP(Count, 0);
		if (!Item)
			return;
		Item->OwnerInventory = PC->Inventory;

		if (Def->IsA(UFortWeaponRangedItemDefinition::StaticClass()))
		{
			Item->ItemEntry.LoadedAmmo = GetAmmoForDef((UFortWeaponItemDefinition*)Def);
		}

		PC->Inventory->Inventory.ReplicatedEntries.Add(Item->ItemEntry);
		PC->Inventory->Inventory.ItemInstances.Add(Item);
		PC->Inventory->Inventory.MarkItemDirty(Item->ItemEntry);
		PC->Inventory->HandleInventoryLocalUpdate();

		if (Def->IsA(UFortWeaponRangedItemDefinition::StaticClass()))
		{
			Pawn->EquipWeaponDefinition((UFortWeaponItemDefinition*)Def, GetItem(Def));
		}
	}

	// this was a failed attempt.
	/*virtual void OnPerceptionSensed(AActor* SourceActor, FAIStimulus& Stimulus)
	{
		if (Stimulus.bSuccessfullySensed == 1) {
			FHitResult HitResult;
			FVector StartLocation = this->Pawn->K2_GetActorLocation();
			FVector EndLocation = SourceActor->K2_GetActorLocation();

			if (!PC->LineOfSightTo(SourceActor, FVector(), true) && Pawn->GetDistanceTo(SourceActor) < 5000)
			{
				// No obstacles in the way, the AI bot can "see" the source actor
				CurrentTarget = SourceActor;
				cout << "bSuccessfullySensed" << endl;
			}
		}

		if (Stimulus.bSuccessfullySensed == 1 && PC->LineOfSightTo(SourceActor, FVector(), true) && Pawn->GetDistanceTo(SourceActor) < 5000)
		{
			CurrentTarget = SourceActor;
			cout << "bSuccessfullySensed" << endl;
		}
	}*/


	virtual void OnPerceptionSensed(AActor* SourceActor, FAIStimulus& Stimulus)
	{
		if (!SourceActor || !Pawn || !PC || bIsDBNOPawn())
			return;
		AFortPawn* TargetPawn = Cast<AFortPawn>(SourceActor);
		if (!TargetPawn || (AActor*)TargetPawn == (AActor*)Pawn || TargetPawn->IsDead())
			return;
		if (TargetPawn->IsA(AFortPlayerPawnAthena::StaticClass()) && ((AFortPlayerPawnAthena*)TargetPawn)->bIsDBNO)
			return;
		if (IsSameTeam(SourceActor))
			return;

		float Now = GetStatics()->GetTimeSeconds(GetWorld());
		if (Stimulus.bSuccessfullySensed != 1)
			return; // Do not drop the target on a single failed perception tick.

		float Dist = Pawn->GetDistanceTo(SourceActor);
		if (Dist > 9000.f)
			return;

		AFortPawn* Existing = CurrentTarget ? Cast<AFortPawn>(CurrentTarget) : nullptr;
		bool bExistingGone = !CurrentTarget || !Existing || CurrentTarget->IsActorBeingDestroyed() || Existing->IsDead() ||
			(Existing->IsA(AFortPlayerPawnAthena::StaticClass()) && ((AFortPlayerPawnAthena*)Existing)->bIsDBNO);
		bool bCanSwitch = bExistingGone;
		if (!bCanSwitch && TargetLostSince > 0.f && Now - TargetLostSince > 2.0f)
		{
			if (Pawn->GetDistanceTo(CurrentTarget) > Dist)
				bCanSwitch = true;
		}
		if (CurrentTarget == SourceActor)
		{
			TargetLostSince = 0.f;
			LastSeenLocation = SourceActor->K2_GetActorLocation();
			return;
		}
		if (bCanSwitch)
		{
			CurrentTarget = SourceActor;
			TargetLostSince = 0.f;
			LastSeenLocation = SourceActor->K2_GetActorLocation();
			NextShotTime = Now + GetMath()->RandomFloatInRange(BotMinReactionTime, BotMaxReactionTime);
			PatrolMoveStartTime = 0.f;
		}
	}

	bool bIsDBNOPawn()
	{
		return Pawn && (Pawn->bIsDBNO || ((AFortPawn*)Pawn)->IsDead());
	}
};
//UWorld
//TArray

static void TickPatrol(Bot* bot)
{
	if (!bot || !bot->PC || !bot->Pawn || bot->Pawn->bIsDBNO || bot->PatrolPoints.empty())
		return;

	float Now = GetStatics()->GetTimeSeconds(GetWorld());
	FVector BotLoc = bot->Pawn->K2_GetActorLocation();

	// Bodyguards follow their boss while the boss is away from the guard loop.
	if (bot->FollowBoss && bot->FollowBoss->Pawn && !bot->FollowBoss->bIsDBNOPawn())
	{
		FVector BossLoc = bot->FollowBoss->Pawn->K2_GetActorLocation();
		float DX = BossLoc.X - BotLoc.X;
		float DY = BossLoc.Y - BotLoc.Y;
		if (DX * DX + DY * DY > 600.f * 600.f)
		{
			bot->PC->StopMovement();
			FVector Dest = bot->ClampToArea(BossLoc);
			FRotator Rot = GetMath()->FindLookAtRotation(BotLoc, Dest);
			Rot.Pitch = 0.f;
			bot->PC->SetControlRotation(Rot);
			bot->PC->MoveToLocation(Dest, 250.f, true, true, true, true, nullptr, true);
			bot->PatrolMoveStartTime = Now;
			return;
		}
	}

	if (!bot->IsInArea(BotLoc, 120.f))
	{
		FVector Dest = bot->ClampToArea(BotLoc);
		bot->PC->StopMovement();
		FRotator Rot = GetMath()->FindLookAtRotation(BotLoc, Dest);
		Rot.Pitch = 0.f;
		bot->PC->SetControlRotation(Rot);
		bot->PC->MoveToLocation(Dest, 80.f, true, true, true, true, nullptr, true);
		bot->PatrolMoveStartTime = 0.f;
		return;
	}

	if (Now < bot->PatrolPauseEndTime)
	{
		bot->PC->StopMovement();
		if (Now >= bot->PatrolNextLookTime)
		{
			bot->PatrolNextLookTime = Now + GetMath()->RandomFloatInRange(0.7f, 1.3f);
			FVector LookPoint = bot->PatrolPoints[bot->PatrolIndex];
			if (GetMath()->RandomBoolWithWeight(0.35f))
				LookPoint = bot->HomeLocation;
			FRotator LookRot = GetMath()->FindLookAtRotation(BotLoc, LookPoint);
			LookRot.Pitch = 0.f;
			LookRot.Roll = 0.f;
			LookRot.Yaw += GetMath()->RandomFloatInRange(-80.f, 80.f);
			bot->PC->SetControlRotation(LookRot);
		}
		return;
	}

	if (bot->PatrolIndex < 0 || bot->PatrolIndex >= (int)bot->PatrolPoints.size())
		bot->PatrolIndex = 0;

	FVector WP = bot->ClampToArea(bot->PatrolPoints[bot->PatrolIndex]);
	float DX = BotLoc.X - WP.X;
	float DY = BotLoc.Y - WP.Y;
	float Dist2D = sqrtf(DX * DX + DY * DY);
	if (Dist2D < 160.f || (bot->PatrolMoveStartTime > 0.f && Now - bot->PatrolMoveStartTime > bot->PatrolMoveTimeout))
	{
		bot->PC->StopMovement();
		bot->PatrolIndex = (bot->PatrolIndex + 1) % (int)bot->PatrolPoints.size();
		bot->PatrolPauseEndTime = Now + GetMath()->RandomFloatInRange(1.5f, 3.0f);
		bot->PatrolNextLookTime = 0.f;
		bot->PatrolMoveStartTime = 0.f;
		bot->PatrolStuckSince = 0.f;
		return;
	}

	if (bot->PatrolMoveStartTime == 0.f)
	{
		bot->PatrolMoveStartTime = Now;
		bot->PatrolMoveLastLoc = BotLoc;
		bot->PatrolStuckSince = 0.f;
	}
	else if (Now - bot->PatrolMoveStartTime > 3.f && GetMath()->Vector_Distance(BotLoc, bot->PatrolMoveLastLoc) < 60.f)
	{
		if (bot->PatrolStuckSince == 0.f)
			bot->PatrolStuckSince = Now;
		else if (Now - bot->PatrolStuckSince > 3.f)
		{
			// Blocked on geometry: move to the next waypoint instead of standing still.
			bot->PatrolIndex = (bot->PatrolIndex + 1) % (int)bot->PatrolPoints.size();
			bot->PatrolPauseEndTime = Now + 0.5f;
			bot->PatrolMoveStartTime = 0.f;
			bot->PatrolStuckSince = 0.f;
			bot->PC->StopMovement();
			return;
		}
	}
	else
	{
		bot->PatrolMoveLastLoc = BotLoc;
	}

	FRotator Rot = GetMath()->FindLookAtRotation(BotLoc, WP);
	Rot.Pitch = 0.f;
	bot->PC->SetControlRotation(Rot);
	bot->PC->MoveToLocation(WP, 80.f, true, true, true, true, nullptr, true);
}

void TickBots()
{
	for (auto bot : Bots)
	{
		if (!bot || !bot->Pawn || !bot->PC)
			continue;

		float Now = GetStatics()->GetTimeSeconds(GetWorld());
		FVector GroundLoc = bot->Pawn->K2_GetActorLocation();
		FVector GroundVel = bot->Pawn->GetVelocity();
		if (fabsf(GroundLoc.X) < 200000.f && fabsf(GroundLoc.Y) < 200000.f && GroundLoc.Z > -3000.f && fabsf(GroundVel.Z) < 250.f)
		{
			bot->LastGroundLocation = GroundLoc;
			bot->bHasLastGroundLocation = true;
		}

		if (bot->bIsDBNOPawn())
		{
			if (bot->bFiring)
			{
				bot->Pawn->PawnStopFire(0);
				bot->bFiring = false;
			}
			bot->CurrentTarget = nullptr;
			bot->PC->StopMovement();
			continue;
		}

		// Validate the current target. Do not clear it only because visibility flickered.
		if (bot->CurrentTarget)
		{
			AFortPawn* TargetPawn = Cast<AFortPawn>(bot->CurrentTarget);
			bool bTargetGone = !bot->CurrentTarget || bot->CurrentTarget->IsActorBeingDestroyed() || (TargetPawn && TargetPawn->IsDead());
			if (!bTargetGone && TargetPawn && TargetPawn->IsA(AFortPlayerPawnAthena::StaticClass()) && ((AFortPlayerPawnAthena*)TargetPawn)->bIsDBNO)
				bTargetGone = true;
			if (!bTargetGone && bot->IsSameTeam(bot->CurrentTarget))
				bTargetGone = true;
			if (!bTargetGone && bot->Pawn->GetDistanceTo(bot->CurrentTarget) > 9500.f)
				bTargetGone = true;
			if (bTargetGone)
				bot->ClearTarget(Now);
		}

		// Being attacked wakes the bot even when perception missed the attacker.
		if (bot->bTickEnabled && Now >= bot->NextHealthCheck)
		{
			bot->NextHealthCheck = Now + 0.5f;
			float Health = bot->Pawn->GetHealth();
			float Shield = bot->Pawn->GetShield();
			if ((Health < bot->LastHealth - 1.f || Shield < bot->LastShield - 1.f) && !bot->CurrentTarget)
			{
				AActor* Attacker = nullptr;
				float BestDistSq = 7500.f * 7500.f;
				FVector BotLoc = bot->Pawn->K2_GetActorLocation();
				auto Consider = [&](AActor* Candidate)
				{
					if (!Candidate || Candidate == (AActor*)bot->Pawn)
						return;
					AFortPawn* CandidatePawn = Cast<AFortPawn>(Candidate);
					if (!CandidatePawn || CandidatePawn->IsDead())
						return;
					if (CandidatePawn->IsA(AFortPlayerPawnAthena::StaticClass()) && ((AFortPlayerPawnAthena*)CandidatePawn)->bIsDBNO)
						return;
					if (bot->IsSameTeam(Candidate))
						return;
					FVector OtherLoc = CandidatePawn->K2_GetActorLocation();
					float DX = OtherLoc.X - BotLoc.X, DY = OtherLoc.Y - BotLoc.Y, DZ = OtherLoc.Z - BotLoc.Z;
					float DistSq = DX * DX + DY * DY + DZ * DZ;
					if (DistSq < BestDistSq)
					{
						BestDistSq = DistSq;
						Attacker = Candidate;
					}
				};
				AFortGameModeAthena* GameMode = GetGameMode();
				if (GameMode)
				{
					for (int i = 0; i < GameMode->AlivePlayers.Num(); i++)
					{
						AFortPlayerControllerAthena* HumanPC = GameMode->AlivePlayers[i];
						if (!HumanPC || !HumanPC->MyFortPawn)
							continue;
						if (HumanPC->PlayerState && ((AFortPlayerStateAthena*)HumanPC->PlayerState)->bInAircraft)
							continue;
						Consider(HumanPC->MyFortPawn);
					}
					for (int i = 0; i < GameMode->AliveBots.Num(); i++)
					{
						AFortAthenaAIBotController* OtherPC = GameMode->AliveBots[i];
						if (OtherPC && OtherPC != (AFortAthenaAIBotController*)bot->PC)
							Consider(OtherPC->Pawn);
					}
				}
				for (size_t i = 0; i < Bots.size(); i++)
				{
					auto OtherBot = Bots[i];
					if (OtherBot && OtherBot != bot && OtherBot->Pawn)
						Consider(OtherBot->Pawn);
				}
				if (Attacker)
				{
					bot->CurrentTarget = Attacker;
					bot->TargetLostSince = 0.f;
					bot->LastSeenLocation = Attacker->K2_GetActorLocation();
					bot->NextShotTime = Now + GetMath()->RandomFloatInRange(BotMinReactionTime, BotMaxReactionTime);
				}
			}
			bot->LastHealth = Health;
			bot->LastShield = Shield;
		}

		if (bot->bFiring && (!bot->bTickEnabled || !bot->CurrentTarget))
		{
			bot->Pawn->PawnStopFire(0);
			bot->bFiring = false;
		}

		if (bot->bTickEnabled && bot->CurrentTarget)
		{
			bool bLOS = bot->PC->LineOfSightTo(bot->CurrentTarget, FVector(), true);
			if (bLOS)
			{
				bot->TargetLostSince = 0.f;
				bot->LastSeenLocation = bot->CurrentTarget->K2_GetActorLocation();
			}
			else
			{
				if (bot->TargetLostSince == 0.f)
					bot->TargetLostSince = Now;
				if (Now - bot->TargetLostSince > 8.0f)
				{
					bot->ClearTarget(Now);
					TickPatrol(bot);
					continue;
				}
			}

			if (bot->HealDef)
			{
				if (Now < bot->HealEndTime)
				{
					if (bot->bFiring)
					{
						bot->Pawn->PawnStopFire(0);
						bot->bFiring = false;
					}
					FVector BotPos = bot->Pawn->K2_GetActorLocation();
					FVector TargetPos = bot->CurrentTarget->K2_GetActorLocation();
					FRotator LookRot = GetMath()->FindLookAtRotation(BotPos, TargetPos);
					LookRot.Pitch = 0.f;
					bot->PC->SetControlRotation(LookRot);
					bot->PC->StopMovement();
					continue;
				}
				bot->FinishHeal(Now);
			}

			float Health = bot->Pawn->GetHealth();
			if (!bot->HealDef && !bot->ReloadDef && Health <= 45.f && Now >= bot->NextHealTime)
			{
				UFortItemDefinition* HealItem = bot->FindHealItem();
				if (HealItem)
				{
					bot->NextHealTime = Now + 8.f;
					bot->StartHeal(HealItem, Now);
					continue;
				}
			}

			if (bot->ReloadDef && Now >= bot->ReloadEndTime)
				bot->FinishReload();

			if (!bot->ReloadDef)
				bot->EnsureRangedWeapon(Now);

			FVector BotPos = bot->Pawn->K2_GetActorLocation();
			FVector TargetPos = bot->CurrentTarget->K2_GetActorLocation();
			float Distance = bot->Pawn->GetDistanceTo(bot->CurrentTarget);
			FVector ChaseDest = bLOS ? TargetPos : bot->LastSeenLocation;
			bool bInLeash = bot->IsInArea(ChaseDest, bot->LeashRadius - bot->AreaRadius);

			if (bInLeash && (!bLOS || Distance > 800.f))
			{
				FVector Dest = bot->ClampToArea(ChaseDest);
				if (!bLOS && GetMath()->Vector_Distance(BotPos, Dest) < 120.f)
					bot->PC->StopMovement();
				else
					bot->PC->MoveToLocation(Dest, bLOS ? 600.f : 100.f, true, true, true, true, nullptr, true);
			}
			else
			{
				if (!bot->IsInArea(BotPos))
				{
					FVector Back = bot->ClampToArea(BotPos);
					bot->PC->MoveToLocation(Back, 80.f, true, true, true, true, nullptr, true);
				}
				else
					bot->PC->StopMovement();
				if (!bLOS && !bInLeash && Now - bot->TargetLostSince > 2.0f)
				{
					bot->ClearTarget(Now);
					TickPatrol(bot);
					continue;
				}
				if (Distance <= 800.f && bot->Pawn->bIsCrouched && GetMath()->RandomBoolWithWeight(0.02f))
					bot->Pawn->UnCrouch(false);
				else if (Distance <= 800.f && !bot->Pawn->bIsCrouched && GetMath()->RandomBoolWithWeight(0.04f))
					bot->Pawn->Crouch(false);
			}

			FRotator AimRot = GetMath()->FindLookAtRotation(BotPos, TargetPos);
			AimRot.Pitch = 0.f;
			bot->PC->SetControlRotation(AimRot);

			AFortWeapon* W = bot->Pawn->CurrentWeapon;
			bool bCanFire = bLOS && !bot->ReloadDef && !bot->HealDef && W && W->WeaponData &&
				W->WeaponData->IsA(UFortWeaponRangedItemDefinition::StaticClass()) && W->AmmoCount > 0;
			if (bCanFire && Now >= bot->NextShotTime)
			{
				bool bGoodShot = GetMath()->RandomBoolWithWeight(BotGoodShotChance);
				float Spread = bGoodShot ? BotGoodShotSpread : BotNormalSpread;
				float RandomYaw = GetMath()->RandomFloatInRange(-Spread, Spread);
				float RandomPitch = GetMath()->RandomFloatInRange(-Spread * 0.6f, Spread * 0.6f);
				FRotator ShotRot = GetMath()->FindLookAtRotation(BotPos, TargetPos);
				ShotRot.Yaw += RandomYaw;
				ShotRot.Pitch += RandomPitch;
				bot->PC->SetControlRotation(ShotRot);
				bot->Pawn->PawnStartFire(0);
				bot->bFiring = true;
				bot->NextShotTime = Now + GetMath()->RandomFloatInRange(BotMinShotDelay, BotMaxShotDelay);
			}
			else if (bot->bFiring)
			{
				bot->Pawn->PawnStopFire(0);
				bot->bFiring = false;
			}
		}
		else if (bot->bTickEnabled)
		{
			if (bot->ReloadDef && Now >= bot->ReloadEndTime)
				bot->FinishReload();
			if (bot->HealDef)
			{
				if (Now >= bot->HealEndTime)
					bot->FinishHeal(Now);
				else
					continue;
			}
			TickPatrol(bot);
		}
	}
}

wchar_t* (*OnPerceptionSensedOG)(ABP_PhoebePlayerController_C* PC, AActor* SourceActor, FAIStimulus& Stimulus);
wchar_t* OnPerceptionSensed(ABP_PhoebePlayerController_C* PC, AActor* SourceActor, FAIStimulus& Stimulus)
{
	if (SourceActor && SourceActor->IsA(AFortPlayerPawnAthena::StaticClass()) && Cast<AFortPlayerPawnAthena>(SourceActor)->Controller)
	{
		for (auto bot : Bots)
		{
			if (bot && bot->PC == PC)
			{
				bot->OnPerceptionSensed(SourceActor, Stimulus);
			}
		}
	}
	return OnPerceptionSensedOG(PC, SourceActor, Stimulus);
}

static vector<AFortAthenaAIBotController*> PlayerBotControllers{};
void (*OnPossessedPawnDiedOG)(ABP_PhoebePlayerController_C* PC, AActor* DamagedActor, float Damage, AController* InstigatedBy, AActor* DamageCauser, FVector HitLocation, UPrimitiveComponent* HitComp, FName BoneName, FVector Momentum);
void OnPossessedPawnDied(ABP_PhoebePlayerController_C* PC, AActor* DamagedActor, float Damage, AController* InstigatedBy, AActor* DamageCauser, FVector HitLocation, UPrimitiveComponent* HitComp, FName BoneName, FVector Momentum)
{
	MarkMatchEliminationPending();
	AFortPlayerStateAthena* VictimState = (AFortPlayerStateAthena*)PC->PlayerState;
	AFortPlayerStateAthena* KillerState = (InstigatedBy && InstigatedBy->PlayerState) ? (AFortPlayerStateAthena*)InstigatedBy->PlayerState : nullptr;

	Bot* DeadBot = nullptr;
	for (size_t i = 0; i < Bots.size(); i++)
	{
		if (Bots[i] && Bots[i]->PC == PC)
		{
			DeadBot = Bots[i];
			break;
		}
	}

	int DeadBossIndex = -1;
	bool bShouldDropBossKeycard = false;
	UFortItemDefinition* BossKeycardDef = nullptr;
	FVector BossKeycardLoc{};
	int KeycardPickupsBeforeOG = 0;
	bool bKillerHadKeycard = false;
	AFortPlayerControllerAthena* KillerHumanPC = nullptr;
	AFortAthenaAIBotController* KillerBotPC = nullptr;

	if (DeadBot && DeadBot->bIsBoss && DeadBot->BossIndex >= 0 && DeadBot->BossIndex < BOSS_COUNT && !BossKeycardDropped[DeadBot->BossIndex])
	{
		DeadBossIndex = DeadBot->BossIndex;
		bShouldDropBossKeycard = true;
		int KeycardSlot = BossKeycardSlot(DeadBossIndex);
		ScanBossKeycardDefs();
		if (KeycardSlot >= 0 && KeycardSlot < 5)
			BossKeycardDef = BossKeycardDefs[KeycardSlot];
		BossKeycardLoc = PC->Pawn ? PC->Pawn->K2_GetActorLocation() : (DeadBot->Pawn ? DeadBot->Pawn->K2_GetActorLocation() : FVector{});
		bool bValidLoc = BossKeycardLoc.Z > -3000.f && fabsf(BossKeycardLoc.X) < 200000.f && fabsf(BossKeycardLoc.Y) < 200000.f;
		if (!bValidLoc && DeadBot->bHasLastGroundLocation)
			BossKeycardLoc = DeadBot->LastGroundLocation;
		else if (!bValidLoc)
			BossKeycardLoc = DeadBot->HomeLocation;

		if (KillerState && KillerState != VictimState)
		{
			AActor* KillerOwner = KillerState->GetOwner();
			if (IsHumanController(KillerOwner))
			{
				KillerHumanPC = (AFortPlayerControllerAthena*)KillerOwner;
				bKillerHadKeycard = PlayerHasItemDefinition(KillerHumanPC, BossKeycardDef);
			}
			else if (KillerOwner && KillerOwner->IsA(AFortAthenaAIBotController::StaticClass()))
			{
				KillerBotPC = (AFortAthenaAIBotController*)KillerOwner;
				bKillerHadKeycard = AIBotHasItemDef(KillerBotPC, BossKeycardDef);
			}
		}
		if (BossKeycardDef)
			KeycardPickupsBeforeOG = CountKeycardPickupsNear(BossKeycardDef, BossKeycardLoc);
	}

	if (PC->Pawn)
		ReportBotElimination(VictimState, (AFortPawn*)PC->Pawn, KillerState);

	for (size_t i = 0; i < PlayerBotControllers.size(); i++)
	{
		if (PlayerBotControllers[i] == (AFortAthenaAIBotController*)PC)
		{
			OnPossessedPawnDiedOG(PC, DamagedActor, Damage, InstigatedBy, DamageCauser, HitLocation, HitComp, BoneName, Momentum);
			return;
		}
	}

	for (size_t i = 0; i < PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
	{
		UFortItemDefinition* ItemDef = PC->Inventory->Inventory.ReplicatedEntries[i].ItemDefinition;
		if (!ItemDef || IsKeycardDef(ItemDef))
			continue;
		if (ItemDef->IsA(UFortWeaponMeleeItemDefinition::StaticClass()) || ItemDef->IsA(UFortAmmoItemDefinition::StaticClass()))
			continue;
		SpawnPickup(PC->Pawn->K2_GetActorLocation(), &PC->Inventory->Inventory.ReplicatedEntries[i], EFortPickupSourceTypeFlag::Other, EFortPickupSpawnSource::PlayerElimination);
		if (ItemDef->IsA(UFortWeaponRangedItemDefinition::StaticClass()))
		{
			UFortWeaponRangedItemDefinition* Def = (UFortWeaponRangedItemDefinition*)ItemDef;
			SpawnPickup(PC->Pawn->K2_GetActorLocation(), Def->GetAmmoWorldItemDefinition_BP(), GetAmmoForDef(Def) * 2, GetAmmoForDef(Def), EFortPickupSourceTypeFlag::Other, EFortPickupSpawnSource::PlayerElimination);
		}
	}

	for (size_t i = 0; i < Bots.size(); i++)
	{
		auto bot = Bots[i];
		if (bot && bot->PC == PC)
		{
			if (bot->BossIndex >= 0 && bot->BossIndex < BOSS_COUNT && BossBotPtr[bot->BossIndex] == bot)
				BossBotPtr[bot->BossIndex] = nullptr;
			for (size_t j = 0; j < Bots.size(); j++)
			{
				if (Bots[j] && Bots[j]->FollowBoss == bot)
					Bots[j]->FollowBoss = nullptr;
			}
			Bots.erase(Bots.begin() + i);
			break;
		}
	}

	OnPossessedPawnDiedOG(PC, DamagedActor, Damage, InstigatedBy, DamageCauser, HitLocation, HitComp, BoneName, Momentum);

	AFortGameModeAthena* GameMode = GetGameMode();
	if (GameMode)
	{
		for (int i = GameMode->AliveBots.Num() - 1; i >= 0; i--)
		{
			if (GameMode->AliveBots[i] == (AFortAthenaAIBotController*)PC)
				GameMode->AliveBots.RemoveSingle(i);
		}
	}
	SyncMatchCounts();

	if (bShouldDropBossKeycard && DeadBossIndex >= 0)
	{
		if (!BossKeycardDef)
		{
			Log(std::string("Bosses: ERROR missing keycard item definition for ") + BossName(DeadBossIndex));
		}
		else
		{
			// Remove any keycard item/tag that the native death path added directly to the killer.
			if (!bKillerHadKeycard)
			{
				if (KillerHumanPC && !KillerHumanPC->IsActorBeingDestroyed())
				{
					if (KillerHumanPC->WorldInventory)
					{
						for (int i = KillerHumanPC->WorldInventory->Inventory.ReplicatedEntries.Num() - 1; i >= 0; i--)
						{
							FFortItemEntry& Entry = KillerHumanPC->WorldInventory->Inventory.ReplicatedEntries[i];
							if (Entry.ItemDefinition == BossKeycardDef)
								Remove((AFortPlayerController*)KillerHumanPC, Entry.ItemGuid);
						}
					}
					AActor* KillerPawn = KillerHumanPC->MyFortPawn ? (AActor*)KillerHumanPC->MyFortPawn : (AActor*)KillerHumanPC->Pawn;
					ApplyKeycardOwnershipTag(KillerPawn, BossKeycardDef, false);
				}
				if (KillerBotPC && !KillerBotPC->IsActorBeingDestroyed())
				{
					RemoveKeycardFromAIBotIfGranted(KillerBotPC, BossKeycardDef);
					ApplyKeycardOwnershipTag((AActor*)KillerBotPC->Pawn, BossKeycardDef, false);
				}
			}

			int PickupsNow = CountKeycardPickupsNear(BossKeycardDef, BossKeycardLoc);
			if (PickupsNow <= KeycardPickupsBeforeOG)
			{
				AFortPickupAthena* Drop = SpawnPickup(BossKeycardLoc, BossKeycardDef, 1, 0, EFortPickupSourceTypeFlag::Other, EFortPickupSpawnSource::PlayerElimination);
				if (Drop)
					Log(std::string("Bosses: Dropped keycard ") + BossKeycardDef->GetName() + " for " + BossName(DeadBossIndex));
				else
					Log(std::string("Bosses: ERROR failed to spawn keycard pickup for ") + BossName(DeadBossIndex));
			}
		}
		BossKeycardDropped[DeadBossIndex] = true;
	}
}

AFortPlayerPawnAthena* (*SpawnBotOG)(UFortServerBotManagerAthena* BotManager, FVector SpawnLoc, FRotator SpawnRot, UFortAthenaAIBotCustomizationData* BotData, FFortAthenaAIBotRunTimeCustomizationData RuntimeBotData);
AFortPlayerPawnAthena* SpawnBot(UFortServerBotManagerAthena* BotManager, FVector SpawnLoc, FRotator SpawnRot, UFortAthenaAIBotCustomizationData* BotData, FFortAthenaAIBotRunTimeCustomizationData RuntimeBotData);

static std::string ToLowerStr(std::string S)
{
	for (size_t i = 0; i < S.size(); i++)
	{
		if (S[i] >= 'A' && S[i] <= 'Z')
			S[i] = (char)(S[i] - 'A' + 'a');
	}
	return S;
}

static int IdentifyBossIndex(const std::string& RawName)
{
	std::string Name = ToLowerStr(RawName);
	if (Name.find("hdp") != std::string::npos || Name.find("deadpool") != std::string::npos || Name.find("yacht") != std::string::npos)
		return BOSS_DEADPOOL;
	if (Name.find("hmw") != std::string::npos || Name.find("meowscles") != std::string::npos || Name.find("meow") != std::string::npos || Name.find("boxfactory") != std::string::npos)
		return BOSS_MEOWSCLES;
	if (Name.find("midas") != std::string::npos || Name.find("agency") != std::string::npos)
		return BOSS_MIDAS;
	if (Name.find("skye") != std::string::npos || Name.find("shark") != std::string::npos)
		return BOSS_SKYE;
	if (Name.find("tina") != std::string::npos || Name.find("tnt") != std::string::npos || Name.find("rig") != std::string::npos)
		return BOSS_TNTINA;
	return -1;
}

static const char* BossName(int Idx)
{
	switch (Idx)
	{
	case BOSS_DEADPOOL: return "Deadpool";
	case BOSS_MEOWSCLES: return "Meowscles";
	case BOSS_MIDAS: return "Midas";
	case BOSS_SKYE: return "Skye";
	case BOSS_TNTINA: return "TNTina";
	}
	return "Unknown";
}

static const char* BossBotDataCandidate(int Idx, int Slot)
{
	static const char* Names[BOSS_COUNT][8] = {
		{ "BotData_MANG_POI_HDP", "BotData_MANG_POI_Deadpool", "BotData_MANG_POI_Yacht", nullptr },
		{ "BotData_MANG_POI_HMW", "BotData_MANG_POI_Meowscles", "BotData_MANG_POI_BoxFactory", "BotData_MANG_POI_Box", nullptr },
		{ "BotData_MANG_POI_Midas", "BotData_MANG_POI_Agency", "BotData_MANG_POI_HDA", nullptr },
		{ "BotData_MANG_POI_Skye", "BotData_MANG_POI_Shark", "BotData_MANG_POI_HDS", nullptr },
		{ "BotData_MANG_POI_Tina", "BotData_MANG_POI_Rig", "BotData_MANG_POI_HDR", nullptr }
	};
	if (Idx < 0 || Idx >= BOSS_COUNT || Slot < 0 || Slot >= 8)
		return nullptr;
	return Names[Idx][Slot];
}

static const char* BossMythicName(int Idx)
{
	switch (Idx)
	{
	case BOSS_DEADPOOL: return "Pistol_Donut";
	case BOSS_MEOWSCLES: return "Boss_Meow";
	case BOSS_MIDAS: return "Boss_Midas";
	case BOSS_SKYE: return "Boss_Adventure_AR";
	case BOSS_TNTINA: return "Boss_Tina";
	}
	return "";
}

static bool BossBotDataMatchesMythic(UFortAthenaAIBotCustomizationData* Data, int Idx)
{
	if (!Data || !Data->StartupInventory)
		return false;
	const char* Want = BossMythicName(Idx);
	if (!Want || !*Want)
		return false;
	for (int32 i = 0; i < Data->StartupInventory->Items.Num(); i++)
	{
		UFortItemDefinition* Item = Data->StartupInventory->Items[i];
		if (Item && Item->GetName().find(Want) != std::string::npos)
			return true;
	}
	return false;
}

static void ResetBossStateForGameState(AFortGameStateAthena* GS)
{
	if (!GS || BossSpawnGameState == GS)
		return;
	BossSpawnGameState = GS;
	bBossSpawnsFinished = false;
	HenchmanBotDataCache = nullptr;
	NextBossBodyguardAttemptTime = 0.f;
	for (int i = 0; i < BOSS_COUNT; i++)
	{
		BossSpawnedOnce[i] = false;
		BossBodyguardsSpawned[i] = false;
		BossSpawnAttempts[i] = 0;
		BossBotPtr[i] = nullptr;
		BossBotDataCache[i] = nullptr;
		BossKeycardDropped[i] = false;
	}
	for (int i = 0; i < 5; i++)
	{
		BossKeycardDefs[i] = nullptr;
		BossKeycardTags[i].TagName.ComparisonIndex = 0;
		BossKeycardTags[i].TagName.Number = 0;
	}
	bKeycardScanComplete = false;
}

static UFortAthenaAIBotCustomizationData* FindBossBotData(int Idx)
{
	if (Idx < 0 || Idx >= BOSS_COUNT)
		return nullptr;
	if (BossBotDataCache[Idx])
		return BossBotDataCache[Idx];

	UFortAthenaAIBotCustomizationData* NameFallback = nullptr;
	for (int i = 0; i < UObject::GObjects->Num(); i++)
	{
		UObject* Obj = UObject::GObjects->GetByIndex(i);
		if (!Obj || !Obj->Class || Obj->Class->DefaultObject == Obj)
			continue;
		if (!Obj->IsA(UFortAthenaAIBotCustomizationData::StaticClass()))
			continue;
		auto Data = (UFortAthenaAIBotCustomizationData*)Obj;
		if (!Data->StartupInventory)
			continue;
		if (BossBotDataMatchesMythic(Data, Idx))
		{
			BossBotDataCache[Idx] = Data;
			return Data;
		}
		if (!NameFallback && IdentifyBossIndex(Data->GetFullName()) == Idx && Data->CharacterCustomization)
			NameFallback = Data;
	}

	for (int Slot = 0; ; Slot++)
	{
		const char* Name = BossBotDataCandidate(Idx, Slot);
		if (!Name)
			break;
		std::string Path = std::string("/Game/Athena/AI/MANG/BotData/") + Name + "." + Name;
		auto Data = StaticLoadObject<UFortAthenaAIBotCustomizationData>(Path.c_str());
		if (!Data || !Data->StartupInventory)
			continue;
		if (BossBotDataMatchesMythic(Data, Idx))
		{
			BossBotDataCache[Idx] = Data;
			return Data;
		}
		if (!NameFallback && IdentifyBossIndex(Data->GetFullName()) == Idx && Data->CharacterCustomization)
			NameFallback = Data;
	}

	if (NameFallback)
	{
		BossBotDataCache[Idx] = NameFallback;
		return NameFallback;
	}

	const char* Fallbacks[2] = { "BotData_MANG_POI_HDP", "BotData_MANG_POI_HMW" };
	for (int f = 0; f < 2; f++)
	{
		std::string Path = std::string("/Game/Athena/AI/MANG/BotData/") + Fallbacks[f] + "." + Fallbacks[f];
		auto Data = StaticLoadObject<UFortAthenaAIBotCustomizationData>(Path.c_str());
		if (Data && Data->StartupInventory && Data->CharacterCustomization)
		{
			Log(std::string("Bosses: Missing specific BotData for ") + BossName(Idx) + "; using fallback " + Fallbacks[f]);
			BossBotDataCache[Idx] = Data;
			return Data;
		}
	}

	Log(std::string("Bosses: ERROR missing BotData for ") + BossName(Idx));
	return nullptr;
}

static UFortAthenaAIBotCustomizationData* FindHenchmanBotData()
{
	if (HenchmanBotDataCache)
		return HenchmanBotDataCache;

	UFortAthenaAIBotCustomizationData* NameFallback = nullptr;
	for (int i = 0; i < UObject::GObjects->Num(); i++)
	{
		UObject* Obj = UObject::GObjects->GetByIndex(i);
		if (!Obj || !Obj->Class || Obj->Class->DefaultObject == Obj)
			continue;
		if (!Obj->IsA(UFortAthenaAIBotCustomizationData::StaticClass()))
			continue;
		auto Data = (UFortAthenaAIBotCustomizationData*)Obj;
		if (!Data->StartupInventory || !Data->CharacterCustomization)
			continue;
		bool bIsBossData = IdentifyBossIndex(Data->GetFullName()) >= 0;
		for (int b = 0; b < BOSS_COUNT && !bIsBossData; b++)
		{
			if (BossBotDataMatchesMythic(Data, b))
				bIsBossData = true;
		}
		if (bIsBossData)
			continue;
		UFortItemDefinition* Char = (UFortItemDefinition*)Data->CharacterCustomization->CustomizationLoadout.Character;
		std::string CharName = Char ? Char->GetName() : std::string();
		if (CharName.find("Henchman") != std::string::npos)
		{
			HenchmanBotDataCache = Data;
			return Data;
		}
		std::string Full = Data->GetFullName();
		if (!NameFallback && (Full.find("Hench") != std::string::npos || Full.find("DangerGrape") != std::string::npos ||
			Full.find("FrenchYedoc") != std::string::npos || Full.find("Guard") != std::string::npos))
			NameFallback = Data;
	}

	const char* Candidates[] = { "BotData_MANG_POI_Henchman", "BotData_MANG_POI_Hench", "BotData_MANG_POI_Guard", "BotData_MANG_POI_HenchmanGood", "BotData_MANG_POI_HenchmanBad" };
	for (int c = 0; c < 5; c++)
	{
		std::string Path = std::string("/Game/Athena/AI/MANG/BotData/") + Candidates[c] + "." + Candidates[c];
		auto Data = StaticLoadObject<UFortAthenaAIBotCustomizationData>(Path.c_str());
		if (Data && Data->StartupInventory && Data->CharacterCustomization)
		{
			HenchmanBotDataCache = Data;
			return Data;
		}
	}
	if (NameFallback)
	{
		HenchmanBotDataCache = NameFallback;
		return NameFallback;
	}
	const char* Fallbacks[2] = { "BotData_MANG_POI_HDP", "BotData_MANG_POI_HMW" };
	for (int f = 0; f < 2; f++)
	{
		std::string Path = std::string("/Game/Athena/AI/MANG/BotData/") + Fallbacks[f] + "." + Fallbacks[f];
		auto Data = StaticLoadObject<UFortAthenaAIBotCustomizationData>(Path.c_str());
		if (Data && Data->StartupInventory && Data->CharacterCustomization)
		{
			Log(std::string("Bosses: ERROR missing bodyguard BotData; using fallback ") + Fallbacks[f]);
			HenchmanBotDataCache = Data;
			return Data;
		}
	}
	Log("Bosses: ERROR missing bodyguard BotData");
	return nullptr;
}

static bool ResolveBossSpawnLocation(int Idx, FVector& OutLoc)
{
	AFortGameStateAthena* GS = GetGameState();
	if (GS && GS->PoiManager)
	{
		AFortPoiManager* PoiManager = GS->PoiManager;
		for (int32 v = 0; v < PoiManager->AllPoiVolumes.Num(); v++)
		{
			AFortPoiVolume* Vol = PoiManager->AllPoiVolumes[v];
			if (!Vol || Vol->IsActorBeingDestroyed())
				continue;
			std::string Hay = Vol->GetName() + " " + Vol->GetFullName();
			for (int32 t = 0; t < Vol->LocationTags.GameplayTags.Num(); t++)
				Hay += " " + Vol->LocationTags.GameplayTags[t].TagName.ToString();
			Hay = ToLowerStr(Hay);
			bool bMatch = false;
			switch (Idx)
			{
			case BOSS_DEADPOOL: bMatch = Hay.find("yacht") != std::string::npos || Hay.find("deadpool") != std::string::npos; break;
			case BOSS_MEOWSCLES: bMatch = Hay.find("boxfactory") != std::string::npos || Hay.find("box_factory") != std::string::npos || (Hay.find("box") != std::string::npos && Hay.find("factory") != std::string::npos) || Hay.find("meowscles") != std::string::npos; break;
			case BOSS_MIDAS: bMatch = Hay.find("agency") != std::string::npos; break;
			case BOSS_SKYE: bMatch = Hay.find("shark") != std::string::npos; break;
			case BOSS_TNTINA: bMatch = Hay.find("therig") != std::string::npos || Hay.find("the_rig") != std::string::npos || Hay.find("poi.rig") != std::string::npos || Hay.find(".rig") != std::string::npos; break;
			}
			if (!bMatch)
				continue;
			FVector Origin{}, Extent{};
			Vol->GetActorBounds(false, &Origin, &Extent, false);
			if (Origin.X == 0.f && Origin.Y == 0.f)
				Origin = Vol->K2_GetActorLocation();
			OutLoc = Origin;
			OutLoc.Z = Origin.Z + 150.f;
			if (OutLoc.Z < 300.f)
				OutLoc.Z = 1000.f;
			Log(std::string("Bosses: POI for ") + BossName(Idx) + " found at " + Vol->GetName());
			return true;
		}
	}

	switch (Idx)
	{
	case BOSS_DEADPOOL: OutLoc = FVector(-69728.f, 81376.f, 5684.f); break;
	case BOSS_MEOWSCLES: OutLoc = FVector(-55000.f, -55000.f, 2000.f); break;
	case BOSS_MIDAS: OutLoc = FVector(0.f, 0.f, 2000.f); break;
	case BOSS_SKYE: OutLoc = FVector(55000.f, 75000.f, 2000.f); break;
	case BOSS_TNTINA: OutLoc = FVector(55000.f, -55000.f, 2000.f); break;
	}
	Log(std::string("Bosses: ERROR missing spawn point/POI for ") + BossName(Idx) + "; using fallback location");
	return false;
}

static void SetupBossTeam(Bot* bot, int Team)
{
	if (!bot || !bot->PC || !bot->PC->PlayerState)
		return;
	auto PS = (AFortPlayerStateAthena*)bot->PC->PlayerState;
	*(uint8*)(__int64(PS) + 0xE60) = (uint8)Team;
	*(uint8*)(__int64(PS) + 0xFDC) = 0;
	PS->OnRep_SquadId();
	PS->OnRep_TeamIndex(0);
	PS->OnRep_PlayerTeam();
	PS->OnRep_PlayerTeamPrivate();
}

static void GiveBossLoadout(Bot* bot, int Idx)
{
	if (!bot || !bot->Pawn || !bot->PC || !bot->PC->Inventory)
		return;
	static const char* PrimaryPaths[BOSS_COUNT] = {
		"/Game/Athena/Items/Weapons/WID_Pistol_Donut.WID_Pistol_Donut",
		"/Game/Athena/Items/Weapons/Boss/WID_Boss_Meow_HA.WID_Boss_Meow_HA",
		"/Game/Athena/Items/Weapons/Boss/WID_Boss_Midas.WID_Boss_Midas",
		"/Game/Athena/Items/Weapons/Boss/WID_Boss_Adventure_AR.WID_Boss_Adventure_AR",
		"/Game/Athena/Items/Weapons/Boss/WID_Boss_Tina.WID_Boss_Tina"
	};
	static const char* PrimaryNames[BOSS_COUNT] = {
		"WID_Pistol_Donut", "WID_Boss_Meow_HA", "WID_Boss_Midas", "WID_Boss_Adventure_AR", "WID_Boss_Tina"
	};
	auto GiveWeapon = [&](const char* Path)
	{
		if (!Path)
			return;
		auto Def = StaticLoadObject<UFortWeaponItemDefinition>(Path);
		if (!Def)
		{
			Log(std::string("Bosses: ERROR could not load weapon ") + Path);
			return;
		}
		if (bot->FindEntryByNameSubstring(Def->GetName().c_str()))
			return;
		bot->GiveItem(Def);
		auto Ammo = Def->GetAmmoWorldItemDefinition_BP();
		if (Ammo && Ammo != (UFortItemDefinition*)Def)
			bot->GiveItem(Ammo, 99999);
	};
	GiveWeapon(PrimaryPaths[Idx]);
	GiveWeapon("/Game/Athena/Items/Weapons/WID_Shotgun_SemiAuto_Athena_VR_Ore_T03.WID_Shotgun_SemiAuto_Athena_VR_Ore_T03");
	if (Idx == BOSS_SKYE)
		GiveWeapon("/Game/Athena/Items/Weapons/Boss/WID_Boss_Adventure_GH.WID_Boss_Adventure_GH");
	else if (Idx == BOSS_TNTINA)
		GiveWeapon("/Game/Athena/Items/Weapons/WID_Assault_Auto_Athena_UC_Ore_T03.WID_Assault_Auto_Athena_UC_Ore_T03");

	auto GiveConsumable = [&](const char* Path, int Count)
	{
		auto Def = StaticLoadObject<UFortItemDefinition>(Path);
		if (Def && !bot->FindEntryByNameSubstring(Def->GetName().c_str()))
			bot->GiveItem(Def, Count);
	};
	GiveConsumable("/Game/Athena/Items/Consumables/ShieldSmall/Athena_ShieldSmall.Athena_ShieldSmall", 3);
	GiveConsumable("/Game/Athena/Items/Consumables/Flopper/Effective/WID_Athena_Flopper_Effective.WID_Athena_Flopper_Effective", 3);

	FFortItemEntry* Primary = bot->FindEntryByNameSubstring(PrimaryNames[Idx]);
	if (!Primary)
		Primary = bot->FindEntryByNameSubstring("Boss_Tina");
	if (Primary && Primary->ItemDefinition && Primary->ItemDefinition->IsA(UFortWeaponRangedItemDefinition::StaticClass()))
		bot->Pawn->EquipWeaponDefinition((UFortWeaponItemDefinition*)Primary->ItemDefinition, Primary->ItemGuid);
}

static void SetupBossBot(Bot* bot, int Idx, UFortAthenaAIBotCustomizationData* BotData, FVector SpawnLoc)
{
	if (!bot || Idx < 0 || Idx >= BOSS_COUNT)
		return;
	ResetBossStateForGameState(GetGameState());
	BossSpawnedOnce[Idx] = true;
	BossBotPtr[Idx] = bot;
	bot->BossIndex = Idx;
	bot->bIsBoss = true;
	SetupBossTeam(bot, BossTeamBase + Idx);
	if (bot->Pawn)
	{
		bot->Pawn->SetMaxHealth(100.f);
		bot->Pawn->SetHealth(100.f);
		bot->Pawn->SetMaxShield(400.f);
		bot->Pawn->SetShield(400.f);
	}
	bot->InitPatrol(BotData, SpawnLoc, true, nullptr);
	bot->AreaRadius = 2400.f;
	bot->LeashRadius = 3800.f;
	bot->PatrolMoveTimeout = 24.f;
	GiveBossLoadout(bot, Idx);
	bot->LastHealth = 100.f;
	bot->LastShield = 400.f;
	Log(std::string("Bosses: Spawned ") + BossName(Idx));
}

static void SetupBodyguardBot(Bot* bot, int BossIdx, UFortAthenaAIBotCustomizationData* BotData, FVector SpawnLoc)
{
	if (!bot || BossIdx < 0 || BossIdx >= BOSS_COUNT)
		return;
	Bot* Boss = BossBotPtr[BossIdx];
	bot->BossIndex = -1;
	bot->bIsBoss = false;
	SetupBossTeam(bot, BossTeamBase + BossIdx);
	if (bot->Pawn)
	{
		bot->Pawn->SetMaxHealth(100.f);
		bot->Pawn->SetHealth(100.f);
		bot->Pawn->SetMaxShield(100.f);
		bot->Pawn->SetShield(100.f);
	}
	bot->InitPatrol(BotData, SpawnLoc, false, Boss);
	bot->bIsBoss = false;
	if (Boss)
	{
		bot->AreaCenter = Boss->AreaCenter;
		bot->AreaRadius = Boss->AreaRadius;
		bot->LeashRadius = Boss->LeashRadius;
	}
	bool bHasGun = false;
	if (bot->PC && bot->PC->Inventory)
	{
		for (int i = 0; i < bot->PC->Inventory->Inventory.ReplicatedEntries.Num(); i++)
		{
			auto Def = bot->PC->Inventory->Inventory.ReplicatedEntries[i].ItemDefinition;
			if (Def && Def->IsA(UFortWeaponRangedItemDefinition::StaticClass()))
			{
				bHasGun = true;
				break;
			}
		}
	}
	if (!bHasGun && bot->PC && bot->PC->Inventory)
	{
		auto Def = StaticLoadObject<UFortWeaponItemDefinition>("/Game/Athena/Items/Weapons/WID_Assault_Auto_Athena_UC_Ore_T03.WID_Assault_Auto_Athena_UC_Ore_T03");
		if (Def)
		{
			bot->GiveItem(Def);
			if (Def->GetAmmoWorldItemDefinition_BP())
				bot->GiveItem(Def->GetAmmoWorldItemDefinition_BP(), 99999);
		}
	}
	bot->LastHealth = 100.f;
	bot->LastShield = 100.f;
}

static bool SpawnBossByIndex(int Idx)
{
	AFortGameModeAthena* GM = GetGameMode();
	if (!GM || !GM->ServerBotManager)
		return false;
	auto Data = FindBossBotData(Idx);
	if (!Data)
		return false;
	FVector SpawnLoc{};
	ResolveBossSpawnLocation(Idx, SpawnLoc);
	FRotator Rot{};
	Rot.Yaw = 180.f;
	FFortAthenaAIBotRunTimeCustomizationData RuntimeData{};
	RuntimeData.CustomSquadId = (uint8)(BossTeamBase + Idx);
	RuntimeData.bHasCustomSquadId = true;
	bSpawningManagedBoss = true;
	ManagedBossSpawnIndex = Idx;
	AFortPlayerPawnAthena* Pawn = SpawnBot(GM->ServerBotManager, SpawnLoc, Rot, Data, RuntimeData);
	bSpawningManagedBoss = false;
	ManagedBossSpawnIndex = -1;
	if (!Pawn)
	{
		Log(std::string("Bosses: ERROR failed to spawn ") + BossName(Idx));
		return false;
	}
	return true;
}

static void SpawnBossBodyguards(int Idx)
{
	if (Idx < 0 || Idx >= BOSS_COUNT || BossBodyguardsSpawned[Idx])
		return;
	AFortGameModeAthena* GM = GetGameMode();
	Bot* Boss = BossBotPtr[Idx];
	if (!GM || !GM->ServerBotManager || !Boss || !Boss->Pawn || Boss->bIsDBNOPawn())
	{
		BossBodyguardsSpawned[Idx] = true;
		return;
	}
	auto HenchData = FindHenchmanBotData();
	if (!HenchData)
	{
		Log(std::string("Bosses: ERROR missing bodyguard BotData for ") + BossName(Idx));
		return;
	}
	FVector Center = Boss->Pawn->K2_GetActorLocation();
	bool bSpawnedAny = false;
	for (int b = 0; b < 3; b++)
	{
		float Angle = (6.2831853f * (float)b) / 3.f + 0.4f;
		FVector Loc = Center;
		Loc.X += cosf(Angle) * 320.f;
		Loc.Y += sinf(Angle) * 320.f;
		Loc.Z += 20.f;
		if (Boss->AreaRadius > 100.f)
			Loc = Boss->ClampToArea(Loc);
		FRotator Rot{};
		Rot.Yaw = Angle * 57.29578f;
		FFortAthenaAIBotRunTimeCustomizationData RD{};
		RD.CustomSquadId = (uint8)(BossTeamBase + Idx);
		RD.bHasCustomSquadId = true;
		bSpawningBossBodyguard = true;
		ManagedBodyguardBossIndex = Idx;
		AFortPlayerPawnAthena* GP = SpawnBot(GM->ServerBotManager, Loc, Rot, HenchData, RD);
		bSpawningBossBodyguard = false;
		ManagedBodyguardBossIndex = -1;
		if (GP)
			bSpawnedAny = true;
		else
			Log(std::string("Bosses: ERROR failed to spawn bodyguard for ") + BossName(Idx));
	}
	if (bSpawnedAny)
		BossBodyguardsSpawned[Idx] = true;
}

static void TickBossSpawns()
{
	AFortGameStateAthena* GS = GetGameState();
	AFortGameModeAthena* GM = GetGameMode();
	if (!GS || !GM || !GM->ServerBotManager)
		return;
	ResetBossStateForGameState(GS);
	if (bBossSpawnsFinished)
		return;
	if (GS->GamePhase < EAthenaGamePhase::Aircraft)
		return;

	bool bAllSpawned = true;
	bool bAllBodyguards = true;
	for (int i = 0; i < BOSS_COUNT; i++)
	{
		if (!BossSpawnedOnce[i])
		{
			for (size_t b = 0; b < Bots.size(); b++)
			{
				auto Existing = Bots[b];
				if (Existing && Existing->BossIndex == i && Existing->Pawn && !Existing->bIsDBNOPawn())
				{
					BossSpawnedOnce[i] = true;
					BossBotPtr[i] = Existing;
					break;
				}
			}
		}
		if (!BossSpawnedOnce[i] && BossSpawnAttempts[i] < 5)
		{
			BossSpawnAttempts[i]++;
			SpawnBossByIndex(i);
		}
		if (!BossSpawnedOnce[i])
		{
			bAllSpawned = false;
			if (BossSpawnAttempts[i] >= 5)
				Log(std::string("Bosses: ERROR could not spawn ") + BossName(i) + " after retries");
			continue;
		}
		if (!BossBodyguardsSpawned[i])
		{
			float Now = GetStatics()->GetTimeSeconds(GetWorld());
			if (Now >= NextBossBodyguardAttemptTime)
			{
				SpawnBossBodyguards(i);
				NextBossBodyguardAttemptTime = Now + 2.0f;
			}
			if (!BossBodyguardsSpawned[i])
				bAllBodyguards = false;
		}
	}
	if (bAllSpawned && bAllBodyguards)
	{
		bBossSpawnsFinished = true;
		Log("Bosses: All five bosses and bodyguards spawned for this match");
	}
}

AFortPlayerPawnAthena* SpawnBot(UFortServerBotManagerAthena* BotManager, FVector SpawnLoc, FRotator SpawnRot, UFortAthenaAIBotCustomizationData* BotData, FFortAthenaAIBotRunTimeCustomizationData RuntimeBotData)
{
	if (__int64(_ReturnAddress()) - __int64(GetModuleHandleW(0)) == 0x1A4153F)
		return SpawnBotOG(BotManager, SpawnLoc, SpawnRot, BotData, RuntimeBotData);

	if (!BotData)
		return SpawnBotOG(BotManager, SpawnLoc, SpawnRot, BotData, RuntimeBotData);

	cout << BotData->GetFullName() << endl;

	if (BotData->GetFullName().contains("MANG_POI_Yacht"))
	{
		BotData = StaticLoadObject<UFortAthenaAIBotCustomizationData>("/Game/Athena/AI/MANG/BotData/BotData_MANG_POI_HDP.BotData_MANG_POI_HDP");
	}

	int SpawnBossIdx = -1;
	if (bSpawningBossBodyguard)
	{
		// Bodyguards use the normal henchman data path.
	}
	else if (bSpawningManagedBoss)
	{
		SpawnBossIdx = ManagedBossSpawnIndex;
	}
	else
	{
		SpawnBossIdx = IdentifyBossIndex(BotData->GetFullName());
		if (SpawnBossIdx >= 0)
		{
			ResetBossStateForGameState(GetGameState());
			if (BossSpawnedOnce[SpawnBossIdx])
			{
				auto HenchData = FindHenchmanBotData();
				if (HenchData)
				{
					BotData = HenchData;
					SpawnBossIdx = -1;
				}
			}
		}
	}

	if (!BotData || !BotData->CharacterCustomization || !BotData->CharacterCustomization->CustomizationLoadout.Character)
		return SpawnBotOG(BotManager, SpawnLoc, SpawnRot, BotData, RuntimeBotData);

	if (BotData->CharacterCustomization->CustomizationLoadout.Character->GetName() == "CID_556_Athena_Commando_F_RebirthDefaultA")
	{
		std::string Tag = RuntimeBotData.PredefinedCosmeticSetTag.TagName.ToString();
		if (Tag == "Athena.Faction.Alter") {
			BotData->CharacterCustomization->CustomizationLoadout.Character = StaticLoadObject<UAthenaCharacterItemDefinition>("/Game/Athena/Items/Cosmetics/Characters/CID_NPC_Athena_Commando_M_HenchmanBad.CID_NPC_Athena_Commando_M_HenchmanBad");
		}
		else if (Tag == "Athena.Faction.Ego") {
			BotData->CharacterCustomization->CustomizationLoadout.Character = StaticLoadObject<UAthenaCharacterItemDefinition>("/Game/Athena/Items/Cosmetics/Characters/CID_NPC_Athena_Commando_M_HenchmanGood.CID_NPC_Athena_Commando_M_HenchmanGood");
		}
	}

	AActor* SpawnLocator = SpawnActor<ADefaultPawn>(SpawnLoc, SpawnRot);
	AFortPlayerPawnAthena* Ret = BotMutator->SpawnBot(BotData->PawnClass, SpawnLocator, SpawnLoc, SpawnRot, true);
	if (!Ret)
	{
		SpawnLocator->K2_DestroyActor();
		return nullptr;
	}
	AFortAthenaAIBotController* PC = (AFortAthenaAIBotController*)Ret->Controller;
	if (!PC)
	{
		SpawnLocator->K2_DestroyActor();
		return Ret;
	}
	PC->CosmeticLoadoutBC = BotData->CharacterCustomization->CustomizationLoadout;
	if (BotData->CharacterCustomization->CustomizationLoadout.Character->HeroDefinition)
	for (size_t i = 0; i < BotData->CharacterCustomization->CustomizationLoadout.Character->HeroDefinition->Specializations.Num(); i++)
	{
		UFortHeroSpecialization* Spec = StaticLoadObject<UFortHeroSpecialization>(Conv_NameToString(BotData->CharacterCustomization->CustomizationLoadout.Character->HeroDefinition->Specializations[i].ObjectID.AssetPathName).ToString());

		if (Spec)
		{
			for (size_t i = 0; i < Spec->CharacterParts.Num(); i++)
			{
				UCustomCharacterPart* Part = StaticLoadObject<UCustomCharacterPart>(Conv_NameToString(Spec->CharacterParts[i].ObjectID.AssetPathName).ToString());
				if (Part)
					Ret->ServerChoosePart(Part->CharacterPartType, Part);
			}
		}
	}

	// Apply backpack parts directly to the pawn (do not touch PlayerState CharacterData on bots).
	if (BotData->CharacterCustomization->CustomizationLoadout.Backpack)
	{
		UAthenaBackpackItemDefinition* Backpack = BotData->CharacterCustomization->CustomizationLoadout.Backpack;
		for (size_t i = 0; i < Backpack->CharacterParts.Num(); i++)
		{
			UCustomCharacterPart* Part = Backpack->CharacterParts[i];
			if (Part)
				Ret->ServerChoosePart(Part->CharacterPartType, Part);
		}
	}

	Ret->CosmeticLoadout = BotData->CharacterCustomization->CustomizationLoadout;
	Ret->OnRep_CosmeticLoadout();

	cout << BotData->CharacterCustomization->CustomizationLoadout.Character->GetName() << endl;

	SpawnLocator->K2_DestroyActor();
	DWORD CustomSquadId = RuntimeBotData.CustomSquadId;
	BYTE TrueByte = 1;
	BYTE FalseByte = 0;
	BotManagerSetupStuffIdk(__int64(BotManager), __int64(Ret), __int64(BotData->BehaviorTree), 0, &CustomSquadId, 0, __int64(BotData->StartupInventory), __int64(BotData->BotNameSettings), 0, &FalseByte, 0, &TrueByte, RuntimeBotData);
	EnsureBotRegistered((AController*)PC);

	if (bSpawningPlayerBot)
		return Ret;

	Bot* bot = new Bot(Ret);
	bot->InitPatrol(BotData, SpawnLoc);
	bot->LastHealth = Ret->GetHealth();
	bot->LastShield = Ret->GetShield();

	for (size_t i = 0; BotData->StartupInventory && i < BotData->StartupInventory->Items.Num(); i++)
	{
		bot->GiveItem(BotData->StartupInventory->Items[i]);
		if (auto Data = Cast<UFortWeaponItemDefinition>(BotData->StartupInventory->Items[i]))
		{
			if (Data->GetAmmoWorldItemDefinition_BP() && Data->GetAmmoWorldItemDefinition_BP() != Data)
			{
				bot->GiveItem(Data->GetAmmoWorldItemDefinition_BP(), 99999);
			}
		}
	}
	bot->bTickEnabled = true;

	if (bSpawningBossBodyguard && ManagedBodyguardBossIndex >= 0 && ManagedBodyguardBossIndex < BOSS_COUNT)
	{
		SetupBodyguardBot(bot, ManagedBodyguardBossIndex, BotData, SpawnLoc);
	}
	else if (bSpawningManagedBoss && ManagedBossSpawnIndex >= 0 && ManagedBossSpawnIndex < BOSS_COUNT)
	{
		SetupBossBot(bot, ManagedBossSpawnIndex, BotData, SpawnLoc);
	}
	else if (SpawnBossIdx >= 0 && SpawnBossIdx < BOSS_COUNT && !BossSpawnedOnce[SpawnBossIdx])
	{
		SetupBossBot(bot, SpawnBossIdx, BotData, SpawnLoc);
	}
	return Ret;
}
