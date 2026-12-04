#include "Managers/Loop/GameLoop.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"

#include "Managers/Save/SaveSubSystem.h"

#include "IngredientFunctionLibary.h"
#include "GameProjectSettings.h"
#include "Dialog/GuestLibrary.h"
#include "Managers/Dialog&Guest/GuestSubsystem.h"
#include "Managers/Loop/ClientsGenerator.h"

DEFINE_LOG_CATEGORY(LogGameLoop);

void UGameLoop::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    UWorld* World = GetWorld();
    if (!World) { return; }

    const UGameProjectSettings* ProjectSettings = GetDefault<UGameProjectSettings>();
    if (ProjectSettings)
    {
        GameSettings = ProjectSettings->GameSettingsAsset.LoadSynchronous();
    }

    if (!GameSettings)
    {
        UE_LOG(LogGameLoop, Error, TEXT("Initialize: GameSettings asset failed to load! Check GameSettingsAsset in Project Settings and cook configuration."));
        return;
    }

    const FString MapName = World->GetMapName();
    if (!MapName.Contains(TEXT("GAME_LEVEL")))
    {
        UE_LOG(LogGameLoop, Log, TEXT("Initialize: map '%s' is not GAME_LEVEL — GameLoop stays passive."), *MapName);
        return;
    }

    bGameLoopActive = true;
    
    Collection.InitializeDependency<UGuestSubsystem>();
    
    SubscribeToSaveEvents(true);
    InitializeFromSave();
    
    ClientsGenerator clientsGenerator(this, ProjectSettings, GameSettings, _currentDaySnapshot, _metrics);
    clientsGenerator.Process(_currentDaySnapshot, _metrics);

    if (UGuestSubsystem* GuestSys = World->GetSubsystem<UGuestSubsystem>())
    {
        GuestSys->Trim(_currentDaySnapshot.DayClients);
    }
    else
    {
        UE_LOG(LogGameLoop, Warning, TEXT("Initialize: UGuestSubsystem unavailable after InitializeDependency — guests will not be trimmed."));
    }

    
    UE_LOG(LogGameLoop, Log, TEXT("Initialize: day %d prepared, %d client(s), infection %.3f"), _metrics.DayNumber, _currentDaySnapshot.DayClients.Num(), _currentDaySnapshot.VillageInfectionRate);
    
    World->GetTimerManager().SetTimerForNextTick(this, &UGameLoop::TriggerDayStart);
}

void UGameLoop::Deinitialize()
{
    UE_LOG(LogGameLoop, Log, TEXT("Deinitialize: active=%s, state=%s"), bGameLoopActive ? TEXT("true") : TEXT("false"), *UEnum::GetValueAsString(CurrentState));

    SubscribeToSaveEvents(false);
    bGameLoopActive = false;

    Super::Deinitialize();
}

bool UGameLoop::ShouldCreateSubsystem(UObject* Outer) const
{
    if (!Super::ShouldCreateSubsystem(Outer)) { return false; }
    UWorld* World = Cast<UWorld>(Outer);
    if (!World) { return false; }
    const EWorldType::Type WorldType = World->WorldType;
    return WorldType == EWorldType::PIE || WorldType == EWorldType::Game;
}

USaveSubSystem* UGameLoop::GetSaveSubsystem() const
{
    const UWorld* World = GetWorld();
    UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
    return GI ? GI->GetSubsystem<USaveSubSystem>() : nullptr;
}

USaveGameData* UGameLoop::GetSaveData() const
{
    USaveSubSystem* SaveSys = GetSaveSubsystem();
    if (!SaveSys)
    {
        UE_LOG(LogGameLoop, Warning, TEXT("GetSaveData: USaveSubSystem is not available."));
        return nullptr;
    }
    return SaveSys->GetSave<USaveGameData>();
}

void UGameLoop::SubscribeToSaveEvents(bool bSubscribe)
{
    USaveSubSystem* SaveSys = GetSaveSubsystem();
    if (!SaveSys)
    {
        UE_LOG(LogGameLoop, Warning, TEXT("SubscribeToSaveEvents(%s): USaveSubSystem unavailable."), bSubscribe ? TEXT("subscribe") : TEXT("unsubscribe"));
        return;
    }

    if (bSubscribe)
    {
        SaveSys->OnNeedSave.AddDynamic(this, &UGameLoop::HandleNeedSaveBeforeStart);
        UE_LOG(LogGameLoop, Log, TEXT("Subscribed to OnNeedSaveBeforeStart."));
    }
    else
    {
        SaveSys->OnNeedSave.RemoveDynamic(this, &UGameLoop::HandleNeedSaveBeforeStart);
        UE_LOG(LogGameLoop, Log, TEXT("Unsubscribed from OnNeedSaveBeforeStart."));
    }
}

void UGameLoop::HandleNeedSaveBeforeStart()
{
    if (!bGameLoopActive)
    {
        UE_LOG(LogGameLoop, Verbose, TEXT("HandleNeedSaveBeforeStart: skipped (GameLoop inactive)."));
        return;
    }

    USaveGameData* Save = GetSaveData();
    if (!Save)
    {
        UE_LOG(LogGameLoop, Error, TEXT("HandleNeedSaveBeforeStart: USaveGameData unavailable — current day will NOT be committed."));
        return;
    }
    
    if (bCurrentDayCommittedToSave && Save->DaySnapshots.Num() > 0)
    {
        Save->DaySnapshots.Last() = _currentDaySnapshot;
        UE_LOG(LogGameLoop, Verbose, TEXT("HandleNeedSaveBeforeStart: updated existing snapshot (day %d, %d clients)."), _metrics.DayNumber, _currentDaySnapshot.DayClients.Num());
    }
    else
    {
        Save->DaySnapshots.Add(_currentDaySnapshot);
        bCurrentDayCommittedToSave = true;
        UE_LOG(LogGameLoop, Log, TEXT("HandleNeedSaveBeforeStart: committed new snapshot (day %d, %d clients, infection %.3f)."), _metrics.DayNumber, _currentDaySnapshot.DayClients.Num(), _currentDaySnapshot.VillageInfectionRate);
    }

    Save->LastDayMetrics = _metrics;
}

const TMap<EGameState, UGameLoop::StateDelegatePtr> UGameLoop::StateEventMap = InitStateEventMap();

TMap<EGameState, UGameLoop::StateDelegatePtr> UGameLoop::InitStateEventMap()
{
    TMap<EGameState, StateDelegatePtr> Map;
    Map.Add(EGameState::DayStart,      &UGameLoop::OnDayStart);
    Map.Add(EGameState::WaitForClient, &UGameLoop::OnWaitClient);
    Map.Add(EGameState::SpawnClient,   &UGameLoop::OnSpawnClient);
    Map.Add(EGameState::CompleteQuest, &UGameLoop::OnCompleteQuest);
    Map.Add(EGameState::DayEnd,        &UGameLoop::OnDayEnd);
    Map.Add(EGameState::GameEnd,       &UGameLoop::OnGameEnd);
    return Map;
}

void UGameLoop::TriggerStateEvent(EGameState State) const
{
    const StateDelegatePtr* FoundPtr = StateEventMap.Find(State);
    if (FoundPtr)
    {
        StateDelegatePtr DelegatePtr = *FoundPtr;
        (this->*DelegatePtr).Broadcast();
    }
}

void UGameLoop::TriggerDayStart()
{
    bCurrentDayCommittedToSave = false;
    SetNewState(EGameState::DayStart);
}

void UGameLoop::SetNewState(EGameState NewState)
{
    if (NewState == CurrentState)
    {
        UE_LOG(LogGameLoop, Verbose, TEXT("SetNewState: %s is already active, ignoring."), *UEnum::GetValueAsString(NewState));
        return;
    }

    const EGameState OldState = CurrentState;
    CurrentState = NewState;

    UE_LOG(LogGameLoop, Log, TEXT("SetNewState: %s -> %s"), *UEnum::GetValueAsString(OldState), *UEnum::GetValueAsString(NewState));

    OnGameStateChanged.Broadcast(OldState, NewState);
    TriggerStateEvent(CurrentState);
}

void UGameLoop::GetCurrentClient(FClient& client) const
{
    if (!_currentDaySnapshot.DayClients.IsValidIndex(_currentClientIndex))
    {
        UE_LOG(LogGameLoop, Warning, TEXT("GetCurrentClient: index %d out of range (%d clients)."), _currentClientIndex, _currentDaySnapshot.DayClients.Num());
        client = FClient{};
        return;
    }
    client = _currentDaySnapshot.DayClients[_currentClientIndex];
}

bool UGameLoop::IsCurrentClientDemon() const
{
    return _currentDaySnapshot.DayClients.IsValidIndex(_currentClientIndex) && _currentDaySnapshot.DayClients[_currentClientIndex].IsDemon;
}

void UGameLoop::IncrementCurrentClient()
{
    if (CurrentState != EGameState::CompleteQuest)
    {
        UE_LOG(LogGameLoop, Warning, TEXT("IncrementCurrentClient: called in state %s (expected CompleteQuest)."), *UEnum::GetValueAsString(CurrentState));
        return;
    }
    
    if (GetWorld()->GetTimerManager().IsTimerActive(ClientSpawnTimerHandle))
    {
        UE_LOG(LogGameLoop, Verbose, TEXT("IncrementCurrentClient: spawn timer already active, ignoring."));
        return;
    }
    
    const int32 TotalClients = _currentDaySnapshot.DayClients.Num();
    if (_currentClientIndex < TotalClients - 1)
    {
        SetNewState(EGameState::WaitForClient);

        float SpawnDelay = FMath::RandRange(GameSettings->WaitClientTimeRange.X, GameSettings->WaitClientTimeRange.Y);
    
        UE_LOG(LogGameLoop, Log, TEXT("IncrementCurrentClient: next client in %.2fs (index %d -> %d, total %d)."), SpawnDelay, _currentClientIndex, _currentClientIndex + 1, TotalClients);

        GetWorld()->GetTimerManager().SetTimer(ClientSpawnTimerHandle, [this]()
            {
                _currentClientIndex++;

            if (_currentDaySnapshot.DayClients.IsValidIndex(_currentClientIndex))
            {
                UGuestLibrary::LogClientArrival(_currentClientIndex, _currentDaySnapshot.DayClients[_currentClientIndex]);
            }

                SetNewState(EGameState::SpawnClient);
            },
            SpawnDelay, false);
    }
    else
    {
        UE_LOG(LogGameLoop, Log, TEXT("IncrementCurrentClient: last client served, ending day %d."), _metrics.DayNumber);
        SetNewState(EGameState::DayEnd);
    }
}

void UGameLoop::UpdateInfectionRate(float DeltaInfectionRate, bool IsGood)
{
    _currentDaySnapshot.VillageInfectionRate += DeltaInfectionRate;
    if (IsGood)
    {
        _metrics.HealingFactor += GameSettings->DeltaHealingFactor;
    }
    else {
        _metrics.KillingFactor += GameSettings->DeltaKillingFactor;
    }
    
    UE_LOG(LogGameLoop, Verbose, TEXT("UpdateInfectionRate: d=%.3f good=%s -> infection=%.3f healing=%.3f killing=%.3f"), DeltaInfectionRate, IsGood ? TEXT("true") : TEXT("false"), _currentDaySnapshot.VillageInfectionRate, _metrics.HealingFactor, _metrics.KillingFactor);
}

void UGameLoop::InitializeFromSave()
{
    USaveGameData* Save = GetSaveData();
    if (!Save)
    {
        UE_LOG(LogGameLoop, Error, TEXT("InitializeFromSave: USaveGameData unavailable — using defaults."));
        _currentDaySnapshot = FDaySnapshot{};
        _metrics = GetDefaultGameMetrics();
        return;
    }

    if (Save->DaySnapshots.IsEmpty())
    {
        _currentDaySnapshot = FDaySnapshot{};
        _metrics = GetDefaultGameMetrics();
        UE_LOG(LogGameLoop, Log, TEXT("InitializeFromSave: no prior days — new game, day %d."), _metrics.DayNumber);
    }
    else
    {
        _currentDaySnapshot.VillageInfectionRate = Save->DaySnapshots.Last().VillageInfectionRate;
        _metrics = Save->LastDayMetrics;
        _metrics.DayNumber++;

        UE_LOG(LogGameLoop, Log, TEXT("InitializeFromSave: loaded %d prior day(s); resuming day %d, infection %.3f."), Save->DaySnapshots.Num(), _metrics.DayNumber, _currentDaySnapshot.VillageInfectionRate);
    }
}

const FGameMetrics UGameLoop::GetPreviousDayMetrics() const
{
    const USaveGameData* Save = GetSaveData();
    return Save ? Save->LastDayMetrics : FGameMetrics{};
}

const TArray<FName> UGameLoop::GetPreviousDaySymptoms() const
{
    const USaveGameData* Save = GetSaveData();
    return (Save && Save->DaySnapshots.Num() > 0) ? Save->DaySnapshots.Last().DaySymptoms : TArray<FName>();
}

FGameMetrics UGameLoop::GetDefaultGameMetrics() const
{
    FGameMetrics metrics = FGameMetrics();

    metrics.DayNumber = 1;
    metrics.HealingFactor = GameSettings->StartHealingFactor;
    metrics.KillingFactor = GameSettings->StartKillingFactor;
    metrics.HasDemonPrevious = false;
    metrics.MaxClientSymptomCount = 0;

    return metrics;
}