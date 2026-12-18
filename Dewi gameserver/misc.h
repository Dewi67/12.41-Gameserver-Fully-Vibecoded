#pragma once
#include "ue.h"
#include "Inventory.h"
#include "Bots.h"
#include "Looting.h"
#include "PlayerBots.h"
#include <intrin.h>
#include <algorithm>
#include "Quests.h"

static FString FixesStringToFString(const std::string& In)
{
    std::wstring Wide(In.begin(), In.end());
    return FString(Wide.c_str());
}

// ---------------------------------------------------------------------------
// POI discovery (server authoritative, per player)
// ---------------------------------------------------------------------------
static std::map<AFortPlayerControllerAthena*, std::vector<std::string>> PlayerDiscoveredPois;
static float NextPoiScanTime = 0.f;

static void TickPoiDiscovery()
{
    AFortGameStateAthena* GameState = GetGameState();
    AFortGameModeAthena* GameMode = GetGameMode();
    if (!GameState || !GameMode || !GameState->PoiManager || !GetWorld())
        return;

    float Now = GetStatics()->GetTimeSeconds(GetWorld());
    if (Now < NextPoiScanTime)
        return;
    NextPoiScanTime = Now + 0.2f;

    AFortPoiManager* PoiManager = GameState->PoiManager;
    if (PoiManager->AllPoiVolumes.Num() == 0)
        return;

    for (int32 p = 0; p < GameMode->AlivePlayers.Num(); p++)
    {
        AFortPlayerControllerAthena* PC = GameMode->AlivePlayers[p];
        if (!PC || !PC->MyFortPawn || !PC->PlayerState || PC->IsInAircraft())
            continue;
        AFortPawn* Pawn = (AFortPawn*)PC->MyFortPawn;
        if (Pawn->IsDead())
            continue;
        AFortPlayerStateAthena* PS = (AFortPlayerStateAthena*)PC->PlayerState;
        if (PS->bInAircraft || PS->IsPlayerDead())
            continue;

        FVector Loc = Pawn->K2_GetActorLocation();
        UFortControllerComponent_MapDiscoverability* Comp = (UFortControllerComponent_MapDiscoverability*)PC->GetComponentByClass(UFortControllerComponent_MapDiscoverability::StaticClass());
        if (!Comp)
            continue;

        std::vector<std::string>& Discovered = PlayerDiscoveredPois[PC];

        for (int32 v = 0; v < PoiManager->AllPoiVolumes.Num(); v++)
        {
            AFortPoiVolume* Vol = PoiManager->AllPoiVolumes[v];
            if (!Vol || Vol->IsActorBeingDestroyed())
                continue;

            FGameplayTag PoiTag{};
            std::string PoiTagStr;
            for (int32 t = 0; t < Vol->LocationTags.GameplayTags.Num(); t++)
            {
                FGameplayTag& Tag = Vol->LocationTags.GameplayTags[t];
                std::string TagStr = Tag.TagName.ToString();
                if (TagStr.rfind("Athena.Location.POI.", 0) == 0 || TagStr.rfind("Athena.Location.UnnamedPOI.", 0) == 0)
                {
                    PoiTag = Tag;
                    PoiTagStr = TagStr;
                    break;
                }
            }
            if (PoiTagStr.empty())
                continue;

            FVector Origin{}, Extent{};
            Vol->GetActorBounds(false, &Origin, &Extent, false);
            bool bInside = false;
            const float Margin = 100.f;
            if (Extent.X > 50.f || Extent.Y > 50.f)
            {
                // 2D test: works on foot, in vehicles, skydiving and gliding.
                bInside = fabsf(Loc.X - Origin.X) <= Extent.X + Margin && fabsf(Loc.Y - Origin.Y) <= Extent.Y + Margin;
            }
            else
            {
                FVector Center = Origin;
                if (Center.X == 0.f && Center.Y == 0.f)
                    Center = Vol->K2_GetActorLocation();
                float Radius = sqrtf(fmaxf(Vol->CurrentFortPoiVolumeSize, 0.f)) * 0.5f;
                if (Radius < 1500.f)
                    Radius = 3000.f;
                if (Radius > 12000.f)
                    Radius = 12000.f;
                float DX = Loc.X - Center.X;
                float DY = Loc.Y - Center.Y;
                bInside = (DX * DX + DY * DY) <= Radius * Radius;
            }
            if (!bInside)
                continue;

            if (std::find(Discovered.begin(), Discovered.end(), PoiTagStr) != Discovered.end())
                continue;

            FString TagString = FixesStringToFString(PoiTagStr);
            Comp->SetDiscoverStatusByTag(TagString, true);

            bool bEntryFound = false;
            for (int32 e = 0; e < Comp->DiscoveredData.Entries.Num(); e++)
            {
                FPoiDiscoverabilityDataEntry& Entry = Comp->DiscoveredData.Entries[e];
                if (Entry.POITag.TagName.ComparisonIndex == PoiTag.TagName.ComparisonIndex)
                {
                    bEntryFound = true;
                    if (!Entry.bDiscovered)
                    {
                        Entry.bDiscovered = true;
                        Entry.VisitCounter++;
                        Comp->DiscoveredData.MarkItemDirty(Entry);
                    }
                    break;
                }
            }
            if (!bEntryFound)
            {
                FPoiDiscoverabilityDataEntry NewEntry{};
                NewEntry.POITag = PoiTag;
                NewEntry.bDiscovered = true;
                NewEntry.VisitCounter = 1;
                Comp->DiscoveredData.Entries.Add(NewEntry);
                if (Comp->DiscoveredData.Entries.Num() > 0)
                    Comp->DiscoveredData.MarkItemDirty(Comp->DiscoveredData.Entries[Comp->DiscoveredData.Entries.Num() - 1]);
            }

            Discovered.push_back(PoiTagStr);
            Log("PoiDiscovery: discovered " + PoiTagStr);
        }
    }
}

// ---------------------------------------------------------------------------
// Crash pads: server-side swept overlap test
// ---------------------------------------------------------------------------
class ABGA_AppleSun_Apple_Athena_C : public ABuildingGameplayActor
{
public:
    static class UClass* StaticClass()
    {
        static class UClass* Clss = UObject::FindClassFast("BGA_AppleSun_Apple_Athena_C");
        return Clss;
    }
};

struct CrashPadCacheEntry
{
    ABGA_AppleSun_Apple_Athena_C* Pad;
    FVector Origin;
    FVector Extent;
    FVector Forward;
};
static std::vector<CrashPadCacheEntry> CrashPadCache;
static std::vector<AActor*> CrashWorldTargets;
static float NextCrashPadCacheTime = 0.f;
static std::map<AActor*, FVector> CrashTargetLastPos;
static std::map<AActor*, float> CrashTargetCooldownEnd;

static bool FixesSegmentIntersectsBox(const FVector& P0, const FVector& P1, const FVector& BoxMin, const FVector& BoxMax)
{
    float TMin = 0.f;
    float TMax = 1.f;
    float Start[3] = { P0.X, P0.Y, P0.Z };
    float End[3] = { P1.X, P1.Y, P1.Z };
    float MinV[3] = { BoxMin.X, BoxMin.Y, BoxMin.Z };
    float MaxV[3] = { BoxMax.X, BoxMax.Y, BoxMax.Z };
    for (int i = 0; i < 3; i++)
    {
        float Delta = End[i] - Start[i];
        if (fabsf(Delta) < 0.0001f)
        {
            if (Start[i] < MinV[i] || Start[i] > MaxV[i])
                return false;
        }
        else
        {
            float T1 = (MinV[i] - Start[i]) / Delta;
            float T2 = (MaxV[i] - Start[i]) / Delta;
            if (T1 > T2)
            {
                float Tmp = T1;
                T1 = T2;
                T2 = Tmp;
            }
            if (T1 > TMin)
                TMin = T1;
            if (T2 < TMax)
                TMax = T2;
            if (TMin > TMax)
                return false;
        }
    }
    return true;
}

static void CollectCrashTargets(std::vector<AActor*>& Targets)
{
    Targets.clear();
    AFortGameModeAthena* GameMode = GetGameMode();
    if (GameMode)
    {
        for (int32 i = 0; i < GameMode->AlivePlayers.Num(); i++)
        {
            AFortPlayerControllerAthena* PC = GameMode->AlivePlayers[i];
            if (PC && PC->MyFortPawn && !((AFortPawn*)PC->MyFortPawn)->IsDead())
                Targets.push_back((AActor*)PC->MyFortPawn);
        }
        for (int32 i = 0; i < GameMode->AliveBots.Num(); i++)
        {
            AFortAthenaAIBotController* BotPC = GameMode->AliveBots[i];
            if (BotPC && BotPC->Pawn && !((AFortPawn*)BotPC->Pawn)->IsDead() && !((AFortPawn*)BotPC->Pawn)->bIsDBNO)
                Targets.push_back((AActor*)BotPC->Pawn);
        }
    }
    for (size_t i = 0; i < PlayerBots::PlayerBotArray.size(); i++)
    {
        PlayerBots::PlayerBot* Bot = PlayerBots::PlayerBotArray[i];
        if (Bot && Bot->Pawn && !Bot->Pawn->IsDead() && !Bot->Pawn->bIsDBNO)
            Targets.push_back((AActor*)Bot->Pawn);
    }

    for (size_t i = 0; i < CrashWorldTargets.size(); i++)
    {
        AActor* Target = CrashWorldTargets[i];
        if (Target && !Target->IsActorBeingDestroyed())
            Targets.push_back(Target);
    }
}

static void RefreshCrashWorldTargets()
{
    CrashWorldTargets.clear();
    TArray<AActor*> Vehicles;
    GetStatics()->GetAllActorsOfClass(GetWorld(), AFortAthenaVehicle::StaticClass(), &Vehicles);
    for (int32 i = 0; i < Vehicles.Num(); i++)
    {
        if (Vehicles[i] && !Vehicles[i]->IsActorBeingDestroyed())
            CrashWorldTargets.push_back(Vehicles[i]);
    }
    Vehicles.FreeArray();

    TArray<AActor*> PhysicsPawns;
    GetStatics()->GetAllActorsOfClass(GetWorld(), AFortPhysicsPawn::StaticClass(), &PhysicsPawns);
    for (int32 i = 0; i < PhysicsPawns.Num(); i++)
    {
        if (PhysicsPawns[i] && !PhysicsPawns[i]->IsActorBeingDestroyed())
            CrashWorldTargets.push_back(PhysicsPawns[i]);
    }
    PhysicsPawns.FreeArray();
}

static void TickCrashPads()
{
    if (!GetWorld())
        return;
    float Now = GetStatics()->GetTimeSeconds(GetWorld());

    if (Now >= NextCrashPadCacheTime)
    {
        NextCrashPadCacheTime = Now + 0.5f;
        CrashPadCache.clear();
        RefreshCrashWorldTargets();
        TArray<AActor*> Pads;
        GetStatics()->GetAllActorsOfClass(GetWorld(), ABGA_AppleSun_Apple_Athena_C::StaticClass(), &Pads);
        for (int32 i = 0; i < Pads.Num(); i++)
        {
            ABGA_AppleSun_Apple_Athena_C* Pad = (ABGA_AppleSun_Apple_Athena_C*)Pads[i];
            if (!Pad || Pad->IsActorBeingDestroyed())
                continue;
            FVector Origin{}, Extent{};
            Pad->GetActorBounds(false, &Origin, &Extent, false);
            if (Extent.X < 10.f && Extent.Y < 10.f && Extent.Z < 10.f)
            {
                Origin = Pad->K2_GetActorLocation();
                Extent = FVector(120.f, 120.f, 80.f);
            }
            // Actor bounds include the side blockers; keep the launch box near the pad surface.
            Extent.X *= 0.85f;
            Extent.Y *= 0.85f;
            CrashPadCacheEntry Entry{};
            Entry.Pad = Pad;
            Entry.Origin = Origin;
            Entry.Extent = Extent;
            Entry.Forward = Pad->GetActorForwardVector();
            CrashPadCache.push_back(Entry);
        }
        Pads.FreeArray();
    }

    if (CrashPadCache.empty())
        return;

    std::vector<AActor*> Targets;
    CollectCrashTargets(Targets);
    if (Targets.empty())
        return;

    for (size_t t = 0; t < Targets.size(); t++)
    {
        AActor* Target = Targets[t];
        if (!Target || Target->IsActorBeingDestroyed())
            continue;

        FVector Cur = Target->K2_GetActorLocation();
        FVector Prev = Cur;
        auto It = CrashTargetLastPos.find(Target);
        if (It != CrashTargetLastPos.end())
            Prev = It->second;
        CrashTargetLastPos[Target] = Cur;

        float CooldownEnd = 0.f;
        auto CoolIt = CrashTargetCooldownEnd.find(Target);
        if (CoolIt != CrashTargetCooldownEnd.end())
            CooldownEnd = CoolIt->second;
        if (Now < CooldownEnd)
            continue;

        AFortPawn* AsPawn = Target->IsA(AFortPawn::StaticClass()) ? (AFortPawn*)Target : nullptr;
        if (AsPawn && (AsPawn->IsDead() || (AsPawn->IsA(AFortPlayerPawnAthena::StaticClass()) && ((AFortPlayerPawnAthena*)AsPawn)->bIsDBNO)))
            continue;
        // Native overlap already pushed this target up; skip to avoid a double launch.
        if (AsPawn && Target->GetVelocity().Z > 650.f)
            continue;

        for (size_t p = 0; p < CrashPadCache.size(); p++)
        {
            CrashPadCacheEntry& Pad = CrashPadCache[p];
            if (!Pad.Pad || Pad.Pad->IsActorBeingDestroyed())
                continue;
            const float Margin = 25.f;
            FVector BoxMin(Pad.Origin.X - Pad.Extent.X - Margin, Pad.Origin.Y - Pad.Extent.Y - Margin, Pad.Origin.Z - Pad.Extent.Z - Margin);
            FVector BoxMax(Pad.Origin.X + Pad.Extent.X + Margin, Pad.Origin.Y + Pad.Extent.Y + Margin, Pad.Origin.Z + Pad.Extent.Z + 60.f);
            if (!FixesSegmentIntersectsBox(Prev, Cur, BoxMin, BoxMax))
                continue;

            if (AsPawn)
            {
                FVector Launch(0.f, 0.f, 1600.f);
                if (Pad.Forward.X != 0.f || Pad.Forward.Y != 0.f)
                {
                    Launch.X = Pad.Forward.X * 450.f;
                    Launch.Y = Pad.Forward.Y * 450.f;
                }
                AsPawn->LaunchCharacter(Launch, true, true);
            }
            else
            {
                UPrimitiveComponent* Root = (UPrimitiveComponent*)Target->RootComponent;
                if (Root)
                {
                    FVector LaunchVel(0.f, 0.f, 1600.f);
                    if (Pad.Forward.X != 0.f || Pad.Forward.Y != 0.f)
                    {
                        LaunchVel.X = Pad.Forward.X * 300.f;
                        LaunchVel.Y = Pad.Forward.Y * 300.f;
                    }
                    Root->SetPhysicsLinearVelocity(LaunchVel, false, FName());
                }
            }
            CrashTargetCooldownEnd[Target] = Now + 0.75f;
            break;
        }
    }
}

// ---------------------------------------------------------------------------
// Shakedown reveal (server authoritative, target player only)
// ---------------------------------------------------------------------------
struct ShakedownRevealEntry
{
    AFortPlayerControllerAthena* PC;
    AActor* Actor;
    float EndTime;
};
static std::vector<ShakedownRevealEntry> ActiveShakedownReveals;

static void PerformShakedown(AFortPlayerControllerAthena* PC, AFortPawn* TargetPawn)
{
    if (bStormKing || !PC || !TargetPawn || !PC->PlayerState || !GetWorld())
        return;
    AFortGameModeAthena* GameMode = GetGameMode();
    if (!GameMode)
        return;

    UFortControllerComponent_IndicatedActorManagement* Comp = (UFortControllerComponent_IndicatedActorManagement*)PC->GetComponentByClass(UFortControllerComponent_IndicatedActorManagement::StaticClass());
    if (!Comp)
        return;

    float Now = GetStatics()->GetTimeSeconds(GetWorld());
    const float RevealRadius = 6000.f;
    const float RevealDuration = 12.f;
    FVector Center = TargetPawn->K2_GetActorLocation();

    TArray<AActor*> RevealActors;
    auto AddGuard = [&](AActor* Candidate)
    {
        if (!Candidate || Candidate == TargetPawn || Candidate->IsActorBeingDestroyed())
            return;
        if (!Candidate->IsA(AFortPlayerPawnAthena::StaticClass()))
            return;
        AFortPawn* GuardPawn = (AFortPawn*)Candidate;
        if (GuardPawn->IsDead() || GuardPawn->bIsDBNO)
            return;
        for (int32 i = 0; i < RevealActors.Num(); i++)
        {
            if (RevealActors[i] == Candidate)
                return;
        }
        FVector Loc = Candidate->K2_GetActorLocation();
        float DX = Loc.X - Center.X;
        float DY = Loc.Y - Center.Y;
        if (DX * DX + DY * DY <= RevealRadius * RevealRadius)
            RevealActors.Add(Candidate);
    };

    for (int32 i = 0; i < GameMode->AliveBots.Num(); i++)
    {
        AFortAthenaAIBotController* BotPC = GameMode->AliveBots[i];
        if (BotPC && BotPC->Pawn)
            AddGuard((AActor*)BotPC->Pawn);
    }
    for (size_t i = 0; i < PlayerBots::PlayerBotArray.size(); i++)
    {
        if (PlayerBots::PlayerBotArray[i] && PlayerBots::PlayerBotArray[i]->Pawn)
            AddGuard((AActor*)PlayerBots::PlayerBotArray[i]->Pawn);
    }

    if (RevealActors.Num() == 0)
        return;

    FString GroupId = FixesStringToFString("ShakedownReveal");
    FIndicatedActorParticleSystemData ParticleData{};
    FVector IndicatorOffset(0.f, 0.f, 100.f);
    FStenciledActorData StencilData{};
    FIndicatedActorData IndicatedData{};
    UFortIndicatedActorManagementLibrary* Lib = (UFortIndicatedActorManagementLibrary*)UFortIndicatedActorManagementLibrary::StaticClass()->DefaultObject;
    if (Lib)
    {
        // Native helper fills default stencil names and sound.
        StencilData = Lib->MakeStenciledActorData(GroupId, ParticleData, RevealDuration, 0.5f, EShareActorWith::None, nullptr, FName(), FName());
        FIndicatedActorScaleAndOpacityData ScaleData = Lib->MakeIndicatedActorScaleAndOpacityData(800.f, 12000.f, 1.f, 1.f, 0.75f, 0.75f, 0.5f);
        IndicatedData = Lib->MakeIndicatedActorData(GroupId, ScaleData, ParticleData, RevealDuration, 0.5f, IndicatorOffset, EShareActorWith::None, true, nullptr);
    }
    else
    {
        StencilData.GroupIdentifier = GroupId;
        StencilData.Duration = RevealDuration;
        StencilData.StepTime = 0.5f;
        StencilData.ShareActorWith = EShareActorWith::None;
        IndicatedData.GroupIdentifier = GroupId;
        IndicatedData.Duration = RevealDuration;
        IndicatedData.StepTime = 0.5f;
        IndicatedData.IndicatorOffset = IndicatorOffset;
        IndicatedData.ShareActorWith = EShareActorWith::None;
        IndicatedData.bClampToScreen = true;
        IndicatedData.ScaleAndOpacityData.SmallSizeDistance = 800.f;
        IndicatedData.ScaleAndOpacityData.LargestSizeDistance = 12000.f;
        IndicatedData.ScaleAndOpacityData.SmallScale = 1.f;
        IndicatedData.ScaleAndOpacityData.LargestScale = 1.f;
        IndicatedData.ScaleAndOpacityData.FarAwayScale = 0.75f;
        IndicatedData.ScaleAndOpacityData.FarAwayOpacity = 0.75f;
        IndicatedData.ScaleAndOpacityData.MaxScaleAndFadePercent = 0.5f;
    }

    Comp->AddActorsToStenciledList(&RevealActors, StencilData, true);
    Comp->AddActorsToIndicatedList(&RevealActors, IndicatedData, true);

    for (int32 i = 0; i < RevealActors.Num(); i++)
    {
        // Refresh the expiry time if this player can already see this guard.
        bool bRefreshed = false;
        for (size_t r = 0; r < ActiveShakedownReveals.size(); r++)
        {
            if (ActiveShakedownReveals[r].PC == PC && ActiveShakedownReveals[r].Actor == RevealActors[i])
            {
                ActiveShakedownReveals[r].EndTime = Now + RevealDuration;
                bRefreshed = true;
                break;
            }
        }
        if (!bRefreshed)
        {
            ShakedownRevealEntry Entry{};
            Entry.PC = PC;
            Entry.Actor = RevealActors[i];
            Entry.EndTime = Now + RevealDuration;
            ActiveShakedownReveals.push_back(Entry);
        }
    }
    Log("Shakedown: revealed " + std::to_string(RevealActors.Num()) + " guards");
    RevealActors.FreeArray();
}

static void TickShakedownReveals()
{
    if (ActiveShakedownReveals.empty() || !GetWorld())
        return;
    float Now = GetStatics()->GetTimeSeconds(GetWorld());
    for (size_t i = 0; i < ActiveShakedownReveals.size();)
    {
        ShakedownRevealEntry& Entry = ActiveShakedownReveals[i];
        if (Now < Entry.EndTime)
        {
            i++;
            continue;
        }
        AFortPlayerControllerAthena* PC = Entry.PC;
        AActor* Actor = Entry.Actor;
        if (PC && !PC->IsActorBeingDestroyed() && Actor && !Actor->IsActorBeingDestroyed())
        {
            UFortControllerComponent_IndicatedActorManagement* Comp = (UFortControllerComponent_IndicatedActorManagement*)PC->GetComponentByClass(UFortControllerComponent_IndicatedActorManagement::StaticClass());
            if (Comp)
            {
                Comp->RemoveActorFromStenciledList(Actor, false);
                Comp->RemoveActorFromIndicatedList(Actor, false);
            }
        }
        ActiveShakedownReveals.erase(ActiveShakedownReveals.begin() + i);
    }
}

// ---------------------------------------------------------------------------
// Vehicle seat weapons: grant while seated, clean up on exit or seat change
// ---------------------------------------------------------------------------
struct SeatWeaponGrant
{
    AFortPlayerControllerAthena* PC;
    AActor* Vehicle;
    int Seat;
    UFortWeaponItemDefinition* WeaponDef;
    FGuid ItemGuid;
};
static std::vector<SeatWeaponGrant> SeatWeaponGrants;

static void ClearSeatWeaponGrant(const SeatWeaponGrant& Grant)
{
    AFortPlayerControllerAthena* PC = Grant.PC;
    if (!PC || PC->IsActorBeingDestroyed())
        return;

    if (PC->MyFortPawn && !((AFortPawn*)PC->MyFortPawn)->IsDead())
    {
        PC->MyFortPawn->PawnStopFire(0);
        AFortWeapon* Current = PC->MyFortPawn->CurrentWeapon;
        if (Current && Grant.WeaponDef && Current->WeaponData == Grant.WeaponDef && PC->WorldInventory)
        {
            FFortItemEntry* NextEntry = FindEntry<UFortWeaponMeleeItemDefinition>((AFortPlayerController*)PC);
            if (!NextEntry)
                NextEntry = FindEntry<UFortWeaponRangedItemDefinition>((AFortPlayerController*)PC);
            if (NextEntry && NextEntry->ItemDefinition)
                ((AFortPlayerPawnAthena*)PC->MyFortPawn)->EquipWeaponDefinition((UFortWeaponItemDefinition*)NextEntry->ItemDefinition, NextEntry->ItemGuid);
        }
    }
    if (Grant.WeaponDef && PC->WorldInventory)
        Remove((AFortPlayerController*)PC, (UFortItemDefinition*)Grant.WeaponDef);
}

static void TickVehicleSeatWeapons()
{
    if (SeatWeaponGrants.empty())
        return;
    for (size_t i = 0; i < SeatWeaponGrants.size();)
    {
        SeatWeaponGrant Grant = SeatWeaponGrants[i];
        AFortPlayerControllerAthena* PC = Grant.PC;
        bool bStillSeated = false;
        if (PC && !PC->IsActorBeingDestroyed() && PC->MyFortPawn && !((AFortPawn*)PC->MyFortPawn)->IsDead() && Grant.Vehicle && !Grant.Vehicle->IsActorBeingDestroyed())
        {
            AFortPlayerPawnAthena* FortPawn = (AFortPlayerPawnAthena*)PC->MyFortPawn;
            if (FortPawn->IsInVehicle())
            {
                AActor* Vehicle = FortPawn->GetVehicle();
                int Seat = FortPawn->GetVehicleSeatIndex();
                if (Vehicle == Grant.Vehicle && Seat == Grant.Seat)
                    bStillSeated = true;
            }
        }
        if (bStillSeated)
        {
            i++;
            continue;
        }
        ClearSeatWeaponGrant(Grant);
        SeatWeaponGrants.erase(SeatWeaponGrants.begin() + i);
    }
}


void (*TickFlushOG)(UNetDriver* Driver, float a2);
void TickFlushHook(UNetDriver* Driver, float a2)
{
    static bool Done = false;
    static bool Done2 = false;
    if (!Driver)
        return;

    if (!Done)
    {
        if (GetGameState()->WarmupCountdownEndTime - GetStatics()->GetTimeSeconds(GetWorld()) <= 10)
        {
            Done = true;
            
        }
    }

    TickPoiDiscovery();
    TickCrashPads();
    TickShakedownReveals();
    TickVehicleSeatWeapons();
    TickGliderControls();

    if (BotsEnabled)
    {
        if (!Done2)
        {
            if (GetGameState()->WarmupCountdownEndTime - GetStatics()->GetTimeSeconds(GetWorld()) <= 0)
            {
                Done2 = true;

                StartAircraftPhase(GetGameMode(), 0);
            }
        }

        TickBossSpawns();
        TickBots();
        PlayerBots::Tick(Driver && Driver->ClientConnections.Num() > 0);
    }

    TickMatchVictory();

    FreezeSpawnIslandMats();

    if (Driver && Driver->ReplicationDriver && Driver->ClientConnections.Num() > 0 && !Driver->ClientConnections[0]->InternalAck)
        ServerReplicateActors(Driver->ReplicationDriver);

    return TickFlushOG(Driver, a2);
}

char __fastcall KickPlayerHook(__int64, __int64, __int64)
{
    return 0;
}

__int64 WorldNetMode(UWorld* World)
{
    return 1;
}

__int64(__fastcall* MCP_DispatchRequest)(void* McpProfile, void* Context, int a3);
__int64 __fastcall MCP_DispatchRequestHook(void* McpProfile, void* Context, int a3)
{
    return MCP_DispatchRequest(McpProfile, Context, bMcp ? 3 : a3);
}
void __fastcall CollectGarbage(unsigned int a1, unsigned __int8 a2)
{
    return;
}

Loadout& GetRandomLoadout()
{
    static int Wow = 0;
    static bool Once = false;
    if (!Once)
    {
        Once = true;
        Wow = GetMath()->RandomIntegerInRange(0, Loadouts.size() - 1);
    }
    Loadout& loadout = Loadouts[Wow];
    Wow++;
    if (Wow == Loadouts.size())
        Wow = 0;
    return loadout;
}

void SwapVTable(void* base, int Idx, void* Detour, void** OG = nullptr)
{
    if (!base)
        return;

    void** VTable = *(void***)base;
    if (!VTable || !VTable[Idx])
        return;
    if (OG)
    {
        *OG = VTable[Idx];
    }

    DWORD oldProtection;

    VirtualProtect(&VTable[Idx], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProtection);

    VTable[Idx] = Detour;

    VirtualProtect(&VTable[Idx], sizeof(void*), oldProtection, NULL);
}

UFortWorldItem* FindItemInstance(AFortInventory* inv, UFortItemDefinition* ItemDefinition)
{
    auto& ItemInstances = inv->Inventory.ItemInstances;

    for (int i = 0; i < ItemInstances.Num(); i++)
    {
        auto ItemInstance = ItemInstances[i];

        if (ItemInstance->ItemEntry.ItemDefinition == ItemDefinition)
            return ItemInstance;
    }

    return nullptr;
}

UFortWorldItem* FindItemInstance(AFortInventory* inv, const FGuid& Guid)
{
    auto& ItemInstances = inv->Inventory.ItemInstances;

    for (int i = 0; i < ItemInstances.Num(); i++)
    {
        auto ItemInstance = ItemInstances[i];

        if (ItemInstance->ItemEntry.ItemGuid == Guid)
            return ItemInstance;
    }

    return nullptr;
}


float GetMaxTickRate(UGameEngine* Engine, float a2, bool a3)
{
    return 30.f;
}

BYTE* __fastcall GameSessionIdThing(__int64, __int64)
{
    return nullptr;
}

__int64 ActorNetMode(AActor* Actor)
{
    return 1;
}

EFortTeam PickTeam(AFortGameModeAthena* Gamemode, uint8 PreferredTeam, AFortPlayerControllerAthena* PC)
{
    if (PC->IsA(AFortLiveBroadcastController::StaticClass()))
        return EFortTeam::Spectator;

    uint8 RetVal = NextIdx;

    if (!bIsLargeTeamGame)
    {
        CurrentPlayersOnTeam++;

        if (CurrentPlayersOnTeam >= MaxPlayersPerTeam)
        {
            cout << "MAX\n";
            CurrentPlayersOnTeam = 0;
            NextIdx++;
        }
    }
    else
    {
        RetVal = NextIdx;
        NextIdx++;
        cout << "NextIdx " << to_string(NextIdx) << endl;
        if (NextIdx > FirstTeam + 1)
        {
            Log("NextIdx > FirstTeam + 1");
            NextIdx = FirstTeam;
        }
    }

    cout << "returning " << to_string(RetVal) << endl;
    return EFortTeam(RetVal);
}

FName SpecName;
void (*GetPlayerViewPointOG)(AFortPlayerController* PC, FVector& out_Location, FRotator& out_Rotation);
void GetPlayerViewPoint(AFortPlayerController* PC, FVector& out_Location, FRotator& out_Rotation)
{
    if (PC->IsA(AFortLiveBroadcastController::StaticClass()))
        return GetPlayerViewPointOG(PC, out_Location, out_Rotation);

    if (PC->StateName.ComparisonIndex == SpecName.ComparisonIndex)
    {
        out_Location = PC->LastSpectatorSyncLocation;
        out_Rotation = PC->LastSpectatorSyncRotation;
    }
    else if (PC->GetViewTarget())
    {
        out_Location = PC->GetViewTarget()->K2_GetActorLocation();
        out_Rotation = PC->GetControlRotation();
    }
    else
    {
        return GetPlayerViewPointOG(PC, out_Location, out_Rotation);
    }
}

__int64 __fastcall context(__int64 a1, __int64 a2, __int64* a3, __int64 a4)
{
    return 1;
}

void TESTETSETSTS()
{
    return;
}

__int64(__fastcall* test3OG)(AActor* a1, __int64 a2);
__int64 __fastcall test3(AActor* a1, __int64 a2)
{
    AFortInventory* NewInv = SpawnActor<AFortInventory>({});
    NewInv->SetOwner(a1);

    *(unsigned long long*)(__int64(a1) + 1352) = __int64(NewInv);
    return test3OG(a1, a2);
}

__int64 CanCreateContext(__int64 a1)
{
    return 1;
}

int TimesCalled = 0;

int GetStormDuration()
{
    int Ret = 30;

    if (bStormKing)
    {
        switch (TimesCalled)
        {
        case 0:
            Ret = 30;
            break;

        case 1:
            Ret = 180;
            break;

        case 2:
            Ret = 300;
            break;

        case 3:
            Ret = 360;
            break;

        default:
            break;
        }
    }
    else
    {
        switch (TimesCalled)
        {
        case 0:
            Ret = 0.f;
            break;

        case 1:
            Ret = 60;
            break;

        case 2:
            Ret = 30;
            break;

        case 3:
            Ret = 15;
            break;

        default:
            break;
        }
    }

    return Ret;
}

float GetZoneStartDuration()
{
    if (bLateGame)
    {
        switch (TimesCalled)
        {
        case 0:
        {
            return 0.f;
        }

        case 1:
        {
            return 60;
        }

        case 2:
            return 60;

        case 3:
            return 60;

        default:
            return 0.f;
        }
    }
}

void (__fastcall* stormstuffOG)(__int64 a1, int a2);
void __fastcall stormstuff(__int64 a1, int a2)
{
    if (bTravis && !StartedEvent)
        return;

    stormstuffOG(a1, a2);

    if (bLateGame)
    {
        GetGameState()->SafeZoneIndicator->NextCenter = (FVector_NetQuantize100)BusLocation;
        GetGameState()->SafeZoneIndicator->NextNextCenter = (FVector_NetQuantize100)BusLocation;
        
        switch (TimesCalled)
        {
        case 0:
        {
            GetGameState()->SafeZoneIndicator->NextRadius = 10000;
            break;
        }

        case 1:
        {
            GetGameState()->SafeZoneIndicator->NextRadius = 7500;
            break;
        }

        case 2:
            GetGameState()->SafeZoneIndicator->NextRadius = 5000;
            break;

        case 3:
            GetGameState()->SafeZoneIndicator->NextRadius = 3500;
            break;

        default:
            GetGameState()->SafeZoneIndicator->NextRadius = 0;
            break;
        }

        FVector Center = GetGameState()->SafeZoneIndicator->GetSafeZoneCenter();
        FVector NextCenter = GetGameState()->SafeZoneIndicator->GetSafeZoneCenter();

        if (TimesCalled)
        {
            int Amount = GetMath()->RandomIntegerInRange(-25000, 25000);
            NextCenter.X += Amount;
            NextCenter.Y += Amount;
            GetGameState()->SafeZoneIndicator->NextCenter = (FVector_NetQuantize100)NextCenter;
        }

        int StormDuration = GetStormDuration();
        float Distance = GetMath()->Vector_Distance2D(Center, NextCenter);

        if (Distance >= 10000)
            StormDuration += 85;

        cout << "Distance: " << Distance << endl;

        GetGameState()->SafeZoneIndicator->SafeZoneStartShrinkTime = GetStatics()->GetTimeSeconds(GetWorld()) + GetZoneStartDuration();
        GetGameState()->SafeZoneIndicator->SafeZoneFinishShrinkTime = GetGameState()->SafeZoneIndicator->SafeZoneStartShrinkTime + StormDuration;
        GetGameState()->SafeZonePhase = 5;
        GetGameMode()->SafeZonePhase = 5;
        GetGameState()->OnRep_SafeZonePhase();
        TimesCalled++;
    }

    if (bStormKing && GetGameState()->GamePhase > EAthenaGamePhase::Aircraft)
    {
        AFortAthenaMutator_DadBro* Mutator = (AFortAthenaMutator_DadBro*)GetGameState()->GetMutatorByClass(GetGameMode(), AFortAthenaMutator_DadBro::StaticClass());
        GetGameState()->SafeZoneIndicator->NextCenter = (FVector_NetQuantize100)Mutator->DadBroSpawnLocation;
        GetGameState()->SafeZoneIndicator->NextNextCenter = (FVector_NetQuantize100)Mutator->DadBroSpawnLocation;
        
        switch (TimesCalled)
        {
        case 0:
            GetGameState()->SafeZoneIndicator->NextRadius = 10000;
            break;

        case 1:
            GetGameState()->SafeZoneIndicator->NextRadius = 7500;
            break;

        case 2:
            GetGameState()->SafeZoneIndicator->NextRadius = 5000;
            break;

        case 3:
            GetGameState()->SafeZoneIndicator->NextRadius = 4750;
            break;

        default:
            GetGameState()->SafeZoneIndicator->NextRadius = 4350;
            break;
        }

        GetGameState()->SafeZoneIndicator->SafeZoneStartShrinkTime = GetStatics()->GetTimeSeconds(GetWorld());
        GetGameState()->SafeZoneIndicator->SafeZoneFinishShrinkTime = GetStatics()->GetTimeSeconds(GetWorld()) + GetStormDuration();
        GetGameState()->SafeZonePhase = 5;
        GetGameMode()->SafeZonePhase = 5;
        GetGameState()->OnRep_SafeZonePhase();
        TimesCalled++;
    }
}

void GameSessionRestart(AFortGameSessionDedicated* Session)
{
    DewiApi::RemoveSession(Region, SessionName);
    ((UKismetSystemLibrary*)UKismetSystemLibrary::StaticClass()->DefaultObject)->ExecuteConsoleCommand(GetWorld(), TEXT("demostop"), nullptr);
    exit(0);
}

__int64 uelog(__int64, unsigned int, __int64, unsigned __int8, wchar_t* Format, ...)
{
    printf("%ls\n", Format);
    return 0;
}

void InitXpComp(UFortPlayerControllerAthenaXPComponent* XPComponent, AFortPlayerStateAthena* PlayerState)
{
    XPComponent->bRegisteredWithQuestManager = true;
    XPComponent->OnRep_bRegisteredWithQuestManager();
    *(int32*)(__int64(PlayerState) + 0xE78) = XPComponent->CurrentLevel;
    PlayerState->OnRep_SeasonLevelUIDisplay();

    // the function is called OnProfileReady but magma don't we need to call the ORigianl First??
}

//literally the most 1:1 thing ever
APlayerController* (*SpawnPlayActorOG)(UWorld* World, UPlayer* Player, ENetRole RemoteRole, FURL& InURL, void* UniqueID, FString& Error, uint8 InNetPlayerIndex);
APlayerController* SpawnPlayActor(UWorld* World, UPlayer* Player, ENetRole RemoteRole, FURL& InURL, void* UniqueID, FString& Error, uint8 InNetPlayerIndex)
{
    FString& JoinURL = *(FString*)(__int64(Player) + 0x1B8);
    if (JoinURL.ToString().contains("livespectator"))
    {
        GetGameMode()->PlayerControllerClass = GetGameMode()->LiveBroadcastPlayerControllerClass.Get();
    }
    else
    {
        GetGameMode()->PlayerControllerClass = AAthena_PlayerController_C::StaticClass();
    }
    auto Ret = SpawnPlayActorOG(World, Player, RemoteRole, InURL, UniqueID, Error, InNetPlayerIndex);

    if (GetGameMode()->PlayerControllerClass == AAthena_PlayerController_C::StaticClass() && GetGameState()->GamePhase >= EAthenaGamePhase::Aircraft)
    {
        Ret->ClientReturnToMainMenu(TEXT(""));
        return Ret;
    }

    return Ret;
}

__int64 (*OnExplodedOG)(AB_Prj_Athena_Consumable_Thrown_C* Consumable, TArray<class AActor*>& HitActors, TArray<struct FHitResult>& HitResults) = decltype(OnExplodedOG)(__int64(GetModuleHandleA(0)) + 0x3EA2740);
__int64 OnExploded(AB_Prj_Athena_Consumable_Thrown_C* Consumable, TArray<class AActor*>& HitActors, TArray<struct FHitResult>& HitResults)
{
    if (!Consumable)
        return OnExplodedOG(Consumable, HitActors, HitResults); 
    if (Consumable->GetName() == "B_Prj_Lotus_Mustache_C") {
        SpawnPickup(Consumable->K2_GetActorLocation(), StaticLoadObject<UFortItemDefinition>("/Game/Athena/Items/Consumables/Bandage/Athena_Bandage.Athena_Bandage"), 1, 0, EFortPickupSourceTypeFlag::Tossed, EFortPickupSpawnSource::Unset, nullptr, false);
    }
    else if (Consumable->GetName() == "B_Prj_Athena_Bucket_Old_C" || Consumable->GetName() == "B_Prj_Athena_Bucket_Nice_C") {
        auto PC = Consumable->GetOwnerPlayerController();
        auto Pawn = PC->MyFortPawn;
        auto Def = *(UFortItemDefinition**)(__int64(Consumable) + 0x888);
        if (!Def)
            return OnExplodedOG(Consumable, HitActors, HitResults); 

        AFortPickupAthena* NewPickup = SpawnActor<AFortPickupAthena>(Consumable->K2_GetActorLocation());
        NewPickup->bRandomRotation = true;
        NewPickup->PrimaryPickupItemEntry.ItemDefinition = Def;
        NewPickup->PrimaryPickupItemEntry.Count = 1;
        NewPickup->PrimaryPickupItemEntry.LoadedAmmo = 1;
        NewPickup->OnRep_PrimaryPickupItemEntry();
        NewPickup->PawnWhoDroppedPickup = Pawn;
        Pawn->ServerHandlePickup(NewPickup, 0.40f, FVector(), false);
    }
    if (!Consumable->GetName().starts_with("B_Prj_Athena_Consumable_Thrown_")) {
        return OnExplodedOG(Consumable, HitActors, HitResults);
    }
    auto Def = *(UFortItemDefinition**)(__int64(Consumable) + 0x888);
    if (!Def)
        return OnExplodedOG(Consumable, HitActors, HitResults);
    SpawnPickup(Consumable->K2_GetActorLocation(), Def, 1, 0, EFortPickupSourceTypeFlag::Tossed, EFortPickupSpawnSource::Unset, nullptr, false);
    Consumable->K2_DestroyActor();
    return OnExplodedOG(Consumable, HitActors, HitResults);
}

string SplitString(bool SecondString, string delim, string strtosplit)
{
    auto start = 0U;
    auto end = strtosplit.find(delim);
    if (SecondString)
    {
        while (end != std::string::npos)
        {
            start = end + delim.length();
            end = strtosplit.find(delim, start);
        }
    }

    return strtosplit.substr(start, end);
}

void (*ServerAttemptInteractOG)(UFortControllerComponent_Interaction* Comp, AActor* ReceivingActor, UPrimitiveComponent* InteractionComponent, ETInteractionType InteractType, UObject* OptionalData, EInteractionBeingAttempted InteractionBeingAttempted, int32 RequestId);
void ServerAttemptInteract(UFortControllerComponent_Interaction* Comp, AActor* ReceivingActor, UPrimitiveComponent* InteractionComponent, ETInteractionType InteractType, UObject* OptionalData, EInteractionBeingAttempted InteractionBeingAttempted, int32 RequestId)
{
    cout << __int64(_ReturnAddress()) - __int64(GetModuleHandleW(0)) << endl;
    cout << __int64((*(void***)ReceivingActor)) - __int64(GetModuleHandleW(0)) << endl;
    cout << __int64((*(void***)Comp)) - __int64(GetModuleHandleW(0)) << endl;
    cout << OptionalData->GetName() << endl;
    cout << ReceivingActor->GetFullName() << endl;
    cout << ReceivingActor->Class->GetFullName() << endl;

    static class UClass* Clss = UObject::FindClassFast("BGA_Athena_Lock_Parent_C");
    static UClass* AthenaQuestBGAClass = StaticLoadObject<UClass>("/Game/Athena/Items/QuestInteractablesV2/Parents/AthenaQuest_BGA.AthenaQuest_BGA_C");
    ServerAttemptInteractOG(Comp, ReceivingActor, InteractionComponent, InteractType, OptionalData, InteractionBeingAttempted, RequestId);
    AFortPlayerControllerAthena* PC = (AFortPlayerControllerAthena*)Comp->GetOwner();

    if (ReceivingActor->IsA(Clss))
    {
        UFortItemDefinition* Def = *(UFortItemDefinition**)(__int64(ReceivingActor) + 0x8F0);
        Remove(PC, Def);
    }
    else if (ReceivingActor->IsA(AthenaQuestBGAClass))
    {
        Log("Quest!");
        ReceivingActor->ProcessEvent(ReceivingActor->Class->GetFunction("AthenaQuest_BGA_C", "BindToQuestManagerForQuestUpdate"), &PC);
        
        static auto QuestsRequiredOnProfileOffset = GetOffset(ReceivingActor, "QuestsRequiredOnProfile");
        static auto Primary_BackendNameOffset = GetOffset(ReceivingActor, "Primary_BackendName");
        TArray<UFortQuestItemDefinition*>& QuestsRequiredOnProfile = *(TArray<UFortQuestItemDefinition*>*)(__int64(ReceivingActor) + QuestsRequiredOnProfileOffset);
        FName& Primary_BackendName = *(FName*)(__int64(ReceivingActor) + Primary_BackendNameOffset);
        
        ProgressQuest(PC, QuestsRequiredOnProfile[0], Primary_BackendName);
    }
    else if (ReceivingActor->GetName().contains("QuestInteractable"))
    {
        Log("Old quest so bad code wjasfhuaeguj");

        static auto QuestInteractable_GEN_VARIABLEOffset = GetOffset(ReceivingActor, "QuestInteractable");
        static auto PCsOnQuestOffset = GetOffset(ReceivingActor, "PCsOnQuest");
        static auto PCsThatCompletedQuest_ServerOffset = GetOffset(ReceivingActor, "PCsThatCompletedQuest_Server");
        UQuestInteractableComponent* QuestComp = *(UQuestInteractableComponent**)(__int64(ReceivingActor) + QuestInteractable_GEN_VARIABLEOffset);
        TArray<AFortPlayerControllerAthena*>& PCsOnQuest = *(TArray<AFortPlayerControllerAthena*>*)(__int64(ReceivingActor) + PCsThatCompletedQuest_ServerOffset);
        TArray<AFortPlayerControllerAthena*>& PCsThatCompletedQuest_Server = *(TArray<AFortPlayerControllerAthena*>*)(__int64(ReceivingActor) + PCsThatCompletedQuest_ServerOffset);
        QuestComp->bReady = true;
        QuestComp->OnRep_Ready();
        auto QuestManager = PC->GetQuestManager(ESubGame::Athena);
        
        PCsOnQuest.Add(PC);
        PCsThatCompletedQuest_Server.Add(PC);
        QuestComp->OnPlaylistDataReady(GetGameState(), GetGameState()->CurrentPlaylistInfo.BasePlaylist, *(FGameplayTagContainer*)(__int64(GetGameState()->CurrentPlaylistInfo.BasePlaylist) + GetOffset(GetGameState()->CurrentPlaylistInfo.BasePlaylist, "GameplayTagContainer")));
        
        ProgressQuest(PC, QuestComp->QuestItemDefinition, QuestComp->ObjectiveBackendName);

        QuestComp->OnCalendarUpdated();
    }
    else if (ReceivingActor->IsA(AFortAthenaSupplyDrop::StaticClass()))
    {
        if (ReceivingActor->GetName().starts_with("AthenaSupplyDrop_Llama_C_")) {
            ItemRow* Consumable = GetRandomItem("Loot_AthenaLlama", EFortItemType::Consumable);
            ItemRow* Consumable2 = GetRandomItem("Loot_AthenaLlama", EFortItemType::Consumable);

            static auto Sniper = StaticLoadObject<UFortItemDefinition>("/Game/Athena/Items/Ammo/AthenaAmmoDataBulletsHeavy.AthenaAmmoDataBulletsHeavy");
            static auto SniperC = 90;

            static auto SMG = StaticLoadObject<UFortItemDefinition>("/Game/Athena/Items/Ammo/AthenaAmmoDataBulletsLight.AthenaAmmoDataBulletsLight");
            static auto SMGC = 180;

            static auto AR = StaticLoadObject<UFortItemDefinition>("/Game/Athena/Items/Ammo/AthenaAmmoDataBulletsMedium.AthenaAmmoDataBulletsMedium");
            static auto ARC = 150;

            static auto Shotgun = StaticLoadObject<UFortItemDefinition>("/Game/Athena/Items/Ammo/AthenaAmmoDataShells.AthenaAmmoDataShells");
            static auto ShotgunC = 30;

            static auto WoodDef = StaticLoadObject<UFortItemDefinition>("/Game/Items/ResourcePickups/WoodItemData.WoodItemData");
            static auto StoneDef = StaticLoadObject<UFortItemDefinition>("/Game/Items/ResourcePickups/StoneItemData.StoneItemData");
            static auto MetalDef = StaticLoadObject<UFortItemDefinition>("/Game/Items/ResourcePickups/MetalItemData.MetalItemData");

            SpawnPickup(ReceivingActor->K2_GetActorLocation(), Consumable->Def, Consumable->DropCount, Consumable->LoadedAmmo, EFortPickupSourceTypeFlag::Container, EFortPickupSpawnSource::Unset);
            SpawnPickup(ReceivingActor->K2_GetActorLocation(), Consumable2->Def, Consumable2->DropCount, Consumable2->LoadedAmmo, EFortPickupSourceTypeFlag::Container, EFortPickupSpawnSource::Unset);
            SpawnPickup(ReceivingActor->K2_GetActorLocation(), WoodDef, 350, 0, EFortPickupSourceTypeFlag::Container, EFortPickupSpawnSource::Unset);
            SpawnPickup(ReceivingActor->K2_GetActorLocation(), StoneDef, 350, 0, EFortPickupSourceTypeFlag::Container, EFortPickupSpawnSource::Unset);
            SpawnPickup(ReceivingActor->K2_GetActorLocation(), MetalDef, 350, 0, EFortPickupSourceTypeFlag::Container, EFortPickupSpawnSource::Unset);

            SpawnPickup(ReceivingActor->K2_GetActorLocation(), Sniper, SniperC, 0, EFortPickupSourceTypeFlag::Container, EFortPickupSpawnSource::Unset);
            SpawnPickup(ReceivingActor->K2_GetActorLocation(), SMG, SMGC, 0, EFortPickupSourceTypeFlag::Container, EFortPickupSpawnSource::Unset);
            SpawnPickup(ReceivingActor->K2_GetActorLocation(), AR, ARC, 0, EFortPickupSourceTypeFlag::Container, EFortPickupSpawnSource::Unset);
            SpawnPickup(ReceivingActor->K2_GetActorLocation(), Shotgun, ShotgunC, 0, EFortPickupSourceTypeFlag::Container, EFortPickupSpawnSource::Unset);
        }
        else {
            ItemRow* Consumable = GetRandomItem("Airdrop", EFortItemType::Consumable);
            ItemRow* Weapon = GetRandomItem("Airdrop", EFortItemType::WeaponRanged);

            static auto WoodDef = StaticLoadObject<UFortItemDefinition>("/Game/Items/ResourcePickups/WoodItemData.WoodItemData");
            static auto StoneDef = StaticLoadObject<UFortItemDefinition>("/Game/Items/ResourcePickups/StoneItemData.StoneItemData");
            static auto MetalDef = StaticLoadObject<UFortItemDefinition>("/Game/Items/ResourcePickups/MetalItemData.MetalItemData");

            SpawnPickup(ReceivingActor->K2_GetActorLocation(), Consumable->Def, Consumable->DropCount, Consumable->LoadedAmmo, EFortPickupSourceTypeFlag::Container, EFortPickupSpawnSource::Unset);
            SpawnPickup(ReceivingActor->K2_GetActorLocation(), Weapon->Def, Weapon->DropCount, Weapon->LoadedAmmo, EFortPickupSourceTypeFlag::Container, EFortPickupSpawnSource::Unset);
            SpawnPickup(ReceivingActor->K2_GetActorLocation(), WoodDef, 30, 0, EFortPickupSourceTypeFlag::Container, EFortPickupSpawnSource::Unset);
            SpawnPickup(ReceivingActor->K2_GetActorLocation(), StoneDef, 30, 0, EFortPickupSourceTypeFlag::Container, EFortPickupSpawnSource::Unset);
            SpawnPickup(ReceivingActor->K2_GetActorLocation(), MetalDef, 30, 0, EFortPickupSourceTypeFlag::Container, EFortPickupSpawnSource::Unset);
        }
    }
    else if (ReceivingActor->GetName().contains("Wumba"))
    {
        {
            auto UpgradeBench = (AB_Athena_Wumba_C*)ReceivingActor;
            auto WoodCostCurve = UpgradeBench->WoodCostCurve;
            auto HorizontalEnabled = UpgradeBench->HorizontalEnabled;
            static auto WumbaDataTable = StaticLoadObject<UDataTable>("/Game/Items/Datatables/AthenaWumbaData.AthenaWumbaData");
            static auto LootPackagesRowMap = WumbaDataTable->RowMap;

            auto fortnite = LootPackagesRowMap.Pairs.Elements.Data;
            auto Pawn = PC->MyFortPawn;
            auto CurrentHeldWeapon = Pawn->CurrentWeapon;
            auto CurrentHeldWeaponDef = CurrentHeldWeapon->WeaponData;

            FWeaponUpgradeItemRow* FoundRow = nullptr;

            static auto WoodItemData = StaticLoadObject<UFortItemDefinition>(("/Game/Items/ResourcePickups/WoodItemData.WoodItemData"));
            static auto StoneItemData = StaticLoadObject<UFortItemDefinition>(("/Game/Items/ResourcePickups/StoneItemData.StoneItemData"));
            static auto MetalItemData = StaticLoadObject<UFortItemDefinition>(("/Game/Items/ResourcePickups/MetalItemData.MetalItemData"));

            auto WoodInstance = FindItemInstance(PC->WorldInventory, WoodItemData);
            auto WoodCount = WoodInstance->ItemEntry.Count;

            auto StoneInstance = FindItemInstance(PC->WorldInventory, StoneItemData);
            auto StoneCount = StoneInstance->ItemEntry.Count;

            auto MetalInstance = FindItemInstance(PC->WorldInventory, MetalItemData);
            auto MetalCount = MetalInstance->ItemEntry.Count;

            int Direction = 1;

            if (InteractionBeingAttempted == EInteractionBeingAttempted::SecondInteraction) {
                for (int i = 0; i < fortnite.Num() - 1; i++)
                {
                    auto Man = fortnite[i];
                    auto& Pair = Man.ElementData.Value;
                    auto RowFName = Pair.First;

                    if (!RowFName.ComparisonIndex)
                        continue;

                    auto RowName = RowFName.ToString();
                    auto Row = (FWeaponUpgradeItemRow*)Pair.Second;

                    if (Row->CurrentWeaponDef == CurrentHeldWeaponDef && Row->Direction == EFortWeaponUpgradeDirection::Horizontal)
                    {
                        FoundRow = Row;
                        break;
                    }
                }
            }
            else {
                for (int i = 0; i < fortnite.Num() - 1; i++)
                {
                    auto Man = fortnite[i];
                    auto& Pair = Man.ElementData.Value;
                    auto RowFName = Pair.First;

                    if (!RowFName.ComparisonIndex)
                        continue;

                    auto RowName = RowFName.ToString();
                    auto Row = (FWeaponUpgradeItemRow*)Pair.Second;

                    if (Row->CurrentWeaponDef == CurrentHeldWeaponDef)
                    {
                        FoundRow = Row;
                        break;
                    }
                }
            }

            if (!FoundRow)
            {
                return;
            }

            auto NewDefinition = FoundRow->UpgradedWeaponDef;

            int WoodCost;
            int StoneCost;
            int MetalCost;

            {
                WoodCost = (int)FoundRow->WoodCost * 50;
                StoneCost = (int)FoundRow->BrickCost * 50;
                MetalCost = (int)FoundRow->MetalCost * 50;
            }
            if (!PC->bInfiniteAmmo) {
                if (FoundRow->Direction == EFortWeaponUpgradeDirection::Vertical) {
                    Remove(PC, WoodInstance->ItemEntry.ItemDefinition, (int)FoundRow->WoodCost * 50);
                    Remove(PC, StoneInstance->ItemEntry.ItemDefinition, ((int)FoundRow->BrickCost - 8) * 50);
                    Remove(PC, MetalInstance->ItemEntry.ItemDefinition, ((int)FoundRow->MetalCost - 4) * 50);
                }
                else {
                    Remove(PC, WoodInstance->ItemEntry.ItemDefinition, 20);
                    Remove(PC, StoneInstance->ItemEntry.ItemDefinition, 20);
                    Remove(PC, MetalInstance->ItemEntry.ItemDefinition, 20);
                }
            }
            Remove(PC, CurrentHeldWeapon->ItemEntryGuid);
            GiveItem(PC, NewDefinition, 1,CurrentHeldWeapon->GetMagazineAmmoCount());
        }
    }
    else if (ReceivingActor->IsA(AFortPawn::StaticClass()))
    {
        AFortPlayerPawnAthena* TargetPawn = Cast<AFortPlayerPawnAthena>(ReceivingActor);
        if (TargetPawn && TargetPawn->bIsDBNO && TargetPawn->Controller && TargetPawn->Controller->IsA(AFortAthenaAIBotController::StaticClass()) && PC && PC->MyFortPawn && PC->PlayerState)
        {
            PerformShakedown(PC, (AFortPawn*)TargetPawn);
        }
    }
    else if (ReceivingActor->IsA(AFortAthenaVehicle::StaticClass()))
    {
        if (PC && PC->MyFortPawn && PC->MyFortPawn->IsInVehicle())
        {
            auto Vehicle = PC->MyFortPawn->GetVehicle();
            if (Vehicle)
            {
                int SeatIdx = PC->MyFortPawn->GetVehicleSeatIndex();
                auto WeaponComp = Vehicle->GetSeatWeaponComponent(SeatIdx);
                if (WeaponComp)
                {
                    if (WeaponComp->WeaponSeatDefinitions.IsValidIndex(SeatIdx))
                    {
                        auto& Def = WeaponComp->WeaponSeatDefinitions[SeatIdx];
                        if (Def.VehicleWeapon && Def.SeatIndex == SeatIdx)
                        {
                            bool bAlreadyGranted = false;
                            for (size_t g = 0; g < SeatWeaponGrants.size(); g++)
                            {
                                SeatWeaponGrant& Grant = SeatWeaponGrants[g];
                                if (Grant.PC == PC && Grant.Vehicle == Vehicle && Grant.Seat == SeatIdx && Grant.WeaponDef == Def.VehicleWeapon)
                                {
                                    bAlreadyGranted = true;
                                    break;
                                }
                            }
                            if (bAlreadyGranted)
                            {
                                FFortItemEntry* Entry = FindEntry(PC, Def.VehicleWeapon);
                                if (Entry && PC->MyFortPawn && (!PC->MyFortPawn->CurrentWeapon || PC->MyFortPawn->CurrentWeapon->WeaponData != Def.VehicleWeapon))
                                    PC->ServerExecuteInventoryItem(Entry->ItemGuid);
                            }
                            else
                            {
                                // Drop any old seat weapon for this player before granting the new seat.
                                for (size_t g = 0; g < SeatWeaponGrants.size();)
                                {
                                    if (SeatWeaponGrants[g].PC == PC)
                                    {
                                        ClearSeatWeaponGrant(SeatWeaponGrants[g]);
                                        SeatWeaponGrants.erase(SeatWeaponGrants.begin() + g);
                                    }
                                    else
                                    {
                                        g++;
                                    }
                                }
                                FFortItemEntry* Existing = FindEntry(PC, Def.VehicleWeapon);
                                if (!Existing)
                                    GiveItem(PC, Def.VehicleWeapon, 1, 99999);
                                FFortItemEntry* Entry = FindEntry(PC, Def.VehicleWeapon);
                                if (Entry)
                                {
                                    PC->ServerExecuteInventoryItem(Entry->ItemGuid);
                                    SeatWeaponGrant NewGrant{};
                                    NewGrant.PC = PC;
                                    NewGrant.Vehicle = Vehicle;
                                    NewGrant.Seat = SeatIdx;
                                    NewGrant.WeaponDef = Def.VehicleWeapon;
                                    NewGrant.ItemGuid = Entry->ItemGuid;
                                    SeatWeaponGrants.push_back(NewGrant);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

static void ReportDamagedResourceBuilding(AFortPlayerController* PC, ABuildingSMActor* Actor, EFortResourceType ResourceType, int32 ResourceCount, bool bDestroyed, bool bJustHitWeakspot)
{
    // Do not use the generated SDK wrapper: its static local Func caches the
    // GetFunction result from the first calling class, so a wrong controller
    // class could poison it with null for the rest of the process.
    if (!IsHumanController(PC) || !Actor || !PC->Class)
        return;
    UFunction* Func = PC->Class->GetFunction("FortPlayerController", "ClientReportDamagedResourceBuilding");
    if (!Func)
    {
        static bool bLoggedMissingFunc = false;
        if (!bLoggedMissingFunc)
        {
            bLoggedMissingFunc = true;
            Log("ReportDamagedResourceBuilding: function not found for " + PC->Class->GetName());
        }
        return;
    }

    Params::AFortPlayerController_ClientReportDamagedResourceBuilding_Params Parms{};
    Parms.BuildingSMActor = Actor;
    Parms.PotentialResourceType = ResourceType;
    Parms.PotentialResourceCount = ResourceCount;
    Parms.bDestroyed = bDestroyed;
    Parms.bJustHitWeakspot = bJustHitWeakspot;

    auto Flags = Func->FunctionFlags;
    Func->FunctionFlags |= 0x400;
    PC->ProcessEvent(Func, &Parms);
    Func->FunctionFlags = Flags;
}

void (*OnDamageServerOG)(ABuildingSMActor*, float, FGameplayTagContainer, FVector, FHitResult, AController*, AActor*, FGameplayEffectContextHandle);
void OnDamageServer(ABuildingSMActor* Actor, float Damage, FGameplayTagContainer DamageTags, FVector Momentum, FHitResult HitInfo, AController* InstigatedByController, AActor* DamageCauser, FGameplayEffectContextHandle EffectContext)
{
    bool FoundTag = false;
    AFortPlayerControllerAthena* InstigatedBy = (InstigatedByController && IsHumanController(InstigatedByController)) ? (AFortPlayerControllerAthena*)InstigatedByController : nullptr;
    if (!Actor || !InstigatedBy || Actor->bPlayerPlaced || Actor->GetHealth() == 1)
        return OnDamageServerOG(Actor, Damage, DamageTags, Momentum, HitInfo, InstigatedByController, DamageCauser, EffectContext);

    for (size_t i = 0; i < DamageTags.GameplayTags.Num(); i++)
    {
        if (DamageTags.GameplayTags[i].TagName.ComparisonIndex == PickaxeTagName.ComparisonIndex)
        {
            FoundTag = true;
            break;
        }
    }

    if (!FoundTag)
        return OnDamageServerOG(Actor, Damage, DamageTags, Momentum, HitInfo, InstigatedByController, DamageCauser, EffectContext);

    auto ResourceItemDef = GetFortKismet()->K2_GetResourceItemDefinition(Actor->ResourceType);

    if (!ResourceItemDef)
        return OnDamageServerOG(Actor, Damage, DamageTags, Momentum, HitInfo, InstigatedByController, DamageCauser, EffectContext);

    if (bEnableLooting && IsOnSpawnIsland(InstigatedBy))
    {
        ReportDamagedResourceBuilding(InstigatedBy, Actor, Actor->ResourceType, 0, false, Damage == 100.f);
        return OnDamageServerOG(Actor, Damage, DamageTags, Momentum, HitInfo, InstigatedByController, DamageCauser, EffectContext);
    }

    if (!InstigatedBy->WorldInventory)
        return OnDamageServerOG(Actor, Damage, DamageTags, Momentum, HitInfo, InstigatedByController, DamageCauser, EffectContext);

    bool Found = false;

    bool Weakspot = Damage == 100.f;
    int ResCount = GetMath()->RandomIntegerInRange(3, 5);

    if (Weakspot)
    {
        ResCount = GetMath()->RandomIntegerInRange(7, 12);
    }

    for (size_t i = 0; i < InstigatedBy->WorldInventory->Inventory.ReplicatedEntries.Num(); i++)
    {
        if (InstigatedBy->WorldInventory->Inventory.ReplicatedEntries[i].ItemDefinition == ResourceItemDef)
        {
            Found = true;
            InstigatedBy->WorldInventory->Inventory.ReplicatedEntries[i].Count += ResCount;
            if (InstigatedBy->WorldInventory->Inventory.ReplicatedEntries[i].Count > 999)
            {
                FVector DropLocation = InstigatedBy->Pawn ? InstigatedBy->Pawn->K2_GetActorLocation() : InstigatedBy->K2_GetActorLocation();
                SpawnPickup(DropLocation, InstigatedBy->WorldInventory->Inventory.ReplicatedEntries[i].ItemDefinition, InstigatedBy->WorldInventory->Inventory.ReplicatedEntries[i].Count - 999, 0, EFortPickupSourceTypeFlag::Tossed, EFortPickupSpawnSource::Unset, InstigatedBy->MyFortPawn);
                InstigatedBy->WorldInventory->Inventory.ReplicatedEntries[i].Count = 999;
            }
            ModifyEntry(InstigatedBy, InstigatedBy->WorldInventory->Inventory.ReplicatedEntries[i]);
            UpdateInventory(InstigatedBy, &InstigatedBy->WorldInventory->Inventory.ReplicatedEntries[i]);
            break;
        }
    }

    if (!Found)
        GiveItem(InstigatedBy, ResourceItemDef, ResCount);

    ReportDamagedResourceBuilding(InstigatedBy, Actor, Actor->ResourceType, ResCount, false, Weakspot);

    return OnDamageServerOG(Actor, Damage, DamageTags, Momentum, HitInfo, InstigatedByController, DamageCauser, EffectContext);
}

//imagine skidding pseudocode
__int64 GetAccID(__int64 Smth, __int64 a2)
{
    static  __int64 (*sub_7FF7C019DC30)(__int64, __int64) = decltype(sub_7FF7C019DC30)(__int64(GetModuleHandleW(0)) + 0x2C2DC30);
    __int64 v4 = 0; // rcx
    __int64 v5 = 0; // r14
    __int64 v6 = 0; // rax
    wchar_t* v7 = 0; // rbx
    wchar_t* v8 = 0; // rsi
    __int64 v9 = 0; // rax
    __int64 v10 = 0; // rax
    __int64* v11 = 0; // rcx
    char v12 = 0; // bl
    int v13 = 0; // eax
    __int64 v15 = 0; // [rsp+20h] [rbp-58h] BYREF
    __int64 v16 = 0; // [rsp+28h] [rbp-50h]
    __int64 v17[2]; // [rsp+30h] [rbp-48h] BYREF
    __int64 v18 = 0; // [rsp+40h] [rbp-38h] BYREF
    __int64 v19 = 0; // [rsp+50h] [rbp-28h] BYREF
    int v20 = 0; // [rsp+80h] [rbp+8h] BYREF

    v20 = 0;
    v4 = *(_QWORD*)(Smth + 8);
    if (v4 && (*(unsigned __int8(__fastcall**)(__int64))(*(_QWORD*)v4 + 40i64))(v4))
    {
        v5 = *(_QWORD*)(Smth + 8);
        v6 = (*(__int64(__fastcall**)(__int64, __int64*))(*(_QWORD*)v5 + 56i64))(v5, &v19);
        cout << __int64(*(_QWORD*)v5 + 56i64) - __int64(GetModuleHandleW(0)) << endl;
        wchar_t* TestChar = *(wchar_t**)(v5 + 24);
        printf("testchar %ls \n", TestChar);
        if (*(DWORD*)(v6 + 8))
            v8 = *(wchar_t**)v6;
        v9 = (*(__int64(__fastcall**)(__int64, int*))(*(_QWORD*)v5 + 16i64))(v5, &v20);
        v10 = sub_7FF7C019DC30(v9, (__int64)&v18);
        if (*(DWORD*)(v10 + 8))
            v7 = *(wchar_t**)v10;
        printf("test1 %ls\n", v8);
        printf("test2 %ls\n", v7);
    }

    *(_QWORD*)a2 = *v11;
    *v11 = 0i64;
    *(DWORD*)(a2 + 8) = *((DWORD*)v11 + 2);
    v13 = *((DWORD*)v11 + 3);
    v11[1] = 0i64;
    *(DWORD*)(a2 + 12) = v13;

    return a2;
}

FString GetAccountID(AFortPlayerControllerAthena* PC)
{
    __int64 Smth = 0;
    __int64 Smth4 = 0;
    __int64 Smth2 = GetAccID1(__int64(PC), (__int64)&Smth);
    __int64 Smth3 = GetAccID2(Smth2, (__int64)&Smth4);
    __int64 v5 = *(_QWORD*)(Smth2 + 8);
    return *(wchar_t**)(v5 + 24);
}

bool CanBeDropped(UFortItemDefinition* Def)
{
    return !Def->IsA(UFortWeaponMeleeItemDefinition::StaticClass()) && (Def->IsA(UFortWeaponRangedItemDefinition::StaticClass()) || Def->IsA(UFortResourceItemDefinition::StaticClass()) || Def->IsA(UFortConsumableItemDefinition::StaticClass()) || Def->IsA(UFortAmmoItemDefinition::StaticClass()));
}