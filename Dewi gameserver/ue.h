#pragma once
#include "SDK.hpp"
#include "BackendStuff.h"
#include <fstream>
#include <set>

using namespace SDK;
using namespace Params;
using namespace std;

bool Ready = false;

typedef __int64 _QWORD;

//#define PEVENT

static UNetDriver* (*CreateNetDriver)(void*, void*, FName) = decltype(CreateNetDriver)(__int64(GetModuleHandleW(0)) + 0x4573990);
static __int64* (*GetInventoryOwnerFromWeapon)(void*) = decltype(GetInventoryOwnerFromWeapon)(__int64(GetModuleHandleW(0)) + 0x25EE400);
static bool (*InitListen)(void*, void*, FURL&, bool, FString&) = decltype(InitListen)(__int64(GetModuleHandleW(0)) + 0xD44C40);
static void (*SetWorld)(void*, void*) = decltype(SetWorld)(__int64(GetModuleHandleW(0)) + 0x42C2B20);
static void (*ServerReplicateActors)(void*) = decltype(ServerReplicateActors)(__int64(GetModuleHandleW(0)) + 0x1023F60);
static UObject* (*StaticFindObjectOG)(UClass*, UObject* Package, const wchar_t* OrigInName, bool ExactClass) = decltype(StaticFindObjectOG)(__int64(GetModuleHandleW(0)) + 0x2E1C4B0);
static UObject* (*StaticLoadObjectOG)(UClass* Class, UObject* InOuter, const TCHAR* Name, const TCHAR* Filename, uint32_t LoadFlags, UObject* Sandbox, bool bAllowObjectReconciliation, void*) = decltype(StaticLoadObjectOG)(__int64(GetModuleHandleW(0)) + 0x2E1CD60);
static bool (*InternalTryActivateAbility)(UAbilitySystemComponent* AbilitySystemComp, FGameplayAbilitySpecHandle AbilityToActivate, FPredictionKey InPredictionKey, UGameplayAbility** OutInstancedAbility, void* OnGameplayAbilityEndedDelegate, const FGameplayEventData* TriggerEventData) = decltype(InternalTryActivateAbility)(__int64(GetModuleHandleW(0)) + 0x6B33F0);
static FGameplayAbilitySpecHandle* (__fastcall* GiveAbilityOG)(UAbilitySystemComponent*, FGameplayAbilitySpecHandle*, FGameplayAbilitySpec) = decltype(GiveAbilityOG)(__int64(GetModuleHandleW(0)) + 0x6B19E0);
static void (*FGameplayAbilitySpecCtor)(FGameplayAbilitySpec*, UGameplayAbility*, int, int, UObject*) = decltype(FGameplayAbilitySpecCtor)(__int64(GetModuleHandleW(0)) + 0x6D6DD0);
static __int64 (*CantBuild)(UWorld*, UObject*, FVector, FRotator, char, void*, char*) = decltype(CantBuild)(__int64(GetModuleHandleW(0)) + 0x1E57790);
static ABuildingSMActor* (*ReplaceBuildingActor)(ABuildingSMActor* BuildingSMActor, unsigned int a2, UObject* a3, unsigned int a4, int a5, bool bMirrored, AFortPlayerControllerAthena* PC) = decltype(ReplaceBuildingActor)(__int64(GetModuleHandleW(0)) + 0x1B951B0);
static __int64(__fastcall* GiveAbilityAndActivateOnce)(void*, FGameplayAbilitySpecHandle*, FGameplayAbilitySpec) = decltype(GiveAbilityAndActivateOnce)(__int64(GetModuleHandleW(0)) + 0x6B1B00);
static LPVOID(*ProcessEvent)(void*, void*, void*) = nullptr;
static void(*RemoveFromAlivePlayers)(AFortGameModeAthena*, AFortPlayerControllerAthena*, APlayerState*, AFortPlayerPawn*, UFortWeaponItemDefinition*, EDeathCause, char) = decltype(RemoveFromAlivePlayers)(__int64(GetModuleHandleW(0)) + 0x18ECBB0);
static void(*OnRep_ZiplineState)(AFortPlayerPawn*) = decltype(OnRep_ZiplineState)(__int64(GetModuleHandleW(0)) + 0x2298F10);
static void (*XPCompOnProfileReady)(void*, void*) = decltype(XPCompOnProfileReady)(__int64(GetModuleHandleW(0)) + 0x19A9980);
static bool (*ShowPerkSelect)(AFortAthenaMutator_PerkSystemMutator* Mutator, void* a2) = decltype(ShowPerkSelect)(__int64(GetModuleHandleW(0)) + 0x1A934C0);
static __int64 (*GetAccID1)(__int64, __int64) = decltype(GetAccID1)(__int64(GetModuleHandleW(0)) + 0x22DC390);
static __int64 (*GetAccID2)(__int64, __int64) = decltype(GetAccID2)(__int64(GetModuleHandleW(0)) + 0xAE5CB0);
void (*BotManagerSetupStuffIdk)(__int64 BotManaager, __int64 Pawn, __int64 BehaviorTree, __int64 a4, DWORD* SkillLevel, __int64 idk, __int64 StartupInventory, __int64 BotNameSettings, __int64 idk_1, BYTE* CanRespawnOnDeath, unsigned __int8 BitFieldDataThing, BYTE* CustomSquadId, FFortAthenaAIBotRunTimeCustomizationData InRuntimeBotData) = decltype(BotManagerSetupStuffIdk)(__int64(GetModuleHandleW(0)) + 0x19D93F0);
static void (*SetMatchPlacement)(AFortPlayerStateAthena* PlayerState, int PlacementARg) = nullptr;
static __int64 (*StartAircraftPhase)(AFortGameModeAthena* GameMode, char a2) = nullptr;
static char (*GameSession_KickPlayer)(AGameSession*, AController*) = decltype(GameSession_KickPlayer)(__int64(GetModuleHandleW(0)) + 0x20DFE60);


enum class ELoadoutType : uint8
{
    LateGame = 0,
    CustomLTM = 1,
    MAX = 2
};

template <typename T = UObject>
T* Cast(UObject* Object, bool bCastOnly = false)
{
    if (Object)
    {
        if (!bCastOnly)
        {
            return Object->IsA(T::StaticClass()) ? (T*)Object : nullptr;
        }
        else
        {
            return (T*)Object;
        }
    }
    else
    {
        return nullptr;
    }
}

struct Loadout
{
    map<UFortItemDefinition*, vector<int>> ItemDefinitions{};
    ELoadoutType LoadoutType;
};

vector<Loadout> Loadouts{};
int MaxPlayersPerTeam = 1;
int MaxSquadSize = 1;
int CurrentPlayersOnTeam = 0;
uint8 NextIdx = 3;
uint8 FirstTeam = 3;
uint8 LastTeam = 3;
bool bIsLargeTeamGame = false;
bool bEnableLooting = false;
bool bArsenal = false;
bool bStormKing = false;
bool bSkipAircraft = false;
bool bSolos = true;
bool bllamas = true;
// EXPERIMENTAL, DO NOT USE UNLESS YOU KNOW WHAT YOU ARE DOING
//bool bNoTeams = true;
bool bSkipWarmup = false;
bool bBattleLab = false;
bool bLateGame = false;
bool bCreative = false;
bool bTravis = false;
bool bDropZone = false;
bool bTeamRumble = false;
bool bEnableScoringSystem = false;
bool bEnableSiphon = false;
AFortAIPawn* DadBroPawn = nullptr;
bool BotsEnabled = false;

UObject* TestObj = nullptr;
UObject* CountdownTimer = nullptr;

vector<string> AdminNames{"[Owner] Mxrc3l", "Marvelco"};//real real very secure
vector<string> AdminIps{ "L" };
map<AFortPlayerControllerAthena*, int> ReviveCounts{};

bool RandomPort = false;

FVector BusLocation;

static float XpToGivePerKill = 100.f;
static float XpMultiplierTime = 10.f;

static bool StartedEvent = false;

// 60.0f = 1 min
static float Duration = 120.f;
static int Port = 7777;
static string SessionName = "DewiGameSession";

AFortAthenaMutator_Bots* BotMutator = nullptr;
UObject* JerkyLoader = nullptr;
UCompositeDataTable* LootTierData = nullptr;
UCompositeDataTable* LootPackages = nullptr;
UCurveTable* GameData = nullptr;

AActor* BattleBus = nullptr;

void ShowFoundation(ABuildingFoundation* Foundation)
{
    if (!Foundation)
    {
        printf("Invalid Foundation!\n");
        return;
    }

    Foundation->DynamicFoundationType = EDynamicFoundationType::Static;
    Foundation->bServerStreamedInLevel = true;
    Foundation->OnRep_ServerStreamedInLevel();
    Foundation->DynamicFoundationRepData.EnabledState = EDynamicFoundationEnabledState::Enabled;
    Foundation->FoundationEnabledState = EDynamicFoundationEnabledState::Enabled;
    Foundation->OnRep_DynamicFoundationRepData();
    Foundation->SetDynamicFoundationEnabled(true);
}

void sinCos(float* ScalarSin, float* ScalarCos, float Value)
{
    float quotient = (0.31830988618f * 0.5f) * Value;
    if (Value >= 0.0f)
    {
        quotient = (float)((int)(quotient + 0.5f));
    }
    else
    {
        quotient = (float)((int)(quotient - 0.5f));
    }
    float y = Value - (2.0f * 3.1415926535897932f) * quotient;

    float sign;
    if (y > 1.57079632679f)
    {
        y = 3.1415926535897932f - y;
        sign = -1.0f;
    }
    else if (y < -1.57079632679f)
    {
        y = -3.1415926535897932f - y;
        sign = -1.0f;
    }
    else
    {
        sign = +1.0f;
    }

    float y2 = y * y;

    *ScalarSin = (((((-2.3889859e-08f * y2 + 2.7525562e-06f) * y2 - 0.00019840874f) * y2 + 0.0083333310f) * y2 - 0.16666667f) * y2 + 1.0f) * y;

    float p = ((((-2.6051615e-07f * y2 + 2.4760495e-05f) * y2 - 0.0013888378f) * y2 + 0.041666638f) * y2 - 0.5f) * y2 + 1.0f;
    *ScalarCos = sign * p;
}

FQuat FRotToQuat(FRotator Rot)
{
    const float DEG_TO_RAD = 3.1415926535897932f / (180.f);
    const float DIVIDE_BY_2 = DEG_TO_RAD / 2.f;
    float SP, SY, SR;
    float CP, CY, CR;

    sinCos(&SP, &CP, Rot.Pitch * DIVIDE_BY_2);
    sinCos(&SY, &CY, Rot.Yaw * DIVIDE_BY_2);
    sinCos(&SR, &CR, Rot.Roll * DIVIDE_BY_2);

    FQuat RotationQuat;
    RotationQuat.X = CR * SP * SY - SR * CP * CY;
    RotationQuat.Y = -CR * SP * CY - SR * CP * SY;
    RotationQuat.Z = CR * CP * SY - SR * SP * CY;
    RotationQuat.W = CR * CP * CY + SR * SP * SY;

    return RotationQuat;
}

int GetOffset(UObject* Object, std::string Name)
{
    for (UObject* ObjClass = Object->Class; ObjClass; ObjClass = *(UObject**)(__int64(ObjClass) + 0x40))
    {
        void* Property = *(void**)(__int64(ObjClass) + 0x50);

        if (Property)
        {
            FName* PropFName = (FName*)(__int64(Property) + 0x28);
            string PropName = PropFName ? PropFName->ToString() : "";

            while (Property)
            {
                if (PropName == Name)
                {
                    return *(int*)(__int64(Property) + 0x4C);
                }

                Property = *(void**)(__int64(Property) + 0x20);
                PropFName = (FName*)(__int64(Property) + 0x28);
                PropName = Property ? (PropFName ? PropFName->ToString() : "None") : "None";
            }
        }
    }

    return 0;
}

template <typename T>
static T* StaticFindObject(string ObjectName)
{
    auto NameWStr = wstring(ObjectName.begin(), ObjectName.end()).c_str();

    return (T*)StaticFindObjectOG(T::StaticClass(), nullptr, NameWStr, false);
}

template<typename T>
T* StaticLoadObject(string name)
{
    T* Object = StaticFindObject<T>(name);

    if (!Object)
    {
        auto Name = std::wstring(name.begin(), name.end()).c_str();
        Object = (T*)StaticLoadObjectOG(T::StaticClass(), nullptr, Name, nullptr, 0, nullptr, false, nullptr);
    }

    return Object;
}

inline int FindOffsetStruct(const std::string& StructName, const std::string& MemberName, bool bWarnIfNotFound = true)
{
    UObject* Struct = StaticFindObject<UObject>(StructName);

    if (!Struct)
    {
        if (bWarnIfNotFound)


            return 0;
    }

    // LOG_INFO(LogFinder, "Struct: {}", Struct->GetFullName());

    for (auto CurrentClass = Struct; CurrentClass; CurrentClass = *(UObject**)(__int64(CurrentClass) + 0x40))
    {
        void* Property = *(void**)(__int64(CurrentClass) + 0x50);

        if (Property)
        {
            std::string PropName = ((FName*)(__int64(Property) + 0x28))->ToString();

            if (PropName == MemberName)
            {
                return *(int*)(__int64(Property) + 0x4c);
            }

            while (Property)
            {
                // LOG_INFO(LogFinder, "PropName: {}", PropName);

                if (PropName == MemberName)
                {
                    return *(int*)(__int64(Property) + 0x4c);
                }

                Property = *(void**)(__int64(Property) + 0x20);
                PropName = Property ? ((FName*)(__int64(Property) + 0x28))->ToString() : "";
            }
        }
    }



    return -1;
}

UFortEngine* GetEngine()
{
    static UFortEngine* Engine = UObject::FindObject<UFortEngine>("FortEngine_");
    return Engine;
}

UWorld* GetWorld()
{
    return GetEngine()->GameViewport->World;
}

AFortGameStateAthena* GetGameState()
{
    return (AFortGameStateAthena*)GetWorld()->GameState;
}

AFortGameModeAthena* GetGameMode()
{
    return (AFortGameModeAthena*)GetWorld()->AuthorityGameMode;
}

UFortKismetLibrary* GetFortKismet()
{
    return (UFortKismetLibrary*)UFortKismetLibrary::StaticClass()->DefaultObject;
}

UGameplayStatics* GetStatics()
{
    return (UGameplayStatics*)UGameplayStatics::StaticClass()->DefaultObject;
}

UKismetMathLibrary* GetMath()
{
    return (UKismetMathLibrary*)UKismetMathLibrary::StaticClass()->DefaultObject;
}

static UFortItemDefinition* BossKeycardDefs[5] = {};

static std::string KeycardLowerStr(std::string S)
{
	for (size_t i = 0; i < S.size(); i++)
	{
		if (S[i] >= 'A' && S[i] <= 'Z')
			S[i] = (char)(S[i] - 'A' + 'a');
	}
	return S;
}

static bool IsKeycardDef(UFortItemDefinition* Def)
{
	if (!Def)
		return false;
	for (int i = 0; i < 5; i++)
	{
		if (BossKeycardDefs[i] == Def)
			return true;
	}
	std::string Name = KeycardLowerStr(Def->GetName());
	    return Name.find("keycard") != std::string::npos || Name.find("key_card") != std::string::npos;
}

static std::string ToLowerCopy(std::string S)
{
	for (size_t i = 0; i < S.size(); i++)
	{
		if (S[i] >= 'A' && S[i] <= 'Z')
			S[i] = (char)(S[i] - 'A' + 'a');
	}
	return S;
}

static bool PlayerHasItemDefinition(AFortPlayerControllerAthena* PC, UFortItemDefinition* Def)
{
	if (!PC || !PC->WorldInventory || !Def)
		return false;
	for (int i = 0; i < PC->WorldInventory->Inventory.ReplicatedEntries.Num(); i++)
	{
		if (PC->WorldInventory->Inventory.ReplicatedEntries[i].ItemDefinition == Def)
			return true;
	}
	return false;
}

static bool IsHumanController(AActor* Owner)
{
	if (!Owner || !Owner->Class || Owner->IsActorBeingDestroyed())
		return false;
	if (!Owner->IsA(AFortPlayerControllerAthena::StaticClass()))
		return false;
	if (Owner->IsA(AFortAthenaAIBotController::StaticClass()))
		return false;
	return true;
}

static bool IsHumanPlayerState(AFortPlayerStateAthena* PS)
{
	return PS && IsHumanController(PS->GetOwner());
}

// Server-authoritative match roster. Humans and bots are both real controllers
// with AFortPlayerStateAthena states; bots are tracked in the match player list
// and in GameMode->AliveBots, and count the same as humans for alive totals.
struct FMatchAliveInfo
{
	int HumanCount = 0;
	int BotCount = 0;
	int TeamCount = 0;
	std::vector<AController*> Controllers;
	std::vector<AFortPlayerStateAthena*> PlayerStates;
	std::vector<uint8> Teams;
	std::vector<uint8> IsBots;
};

static AFortGameStateAthena* MatchStateGameState = nullptr;
static bool bMatchVictoryPending = false;
static bool bMatchVictoryHandled = false;
static int MatchLastAliveTotal = -1;
static float MatchNextRosterCheckTime = 0.f;
static std::set<AFortPlayerStateAthena*> MatchRegisteredBots;

static void ResetMatchStateForGameState(AFortGameStateAthena* GameState)
{
	if (!GameState || MatchStateGameState == GameState)
		return;
	MatchStateGameState = GameState;
	bMatchVictoryPending = false;
	bMatchVictoryHandled = false;
	MatchLastAliveTotal = -1;
	MatchNextRosterCheckTime = 0.f;
	MatchRegisteredBots.clear();
}

static bool IsAliveMatchController(AController* Controller, AController* ExcludeController = nullptr, bool bIsBot = false)
{
	if (!Controller || Controller == ExcludeController || Controller->IsActorBeingDestroyed())
		return false;
	APlayerState* PlayerState = Controller->PlayerState;
	if (!PlayerState || PlayerState->IsActorBeingDestroyed())
		return false;
	APawn* ControllerPawn = Controller->Pawn;
	if (ControllerPawn)
	{
		if (ControllerPawn->IsActorBeingDestroyed())
			return false;
		if (!ControllerPawn->IsA(AFortPawn::StaticClass()) || ((AFortPawn*)ControllerPawn)->IsDead())
			return false;
	}
	else if (bIsBot)
	{
		return false;
	}
	if (PlayerState->IsA(AFortPlayerStateAthena::StaticClass()) && ((AFortPlayerStateAthena*)PlayerState)->IsPlayerDead())
		return false;
	return true;
}

static FMatchAliveInfo GetAliveMatchInfo(AController* ExcludeController = nullptr)
{
	FMatchAliveInfo Info;
	AFortGameModeAthena* GameMode = GetGameMode();
	AFortGameStateAthena* GameState = GetGameState();
	if (!GameMode || !GameState)
		return Info;

	std::vector<AController*> SeenControllers;
	std::vector<int> SeenTeams;
	auto Consider = [&](AController* Controller, bool bIsBot)
	{
		if (!IsAliveMatchController(Controller, ExcludeController, bIsBot))
			return;
		for (size_t i = 0; i < SeenControllers.size(); i++)
		{
			if (SeenControllers[i] == Controller)
				return;
		}
		APlayerState* RawPlayerState = Controller->PlayerState;
		if (!RawPlayerState)
			return;
		SeenControllers.push_back(Controller);
		if (bIsBot)
			Info.BotCount++;
		else
			Info.HumanCount++;
		uint8 Team = *(uint8*)(__int64(RawPlayerState) + 0xE60);
		bool bTeamSeen = false;
		for (size_t i = 0; i < SeenTeams.size(); i++)
		{
			if (SeenTeams[i] == (int)Team)
			{
				bTeamSeen = true;
				break;
			}
		}
		if (!bTeamSeen)
			SeenTeams.push_back((int)Team);
		Info.Controllers.push_back(Controller);
		Info.PlayerStates.push_back((AFortPlayerStateAthena*)RawPlayerState);
		Info.Teams.push_back(Team);
		Info.IsBots.push_back(bIsBot ? 1 : 0);
	};

	for (int i = 0; i < GameMode->AlivePlayers.Num(); i++)
	{
		if (GameMode->AlivePlayers[i])
			Consider((AController*)GameMode->AlivePlayers[i], false);
	}
	for (int i = 0; i < GameMode->AliveBots.Num(); i++)
	{
		if (GameMode->AliveBots[i])
			Consider((AController*)GameMode->AliveBots[i], true);
	}
	// Count any alive bot that is already in the match player list but was not yet in AliveBots.
	for (int i = 0; i < GameState->PlayerArray.Num(); i++)
	{
		AFortPlayerStateAthena* OtherState = Cast<AFortPlayerStateAthena>(GameState->PlayerArray[i]);
		if (!OtherState)
			continue;
		AActor* OwnerActor = OtherState->GetOwner();
		if (!OwnerActor || !OwnerActor->IsA(AFortAthenaAIBotController::StaticClass()))
			continue;
		Consider((AController*)OwnerActor, true);
	}

	Info.TeamCount = (int)SeenTeams.size();
	return Info;
}

static FMatchAliveInfo SyncMatchCounts()
{
	FMatchAliveInfo Info = GetAliveMatchInfo();
	AFortGameStateAthena* GameState = GetGameState();
	if (!GameState)
		return Info;
	ResetMatchStateForGameState(GameState);

	int TotalAlive = Info.HumanCount + Info.BotCount;
	if (GameState->PlayerBotsLeft != Info.BotCount)
	{
		GameState->PlayerBotsLeft = Info.BotCount;
		GameState->OnRep_PlayerBotsLeft();
	}
	if (GameState->PlayersLeft != TotalAlive)
	{
		GameState->PlayersLeft = TotalAlive;
		GameState->OnRep_PlayersLeft();
	}
	if (GameState->TeamsLeft != Info.TeamCount)
	{
		GameState->TeamsLeft = Info.TeamCount;
		GameState->OnRep_TeamsLeft();
	}
	int TotalBots = (int)MatchRegisteredBots.size();
	if (GameState->TotalPlayersBots < TotalBots)
		GameState->TotalPlayersBots = TotalBots;
	return Info;
}

static bool EnsureBotRegistered(AController* Controller)
{
	if (!Controller || !Controller->IsA(AFortAthenaAIBotController::StaticClass()))
		return false;
	AFortGameModeAthena* GameMode = GetGameMode();
	AFortGameStateAthena* GameState = GetGameState();
	if (!GameMode || !GameState)
		return false;
	AFortPlayerStateAthena* PlayerState = Cast<AFortPlayerStateAthena>(Controller->PlayerState);
	if (!PlayerState)
		return false;
	ResetMatchStateForGameState(GameState);

	bool bChanged = false;
	bool bInPlayerArray = false;
	for (int i = 0; i < GameState->PlayerArray.Num(); i++)
	{
		if (GameState->PlayerArray[i] == PlayerState)
		{
			bInPlayerArray = true;
			break;
		}
	}
	if (!bInPlayerArray)
	{
		APlayerState* RawPlayerState = PlayerState;
		GameState->PlayerArray.Add(RawPlayerState);
		bChanged = true;
	}

	bool bInAliveBots = false;
	for (int i = 0; i < GameMode->AliveBots.Num(); i++)
	{
		if (GameMode->AliveBots[i] == (AFortAthenaAIBotController*)Controller)
		{
			bInAliveBots = true;
			break;
		}
	}
	if (!bInAliveBots && IsAliveMatchController(Controller, nullptr, true))
	{
		AFortAthenaAIBotController* BotController = (AFortAthenaAIBotController*)Controller;
		GameMode->AliveBots.Add(BotController);
		bChanged = true;
	}

	if (MatchRegisteredBots.insert(PlayerState).second)
		bChanged = true;

	SyncMatchCounts();
	return bChanged;
}

static int GetMatchPlacementForVictim(AController* VictimController)
{
	FMatchAliveInfo Info = GetAliveMatchInfo(VictimController);
	return Info.HumanCount + Info.BotCount + 1;
}

static void MarkMatchEliminationPending()
{
	AFortGameStateAthena* GameState = GetGameState();
	if (!GameState)
		return;
	ResetMatchStateForGameState(GameState);
	if (GameState->GamePhase < EAthenaGamePhase::Aircraft || GameState->GamePhase >= EAthenaGamePhase::EndGame)
		return;
	bMatchVictoryPending = true;
}

void TickMatchVictory();

static void BroadcastKillFeed(AFortPlayerStateAthena* KillerState, AFortPlayerStateAthena* VictimState)
{
	if (!KillerState || !VictimState)
		return;
	AFortGameStateAthena* GameState = GetGameState();
	if (!GameState)
		return;
	for (int i = 0; i < GameState->PlayerArray.Num(); i++)
	{
		AFortPlayerStateAthena* OtherState = Cast<AFortPlayerStateAthena>(GameState->PlayerArray[i]);
		if (!OtherState)
			continue;
		AActor* Owner = OtherState->GetOwner();
		if (!IsHumanController(Owner))
			continue;
		((AFortPlayerControllerAthena*)Owner)->ClientReceiveKillNotification((AFortPlayerStateZone*)KillerState, (AFortPlayerStateZone*)VictimState);
	}
}

//static ofstream LogStream = ofstream("GSLOG.txt");
void Log(string msg)
{
    cout << msg << endl;
    //LogStream << msg << endl;
}

FString Conv_NameToString(FName name)
{
    return ((UKismetStringLibrary*)UKismetStringLibrary::StaticClass()->DefaultObject)->Conv_NameToString(name);
}

FName Conv_StringToName(FString str)
{
    return ((UKismetStringLibrary*)UKismetStringLibrary::StaticClass()->DefaultObject)->Conv_StringToName(str);
}

// ---------------------------------------------------------------------------
// Human skydive / glider control: pressing jump (Space) in the air toggles
// between free fall (skydiving) and the glider, so the glider can be closed
// to free fall and redeployed again.
// ---------------------------------------------------------------------------
struct FGliderControlState
{
    bool bJumpWasDown = false;
    bool bServerJumpHeld = false;
    bool bJumpPressPending = false;
    float LastToggleTime = -100.f;
    bool bObservedStateValid = false;
    bool bObservedParachuteOpen = false;
    bool bObservedSkydiving = false;
    bool bObservedRedeploy = false;
    bool bClientMovementModeValid = false;
    uint8 LastClientMovementMode = 0;
};

static std::map<AFortPlayerPawn*, FGliderControlState> GliderControlStates;
static AFortGameStateAthena* GliderControlGameState = nullptr;
static const float GliderToggleCooldown = 0.20f;

static bool IsHumanPawnInSkydiveState(AFortPlayerPawn* Pawn)
{
    if (!Pawn || Pawn->IsActorBeingDestroyed())
        return false;
    if (((AFortPawn*)Pawn)->IsDead())
        return false;
    return Pawn->bIsSkydiving || Pawn->bIsParachuteOpen || Pawn->bInGliderRedeploy;
}

static void NoteHumanPawnJumpInput(AFortPlayerPawn* Pawn, bool bJumpHeld)
{
    if (!Pawn || !IsHumanController((AActor*)Pawn->Controller) || !IsHumanPawnInSkydiveState(Pawn))
        return;
    FGliderControlState& State = GliderControlStates[Pawn];
    if (bJumpHeld && !State.bServerJumpHeld)
        State.bJumpPressPending = true;
    State.bServerJumpHeld = bJumpHeld;
}

static void SetHumanGliderMovementMode(AFortPlayerPawn* Pawn, EFortCustomMovement Mode)
{
    if (!Pawn || !Pawn->CharacterMovement)
        return;

    UCharacterMovementComponent* Movement = Pawn->CharacterMovement;
    if (Movement->MovementMode == EMovementMode::MOVE_Custom &&
        Movement->CustomMovementMode == (uint8)Mode)
        return;

    Movement->SetMovementMode(EMovementMode::MOVE_Custom, (uint8)Mode);
}

static uint8 PackedHumanGliderMovementMode(EFortCustomMovement Mode)
{
    return (uint8)EMovementMode::MOVE_Custom | ((uint8)Mode << 4);
}

static bool ToggleHumanGliderState(AFortPlayerPawn* Pawn, const char* Source);

static void NoteHumanPawnClientMovementMode(AFortPlayerPawn* Pawn, uint8 PackedMode)
{
    if (!Pawn || !IsHumanController((AActor*)Pawn->Controller) || !IsHumanPawnInSkydiveState(Pawn))
        return;

    FGliderControlState& State = GliderControlStates[Pawn];
    uint8 PreviousMode = State.LastClientMovementMode;
    bool bHadPreviousMode = State.bClientMovementModeValid;
    State.LastClientMovementMode = PackedMode;
    State.bClientMovementModeValid = true;

    uint8 PackedSkydiving = PackedHumanGliderMovementMode(EFortCustomMovement::Skydiving);
    uint8 PackedParachuting = PackedHumanGliderMovementMode(EFortCustomMovement::Parachuting);

    if (bHadPreviousMode && PackedMode == PackedSkydiving && PreviousMode == PackedParachuting &&
        (Pawn->bIsParachuteOpen || Pawn->bInGliderRedeploy) && !Pawn->bIsSkydiving)
    {
        ToggleHumanGliderState(Pawn, "client-movement-mode");
    }
    else if (bHadPreviousMode && PackedMode == PackedParachuting && PreviousMode == PackedSkydiving &&
        Pawn->bIsSkydiving && !Pawn->bIsParachuteOpen && !Pawn->bInGliderRedeploy)
    {
        ToggleHumanGliderState(Pawn, "client-movement-mode");
    }
}

static bool ToggleHumanGliderState(AFortPlayerPawn* Pawn, const char* Source)
{
    if (!Pawn || !IsHumanPawnInSkydiveState(Pawn) || !Pawn->CharacterMovement)
        return false;

    UWorld* World = GetWorld();
    if (!World)
        return false;

    float Now = GetStatics()->GetTimeSeconds(World);
    FGliderControlState& State = GliderControlStates[Pawn];
    if (State.LastToggleTime >= 0.f && (Now - State.LastToggleTime) < GliderToggleCooldown)
        return false;

    bool bWasParachuteOpen = Pawn->bIsParachuteOpen;
    bool bWasSkydiving = Pawn->bIsSkydiving;
    bool bWasRedeploy = Pawn->bInGliderRedeploy;
    bool bWasForcedOpen = Pawn->bIsParachuteForcedOpen;
    int32 OldMovementMode = (int32)Pawn->CharacterMovement->MovementMode;
    int32 OldCustomMode = (int32)Pawn->CharacterMovement->CustomMovementMode;

    if (bWasParachuteOpen || bWasRedeploy)
    {
        Pawn->bInGliderRedeploy = false;
        Pawn->bLocalInGliderRedeploy = false;
        Pawn->bIsParachuteForcedOpen = false;
        Pawn->bParachuteLockedOpen = false;
        Pawn->bLocalParachuteLockedOpen = false;
        Pawn->bIsParachuteOpen = false;
        Pawn->bIsSkydiving = true;
        Pawn->bLocalIsSkydiving = true;

        if (bWasSkydiving != Pawn->bIsSkydiving)
            Pawn->OnRep_IsSkydiving(bWasSkydiving);
        if (bWasParachuteOpen)
            Pawn->OnRep_IsParachuteOpen(true);
        if (bWasForcedOpen)
            Pawn->OnRep_IsParachuteForcedOpen();
        if (bWasRedeploy)
            Pawn->OnRep_ReplicatedInGliderRedeploy();

        // The closed glider must return to the skydive movement mode, not stay
        // in the gliding mode, or the game opens the glider again and keeps gliding.
        SetHumanGliderMovementMode(Pawn, EFortCustomMovement::Skydiving);
        Pawn->ForceNetUpdate();

        State.LastToggleTime = Now;
        Log(std::string("Glider: start freefall (") + (Source ? Source : "") + ") movement " +
            std::to_string(OldMovementMode) + "/" + std::to_string(OldCustomMode) + " -> " +
            std::to_string((int32)Pawn->CharacterMovement->MovementMode) + "/" + std::to_string((int32)Pawn->CharacterMovement->CustomMovementMode));
        return true;
    }

    if (bWasSkydiving)
    {
        Pawn->ForceOpenParachuteAndOverrideGlider(nullptr, false, true);

        // A player-opened glider must be closable again with Space.
        if (Pawn->bIsParachuteForcedOpen)
        {
            Pawn->bIsParachuteForcedOpen = false;
            Pawn->OnRep_IsParachuteForcedOpen();
        }
        if (Pawn->bParachuteLockedOpen)
        {
            Pawn->bParachuteLockedOpen = false;
            Pawn->bLocalParachuteLockedOpen = false;
            Pawn->OnRep_ParachuteLockedOpen();
        }

        if (!Pawn->bIsParachuteOpen)
        {
            Pawn->bIsSkydiving = false;
            Pawn->bLocalIsSkydiving = false;
            Pawn->bIsParachuteOpen = true;
            Pawn->bInGliderRedeploy = true;
            Pawn->bLocalInGliderRedeploy = true;
            Pawn->OnRep_IsSkydiving(true);
            Pawn->OnRep_IsParachuteOpen(false);
            Pawn->OnRep_ReplicatedInGliderRedeploy();
        }
        else if (Pawn->bIsSkydiving)
        {
            Pawn->bIsSkydiving = false;
            Pawn->bLocalIsSkydiving = false;
            Pawn->OnRep_IsSkydiving(true);
        }

        SetHumanGliderMovementMode(Pawn, EFortCustomMovement::Parachuting);
        Pawn->ForceNetUpdate();

        State.LastToggleTime = Now;
        Log(std::string("Glider: redeploy (") + (Source ? Source : "") + ") movement " +
            std::to_string(OldMovementMode) + "/" + std::to_string(OldCustomMode) + " -> " +
            std::to_string((int32)Pawn->CharacterMovement->MovementMode) + "/" + std::to_string((int32)Pawn->CharacterMovement->CustomMovementMode));
        return true;
    }

    return false;
}

static bool IsJumpInputAbility(UGameplayAbility* Ability)
{
    if (!Ability)
        return false;
    if (Ability->IsA(UFortGameplayAbility_Jump::StaticClass()))
        return true;
    std::string Name = ToLowerCopy(Ability->GetName());
    if (Name.find("jump") == std::string::npos)
        return false;
    if (Name.find("boost") != std::string::npos || Name.find("ostrich") != std::string::npos ||
        Name.find("zipline") != std::string::npos || Name.find("hiding") != std::string::npos ||
        Name.find("prop") != std::string::npos)
        return false;
    return true;
}

static void TickGliderControls()
{
    AFortGameStateAthena* GameState = GetGameState();
    if (!GameState)
        return;

    if (GameState != GliderControlGameState)
    {
        GliderControlGameState = GameState;
        GliderControlStates.clear();
    }

    // Native glider redeploy after jumping/falling (press space in the air).
    if (GameState->DefaultGliderRedeployCanRedeploy != 1.f)
    {
        GameState->DefaultGliderRedeployCanRedeploy = 1.f;
        Log("Glider: enabled native glider redeploy");
    }

    UWorld* World = GetWorld();
    if (!World)
        return;

    float Now = GetStatics()->GetTimeSeconds(World);

    for (int32 i = 0; i < GameState->PlayerArray.Num(); i++)
    {
        AFortPlayerStateAthena* PS = Cast<AFortPlayerStateAthena>(GameState->PlayerArray[i]);
        if (!PS || !IsHumanPlayerState(PS))
            continue;

        AFortPlayerControllerAthena* PC = Cast<AFortPlayerControllerAthena>(PS->GetOwner());
        AFortPlayerPawn* Pawn = (PC && !PC->IsActorBeingDestroyed()) ? PC->MyFortPawn : nullptr;

        if (!Pawn || Pawn->IsActorBeingDestroyed() ||
            PS->IsPlayerDead() || !IsHumanPawnInSkydiveState(Pawn))
        {
            if (Pawn)
                GliderControlStates.erase(Pawn);
            continue;
        }

        FGliderControlState& State = GliderControlStates[Pawn];
        bool bJumpDown = Pawn->bPressedJump || State.bServerJumpHeld;
        bool bJumpPress = (bJumpDown && !State.bJumpWasDown) || State.bJumpPressPending;
        State.bJumpPressPending = false;

        // If the native jump ability already changed the glider state, treat that
        // as the toggle immediately so the fallback below cannot undo it.
        bool bOpen = Pawn->bIsParachuteOpen;
        bool bSky = Pawn->bIsSkydiving;
        bool bRedeploy = Pawn->bInGliderRedeploy;
        if (State.bObservedStateValid &&
            (bOpen != State.bObservedParachuteOpen || bSky != State.bObservedSkydiving || bRedeploy != State.bObservedRedeploy))
        {
            State.LastToggleTime = Now;
        }
        State.bObservedStateValid = true;
        State.bObservedParachuteOpen = bOpen;
        State.bObservedSkydiving = bSky;
        State.bObservedRedeploy = bRedeploy;

        if (bJumpPress && (Now - State.LastToggleTime) >= GliderToggleCooldown)
        {
            ToggleHumanGliderState(Pawn, "space-input");
        }

        State.bJumpWasDown = bJumpDown;
    }
}

template<typename T>
T* SpawnActor(FVector Loc, FRotator Rot = {}, AActor* Owner = nullptr)
{
    static UGameplayStatics* statics = (UGameplayStatics*)UGameplayStatics::StaticClass()->DefaultObject;

    FTransform Transform{};
    Transform.Scale3D = FVector(1, 1, 1);
    Transform.Translation = Loc;

    return (T*)statics->FinishSpawningActor(statics->BeginDeferredActorSpawnFromClass(GetWorld(), T::StaticClass(), Transform, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn, Owner), Transform);
}

template<typename T>
T* SpawnActor(UClass* Class, FVector Loc, FRotator Rot = {}, AActor* Owner = nullptr)
{
    static UGameplayStatics* statics = (UGameplayStatics*)UGameplayStatics::StaticClass()->DefaultObject;

    FTransform Transform{};
    Transform.Scale3D = FVector(1, 1, 1);
    Transform.Translation = Loc;
    Transform.Rotation = FRotToQuat(Rot);

    return (T*)statics->FinishSpawningActor(statics->BeginDeferredActorSpawnFromClass(GetWorld(), Class, Transform, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn, Owner), Transform);
}

AFortPickupAthena* SpawnPickup(FVector Loc, UFortItemDefinition* Def, int Count, int LoadedAmmo, EFortPickupSourceTypeFlag SourceTypeFlag = EFortPickupSourceTypeFlag::Tossed, EFortPickupSpawnSource SpawnSource = EFortPickupSpawnSource::Unset, AFortPlayerPawn* Pawn = nullptr, bool Toss = true)
{
    AFortPickupAthena* NewPickup = SpawnActor<AFortPickupAthena>(Loc);
    NewPickup->bRandomRotation = true;
    NewPickup->PrimaryPickupItemEntry.ItemDefinition = Def;
    NewPickup->PrimaryPickupItemEntry.Count = Count;
    NewPickup->PrimaryPickupItemEntry.LoadedAmmo = LoadedAmmo;
    NewPickup->OnRep_PrimaryPickupItemEntry();
    NewPickup->PawnWhoDroppedPickup = Pawn;

    NewPickup->TossPickup(Loc, Pawn, -1, Toss, false, SourceTypeFlag, SpawnSource);

    if (SpawnSource == EFortPickupSpawnSource::Chest || SpawnSource == EFortPickupSpawnSource::AmmoBox)
    {
        NewPickup->bTossedFromContainer = true;
        NewPickup->OnRep_TossedFromContainer();
    }

    return NewPickup;
}

AFortPickupAthena* SpawnPickup(FVector Loc, FFortItemEntry* Entry, EFortPickupSourceTypeFlag SourceTypeFlag = EFortPickupSourceTypeFlag::Tossed, EFortPickupSpawnSource SpawnSource = EFortPickupSpawnSource::Unset, AFortPlayerPawn* Pawn = nullptr, int OverrideCount = 0) //test
{
    if (!Entry)
        return nullptr;

    AFortPickupAthena* NewPickup = SpawnActor<AFortPickupAthena>(Loc);
    NewPickup->bRandomRotation = true;
    //NewPickup->PrimaryPickupItemEntry.Count = OverrideCount != 0 ? OverrideCount : Entry->Count;
    //NewPickup->PrimaryPickupItemEntry.LoadedAmmo = Entry->LoadedAmmo;
    //NewPickup->PrimaryPickupItemEntry.ItemDefinition = Entry->ItemDefinition;
    //NewPickup->PrimaryPickupItemEntry.ItemGuid = Entry->ItemGuid;
    NewPickup->PrimaryPickupItemEntry = *Entry;
    NewPickup->PrimaryPickupItemEntry.Count = OverrideCount != 0 ? OverrideCount : Entry->Count;
    NewPickup->OnRep_PrimaryPickupItemEntry();
    NewPickup->PawnWhoDroppedPickup = Pawn;

    NewPickup->TossPickup(Loc, Pawn, -1, true, false, SourceTypeFlag, SpawnSource);

    if (SpawnSource == EFortPickupSpawnSource::Chest || SpawnSource == EFortPickupSpawnSource::AmmoBox)
    {
        NewPickup->bTossedFromContainer = true;
        NewPickup->OnRep_TossedFromContainer();
    }

    return NewPickup;
}

AActor* GetNearestPawn(AActor* Actor, float MaxDistance = 600.f)
{
    AActor* Last = nullptr;
    float LastDistance = 0;
    for (size_t i = 0; i < GetGameMode()->AlivePlayers.Num(); i++)
    {
        auto PC = GetGameMode()->AlivePlayers[i];
        if (PC && PC->Pawn)
        {
            if (Last)
            {
                if (PC->Pawn->GetDistanceTo(Actor) < LastDistance)
                {
                    LastDistance = PC->Pawn->GetDistanceTo(Actor);
                    Last = PC->Pawn;
                }
            }
            else
            {
                LastDistance = PC->Pawn->GetDistanceTo(Actor);
                Last = PC->Pawn;
            }
        }
    }

    if (LastDistance > MaxDistance)
        Last = nullptr;

    return Last;
}

void GiveXP(AFortPlayerControllerAthena* PC, int CombatXP, int SurvivalXP, int BonusMedalXP, int ChallengeXP, int MatchXP)
{
    UFortPlayerControllerAthenaXPComponent* XPComponent = *(UFortPlayerControllerAthenaXPComponent**)(__int64(PC) + 0x3560);

    if (XPComponent)
    {
        XPComponent->CombatXp += CombatXP;
        XPComponent->SurvivalXp += SurvivalXP;
        XPComponent->MedalBonusXP += BonusMedalXP;
        XPComponent->ChallengeXp += ChallengeXP;
        XPComponent->MatchXp += MatchXP;
        XPComponent->TotalXpEarned += (CombatXP + SurvivalXP + BonusMedalXP + ChallengeXP + MatchXP);
        XPComponent->CachedLevelInfo.LevelXp += XPComponent->TotalXpEarned;
        XPComponent->CachedLevelInfo.BookLevelXp += XPComponent->TotalXpEarned;
        XPComponent->OnXpUpdated(CombatXP, SurvivalXP, BonusMedalXP, ChallengeXP, MatchXP, XPComponent->TotalXpEarned);
    }
}