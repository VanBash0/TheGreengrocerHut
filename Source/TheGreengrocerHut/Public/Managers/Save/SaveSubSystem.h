#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SaveSubSystem.generated.h"

class USaveGame;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnNeedSaveBeforStart);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSavesLoaded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSavesSaved);

DECLARE_LOG_CATEGORY_EXTERN(LogSaveSubSystem, Log, All);

UENUM()
enum class ESlotState : uint8 { Unloaded, Loading, Loaded };

UCLASS(Blueprintable)
class THEGREENGROCERHUT_API USaveSubSystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
public:
	template<typename TSaveType>
	TSaveType* GetSave()
	{
		static_assert(TIsDerivedFrom<TSaveType, USaveGame>::Value, "TSaveType must derive from USaveGame");

		UClass* SaveClass = TSaveType::StaticClass();
		EnsureLoadedSync(SaveClass);
		return Cast<TSaveType>(LoadedSaves.FindRef(SaveClass));
	}
	
	UFUNCTION(BlueprintPure, Category = "Save", meta = (DeterminesOutputType = "SaveClass", DisplayName = "Get Save By Class"))
    USaveGame* GetSaveByClass(TSubclassOf<USaveGame> SaveClass) const;
	
	UFUNCTION(BlueprintPure, Category = "Save")
	bool IsSlotLoaded(TSubclassOf<USaveGame> SaveClass) const;
	
public:
	void ForceLoadAllSync();
	
	UFUNCTION(BlueprintCallable, Category = "Save")
	void SaveAll(bool bAsync = true);
	
	void LoadAll(bool bAsync = true);
	void ResetAll(bool bAsync = true);

public:
	UPROPERTY(BlueprintAssignable, Category = "Save")
	FOnNeedSaveBeforStart OnNeedSave;
	
	UPROPERTY(BlueprintAssignable, Category = "Save")
	FOnSavesLoaded OnSavesLoaded;
	
	UPROPERTY(BlueprintAssignable, Category = "Save")
	FOnSavesSaved  OnSavesSaved;
	
private:
	void HandleAsyncLoadCompleted(const FString& SlotName, int32 UserIndex, USaveGame* Loaded);
	
	void HandleAsyncSaveCompleted(const FString& SlotName, int32 UserIndex, bool bSuccess);
	
private:
	void RegisterSaveTypes();
	void EnsureLoadedSync(UClass* SaveClass);
	USaveGame* LoadSaveSync(UClass* SaveClass);
	void NotifyIfAllLoaded();
	
private:
	UPROPERTY()
	TMap<TObjectPtr<UClass>, FString> SlotNamesByClass;

	UPROPERTY()
	TMap<TObjectPtr<UClass>, TObjectPtr<USaveGame>> LoadedSaves;
	
	UPROPERTY()
	TMap<TObjectPtr<UClass>, ESlotState> SlotStates;

	int32 PendingSaves = 0;
	bool  bAllLoadedNotified = false;

	static constexpr int32 USER_INDEX = 0;
};
