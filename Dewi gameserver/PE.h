#pragma once
#include "ue.h"


class APBWA_S1_Floor_C : public ABuildingFloor
{
public:

    static class UClass* StaticClass()
    {
        static class UClass* Clss = UObject::FindClassFast("PBWA_S1_Floor_C");
        return Clss;
    }

};


void (*ProcessEventOG)(void*, void*, void*);

void ResolvePEHookNames(int32& SpawnDecoIdx, int32& SpawnDecoWithBuildIdx)
{
    static bool bResolved = false;
    static int32 CachedSpawnDecoIdx = 0;
    static int32 CachedSpawnDecoWithBuildIdx = 0;

    if (!bResolved)
    {
        bResolved = true;

        static UClass* DecoToolClass = AFortDecoTool::StaticClass();

        if (DecoToolClass)
        {
            UFunction* SpawnDecoFunc = DecoToolClass->GetFunction("FortDecoTool", "ServerSpawnDeco");

            if (SpawnDecoFunc)
                CachedSpawnDecoIdx = SpawnDecoFunc->Name.ComparisonIndex;

            UFunction* SpawnDecoWithBuildFunc = DecoToolClass->GetFunction("FortDecoTool", "ServerCreateBuildingAndSpawnDeco");

            if (SpawnDecoWithBuildFunc)
                CachedSpawnDecoWithBuildIdx = SpawnDecoWithBuildFunc->Name.ComparisonIndex;
        }
    }

    SpawnDecoIdx = CachedSpawnDecoIdx;
    SpawnDecoWithBuildIdx = CachedSpawnDecoWithBuildIdx;
}

void ResolveServerMoveNames(int32& SingleIdx, int32& SingleNoBaseIdx, int32& DualIdx, int32& DualNoBaseIdx, int32& DualHybridIdx)
{
    static bool bResolved = false;
    static int32 CachedSingleIdx = 0;
    static int32 CachedSingleNoBaseIdx = 0;
    static int32 CachedDualIdx = 0;
    static int32 CachedDualNoBaseIdx = 0;
    static int32 CachedDualHybridIdx = 0;

    if (!bResolved)
    {
        bResolved = true;
        UClass* CharacterClass = ACharacter::StaticClass();

        if (CharacterClass)
        {
            UFunction* Func = CharacterClass->GetFunction("Character", "ServerMove");
            if (Func)
                CachedSingleIdx = Func->Name.ComparisonIndex;
            Func = CharacterClass->GetFunction("Character", "ServerMoveNoBase");
            if (Func)
                CachedSingleNoBaseIdx = Func->Name.ComparisonIndex;
            Func = CharacterClass->GetFunction("Character", "ServerMoveDual");
            if (Func)
                CachedDualIdx = Func->Name.ComparisonIndex;
            Func = CharacterClass->GetFunction("Character", "ServerMoveDualNoBase");
            if (Func)
                CachedDualNoBaseIdx = Func->Name.ComparisonIndex;
            Func = CharacterClass->GetFunction("Character", "ServerMoveDualHybridRootMotion");
            if (Func)
                CachedDualHybridIdx = Func->Name.ComparisonIndex;
        }
    }

    SingleIdx = CachedSingleIdx;
    SingleNoBaseIdx = CachedSingleNoBaseIdx;
    DualIdx = CachedDualIdx;
    DualNoBaseIdx = CachedDualNoBaseIdx;
    DualHybridIdx = CachedDualHybridIdx;
}

void ProcessEventHook(UObject* Obj, UFunction* Func, void* Params)
{
    int32 SpawnDecoIdx = 0;
    int32 SpawnDecoWithBuildIdx = 0;
    ResolvePEHookNames(SpawnDecoIdx, SpawnDecoWithBuildIdx);

    int32 NameIdx = Func->Name.ComparisonIndex;

    bool bSpawnDeco = SpawnDecoIdx ? NameIdx == SpawnDecoIdx : Func->GetName() == "ServerSpawnDeco";
    bool bSpawnDecoWithBuild = SpawnDecoWithBuildIdx ? NameIdx == SpawnDecoWithBuildIdx : Func->GetName() == "ServerCreateBuildingAndSpawnDeco";

    if (bSpawnDeco) {
        ProcessEventOG(Obj, Func, Params);
        auto TT = (AFortTrapTool*)Obj;

        auto Def = TT->ItemDefinition;
        auto Pawn = (AFortPlayerPawn*)TT->GetOwner();
        auto PC = (AFortPlayerController*)Pawn->GetOwner();

        if (!PC->bInfiniteAmmo) {
            Remove(PC, Def);
        }

        return;
    }

    else if (bSpawnDecoWithBuild)
    {
        struct ServerSpawnDeco_Params {
            FVector Location;
            FRotator Rotation;
            ABuildingSMActor* AttachedActor;
        };

        FVector TrapLocation;
        FRotator TrapRotation{};
        FVector BuildLocation;
        FRotator BuildRotation{};
        ABuildingSMActor* NewBuilding = nullptr;

        struct parms {
            FVector BuildingLocation;
            FRotator BuildingRotation;
            FVector Location;
            FRotator Rotation;
        };

        parms* Param = (parms*)Params;

        TrapLocation = Param->Location;
        TrapRotation = Param->Rotation;
        BuildLocation = Param->BuildingLocation;
        BuildRotation = Param->BuildingRotation;

        UClass* BuildingClass = APBWA_S1_Floor_C::StaticClass();
        char a7;
        TArray<AActor*> BuildingsToRemove;

        if (!CantBuild(GetWorld(), BuildingClass, BuildLocation, BuildRotation, false, &BuildingsToRemove, &a7)) {
            auto PC = (AFortPlayerControllerAthena*)Obj;
            if (!PC->bBuildFree) {
                auto ResDef = GetFortKismet()->K2_GetResourceItemDefinition(((ABuildingSMActor*)BuildingClass->DefaultObject)->ResourceType);
                Remove(PC, ResDef, 10);
            }

            NewBuilding = SpawnActor<ABuildingSMActor>(BuildingClass, BuildLocation, BuildRotation, PC);
            uint8 Team = *(uint8*)(__int64(PC->PlayerState) + 0xE60);

            NewBuilding->bPlayerPlaced = true;
            NewBuilding->InitializeKismetSpawnedBuildingActor(NewBuilding, PC, true);
            NewBuilding->TeamIndex = Team;
            NewBuilding->Team = EFortTeam(Team);

            for (int32 i = 0; i < BuildingsToRemove.Num(); i++) {
                BuildingsToRemove[i]->K2_DestroyActor();
            }
            BuildingsToRemove.FreeArray();
        }

        ServerSpawnDeco_Params ServerSpawnDeco_params = {
            TrapLocation,
            TrapRotation,
            NewBuilding
        };

        auto SSD = AFortDecoTool::StaticClass()->DefaultObject->Class->GetFunction("FortDecoTool", "ServerSpawnDeco");
        ProcessEvent(Obj, SSD, &ServerSpawnDeco_params);
        return;
    }

    int32 SingleIdx = 0;
    int32 SingleNoBaseIdx = 0;
    int32 DualIdx = 0;
    int32 DualNoBaseIdx = 0;
    int32 DualHybridIdx = 0;
    ResolveServerMoveNames(SingleIdx, SingleNoBaseIdx, DualIdx, DualNoBaseIdx, DualHybridIdx);

    bool bSingle = SingleIdx && NameIdx == SingleIdx;
    bool bSingleNoBase = SingleNoBaseIdx && NameIdx == SingleNoBaseIdx;
    bool bDual = DualIdx && NameIdx == DualIdx;
    bool bDualNoBase = DualNoBaseIdx && NameIdx == DualNoBaseIdx;
    bool bDualHybrid = DualHybridIdx && NameIdx == DualHybridIdx;
    bool bSingleMove = bSingle || bSingleNoBase;
    bool bDualMove = bDual || bDualNoBase || bDualHybrid;
    if ((bSingleMove || bDualMove) && Obj && Params && Obj->IsA(AFortPlayerPawn::StaticClass()))
    {
        AFortPlayerPawn* MovePawn = (AFortPlayerPawn*)Obj;
        bool bTrackJump = IsHumanController((AActor*)MovePawn->Controller) && IsHumanPawnInSkydiveState(MovePawn);
        bool bWasOpen = MovePawn->bIsParachuteOpen;
        bool bWasSkydiving = MovePawn->bIsSkydiving;
        bool bWasRedeploy = MovePawn->bInGliderRedeploy;

        if (bTrackJump)
        {
            uint8* MoveParams = (uint8*)Params;

            // FLAG_JumpPressed is bit 0 in the compressed movement flags.
            if (bDualMove)
            {
                NoteHumanPawnJumpInput(MovePawn, (MoveParams[0x10] & 0x01) != 0);
                NoteHumanPawnJumpInput(MovePawn, (MoveParams[0x34] & 0x01) != 0);
            }
            else
            {
                NoteHumanPawnJumpInput(MovePawn, (MoveParams[0x1C] & 0x01) != 0);
            }

            // Fallback: the client's packed movement mode itself changed between
            // gliding (MOVE_Custom/Parachuting) and skydiving (MOVE_Custom/Skydiving).
            uint8 PackedClientMode = 0;
            if (bDualHybrid || bDual)
                PackedClientMode = MoveParams[0x50];
            else if (bDualNoBase)
                PackedClientMode = MoveParams[0x3C];
            else if (bSingle)
                PackedClientMode = MoveParams[0x38];
            else if (bSingleNoBase)
                PackedClientMode = MoveParams[0x24];
            NoteHumanPawnClientMovementMode(MovePawn, PackedClientMode);
        }

        ProcessEventOG(Obj, Func, Params);

        // Native movement or the client-mode fallback changed the glider state for this press.
        if (bTrackJump &&
            (MovePawn->bIsParachuteOpen != bWasOpen || MovePawn->bIsSkydiving != bWasSkydiving || MovePawn->bInGliderRedeploy != bWasRedeploy))
        {
            FGliderControlState& State = GliderControlStates[MovePawn];
            State.bJumpPressPending = false;
            State.bJumpWasDown = true;
            UWorld* World = GetWorld();
            if (World)
                State.LastToggleTime = GetStatics()->GetTimeSeconds(World);
        }
        return;
    }

    return ProcessEventOG(Obj, Func, Params);
}