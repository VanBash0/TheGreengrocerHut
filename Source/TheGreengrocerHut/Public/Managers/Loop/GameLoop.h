#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Managers/Save/Slots/SaveGameData.h"
#include "GameLoop.generated.h"

class USaveSubSystem;
class UGameSettings;

UENUM(BlueprintType)
enum class EGameState : uint8
{
    None          UMETA(DisplayName = "None"),
    DayStart      UMETA(DisplayName = "Day Start"),
    WaitForClient UMETA(DisplayName = "Wait For Client"),
    SpawnClient   UMETA(DisplayName = "Spawn Client"),
    CompleteQuest UMETA(DisplayName = "Complete Quest"),
    DayEnd        UMETA(DisplayName = "Day End"),
    GameEnd       UMETA(DisplayName = "Game End")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FGameStateChangedWithArgs, EGameState, OldState, EGameState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FGameStateChanged);

DECLARE_LOG_CATEGORY_EXTERN(LogGameLoop, Log, All);

UCLASS(BlueprintType, Blueprintable)
class THEGREENGROCERHUT_API UGameLoop : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

public:
    UFUNCTION(BlueprintPure, Category = "Getter")
    const UGameSettings* GetGameSettings() const { return GameSettings.Get(); }
    
public:
    UFUNCTION(BlueprintCallable, Category = "GameLoop")
    void SetNewState(EGameState NewState);

    UPROPERTY(BlueprintReadOnly)
    EGameState CurrentState = EGameState::None;

    UPROPERTY(BlueprintAssignable) FGameStateChangedWithArgs OnGameStateChanged;

    UPROPERTY(BlueprintAssignable) FGameStateChanged OnDayStart;
    UPROPERTY(BlueprintAssignable) FGameStateChanged OnWaitClient;
    UPROPERTY(BlueprintAssignable) FGameStateChanged OnSpawnClient;
    UPROPERTY(BlueprintAssignable) FGameStateChanged OnCompleteQuest;
    UPROPERTY(BlueprintAssignable) FGameStateChanged OnDayEnd;
    UPROPERTY(BlueprintAssignable) FGameStateChanged OnGameEnd;

public:
    UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Client")
    void GetCurrentClient(FClient& client) const;
    
    UFUNCTION(BlueprintPure, Category = "Client")
    bool IsCurrentClientDemon() const;
    
    UFUNCTION(BlueprintCallable, Category = "Client")
    void IncrementCurrentClient();

    UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Client")
    bool IsFirstClient() const { return _currentClientIndex == 0; }

public:
    UFUNCTION(BlueprintCallable, BlueprintPure)
    void GetDaySnapshot(FDaySnapshot& OutSnapshot) const { OutSnapshot = _currentDaySnapshot; }

    UFUNCTION(BlueprintCallable, BlueprintPure)
    void GetGameMetrics(FGameMetrics& OutMetrics) const { OutMetrics = _metrics; }

    UFUNCTION(BlueprintCallable, Category = "Save")
    const FGameMetrics GetPreviousDayMetrics() const;

    UFUNCTION(BlueprintCallable, Category = "Save")
    const TArray<FName> GetPreviousDaySymptoms() const;

public:
    UFUNCTION(BlueprintCallable, Category = "Update Stats")
    void UpdateInfectionRate(float DeltaInfectionRate, bool IsGood);

private:
    UFUNCTION()
    void HandleNeedSaveBeforeStart();
    
private:
    using StateDelegatePtr = FGameStateChanged UGameLoop::*;
    static const TMap<EGameState, StateDelegatePtr> StateEventMap;
    static TMap<EGameState, StateDelegatePtr> InitStateEventMap();

    void TriggerStateEvent(EGameState State) const;
    void TriggerDayStart();
    
    void InitializeFromSave();
    FGameMetrics GetDefaultGameMetrics() const;

private:
    UPROPERTY()
    TObjectPtr<UGameSettings> GameSettings;
    
    FDaySnapshot _currentDaySnapshot;
    FGameMetrics _metrics;
    int _currentClientIndex = 0;
    
    bool bCurrentDayCommittedToSave = false;
    bool bGameLoopActive = false;
    
private:
    USaveGameData* GetSaveData() const;
    USaveSubSystem* GetSaveSubsystem() const;
    void SubscribeToSaveEvents(bool bSubscribe);

private:
    FTimerHandle ClientSpawnTimerHandle;
};