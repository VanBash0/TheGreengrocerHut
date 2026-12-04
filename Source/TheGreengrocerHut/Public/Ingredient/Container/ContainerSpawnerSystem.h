#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ContainerSpawnerSystem.generated.h"

class ABaseContainerActor;
class USaveGameData;
class USaveSubSystem;
class AContainerSpawnerPoint;
struct FContainerSaveData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnContainerSpawned);

UCLASS(BlueprintType, Blueprintable)
class THEGREENGROCERHUT_API UContainerSpawnerSystem : public UWorldSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	
public:
	UFUNCTION(BlueprintCallable, Category = "Getters")
	void GetLevelContainers(TArray<ABaseContainerActor*>& OutContainers) const;
	
private:
	void CollectSpawnPoints();
	
	void RestoreContainers(const TArray<FContainerSaveData>& SavedData);
	void SpawnNewContainers(const TArray<FName>& NewSymptoms);
	
	AContainerSpawnerPoint* GetSpawnPointByType(TSubclassOf<ABaseContainerActor> Type, const FName& DataRowName);
	
private:
	USaveSubSystem* GetSaveSubSystem() const;
	
	UFUNCTION()
	void HandleNeedSave();
	
public:
	UPROPERTY(BlueprintAssignable, Category = "Event")
	FOnContainerSpawned OnContainerSpawned;
	
private:
	UPROPERTY()
	TArray<TObjectPtr<AContainerSpawnerPoint>> Points;
	
	UPROPERTY()
	TMap<FGuid, TObjectPtr<AContainerSpawnerPoint>> PointsByGuid;
	
	UPROPERTY()
	TArray<TObjectPtr<ABaseContainerActor>> Containers;
};
