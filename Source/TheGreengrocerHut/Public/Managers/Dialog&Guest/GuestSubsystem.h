#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Engine/StreamableManager.h"
#include "Dialog/GuestDialogStructs.h"
#include "GuestSubsystem.generated.h"

class UPaperSprite;
class USaveGuestData;
class USaveSubSystem;
class UGameSettings;
struct FClient;

USTRUCT(BlueprintType)
struct FGuestInfo
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly)
	FName Id;

	UPROPERTY(BlueprintReadOnly)
	FText Name;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UPaperSprite> IdleSprite;

	UPROPERTY(BlueprintReadOnly)
	FGuestMetrics Metrics;

	UPROPERTY(BlueprintReadOnly)
	TArray<FText> DescriptionParts;

	UPROPERTY(BlueprintReadOnly)
	TArray<FText> NotesParts;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGuestDataChanged, FName, GuestId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnReputationChanged, EGuestFraction, Fraction, int32, Delta, int32, NewValue);

DECLARE_LOG_CATEGORY_EXTERN(LogGuestSubsystem, Log, All);

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API UGuestSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	void EnsureLoaded();
	void Trim(const TArray<FClient>& DayClients);

	TSharedPtr<FStreamableHandle> LoadDialogue(const UGuestData* Guest, UObject* Owner, TFunction<void(UDlgDialogue*)> OnLoaded);
	TSharedPtr<FStreamableHandle> LoadEmotions(const UGuestData* Guest, UObject* Owner, TFunction<void()> OnLoaded);

	const TArray<TObjectPtr<UGuestData>>& GetAllGuests() const { return Guests; }

	const UGuestData* FindGuest(FName Id) const;

public:
	UFUNCTION(BlueprintPure, Category = "Guest")
	int32 GetTotalGuests() const { return GuestIds.Num(); }

	UFUNCTION(BlueprintCallable, Category = "Guest")
	bool GetGuestByIndex(int32 Index, FGuestInfo& OutInfo);
	
	UFUNCTION(BlueprintPure, Category = "Guest")
	FName GetGuestIdByIndex(int32 Index) const;

public:
	UFUNCTION(BlueprintCallable, Category = "Dialog")
	FGuestOutcomeResult UpdateGuestOutcome(const UGuestData* Guest, EGuestOutcome Outcome, const TArray<FGuestReputationModifier>& Modifiers, bool bIsDemon);
	
	UFUNCTION(BlueprintPure, Category = "Dialog")
	bool TryGetGuestMetrics(FName Key, FGuestMetrics& Out) const;

	UFUNCTION(BlueprintPure, Category = "Dialog")
	FGuestMetrics GetGuestMetrics(const UGuestData* Data) const;

	UFUNCTION(BlueprintCallable, Category = "Dialog")
	void SetGuestMetrics(const UGuestData* Data, const FGuestMetrics& Metrics);

	UFUNCTION(BlueprintCallable, Category = "Dialog")
	void RegisterGuestVisit(const UGuestData* Guest);

	UFUNCTION(BlueprintCallable, Category = "Dialog")
	void UnlockDescription(const UGuestData* Guest, int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Dialog")
	void UnlockNote(const UGuestData* Guest, int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Dialog")
	void MarkGuestSeen(const UGuestData* Guest);

	UFUNCTION(BlueprintCallable, Category = "Dialog")
	void MarkNameKnown(const UGuestData* Guest);

	UFUNCTION(BlueprintPure, Category = "Reputation")
	int32 GetReputation(EGuestFraction Fraction) const;

public:
	UPROPERTY(BlueprintAssignable, Category = "Guest")
	FOnGuestDataChanged OnGuestDataChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "Reputation")
	FOnReputationChanged OnReputationChanged;

	void NotifyDataChanged(FName GuestId) const { OnGuestDataChanged.Broadcast(GuestId); }

private:
	UFUNCTION()
	void HandleNeedSaveBeforeStart();
	
	TArray<FName> GetSeenIds(const USaveGuestData* Save) const;

	USaveGuestData* GetSave() const;
	USaveSubSystem* GetSaveSubsystem() const;
	UGameSettings* GetGameSettings() const;

	void LoadIdleSprites(const TArray<const UGuestData*>& ForGuests);
	static TSoftObjectPtr<UPaperSprite> FindIdleSprite(const UGuestData* Guest);

private:
	UPROPERTY()
	TArray<TObjectPtr<UGuestData>> Guests;

	TMap<FName, TWeakObjectPtr<UGuestData>> GuestsById;
	TArray<FName> GuestIds;

	UPROPERTY()
	TMap<FName, TObjectPtr<UPaperSprite>> IdleSprites;

	TArray<TSharedPtr<FStreamableHandle>> SpriteHandles;
	
	UPROPERTY()
	TObjectPtr<UGameSettings> CachedGameSettings;
};
