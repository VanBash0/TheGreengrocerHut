#pragma once

#include "CoreMinimal.h"
#include "Misc/Guid.h"
#include "ContainerSpawnerPoint.generated.h"

class USceneComponent;
class UBoxComponent;
class UArrowComponent;
class UIngredientContainer;
class ABaseContainerActor;
struct FContainerSaveData;

UCLASS(BlueprintType, Blueprintable)
class AContainerSpawnerPoint : public AActor
{
	GENERATED_BODY()
	
public:
	AContainerSpawnerPoint();
	
	virtual void OnConstruction(const FTransform& Transform) override;
	
#if WITH_EDITOR
	virtual void PostEditImport() override;
#endif
	
public:
	ABaseContainerActor* SpawnContainerBySavedData(const FContainerSaveData& SaveData);
	ABaseContainerActor* SpawnContainerToNewContent(const FName& ContentDataName, int32 WorldSeed);

	ABaseContainerActor* GetHeldContainer() const { return bUsed ? CurrentContainer : nullptr; }
	
	bool CanHandleData(const TSubclassOf<ABaseContainerActor>& ActorType, const FName& DataRowName) const;
	
	bool IsEmpty() const { return !bUsed; }
	const FGuid& GetGuid() const { return Id; }
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Component")
	TObjectPtr<USceneComponent> Root;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Component")
	TObjectPtr<UBoxComponent> BoxComp;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Component")
	TObjectPtr<UArrowComponent> ArrowComp;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	TSubclassOf<ABaseContainerActor> SpawnedActorType;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	bool bHasSpecialContainerType = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	TSoftObjectPtr<UIngredientContainer> SpawnedContainerType;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	bool bOverrideInfinityField = false;
	
private:
	UPROPERTY()
	TObjectPtr<ABaseContainerActor> CurrentContainer;
	
private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Settings", meta = (AllowPrivateAccess = "true"))
	FGuid Id;
	
	bool bUsed = false;
};
