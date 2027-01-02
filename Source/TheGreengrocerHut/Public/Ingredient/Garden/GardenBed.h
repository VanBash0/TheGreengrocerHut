#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interfaces/Interactable.h"
#include "Managers/Save/Slots/SaveGardenData.h"
#include "Ingredient/Garden/GardenStructures.h"
#include "GardenBed.generated.h"

class AFertilizerPlant;
class AIngredientActor;
class AIngredientSeedActor;
class UInteractableComponent;

UCLASS(Blueprintable)
class THEGREENGROCERHUT_API AGardenBed : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AGardenBed();
	
	virtual void OnConstruction(const FTransform& Transform) override;
	
#if WITH_EDITOR
	virtual void PostEditImport() override;
#endif
	
public:
	void InitializeBySavedData(const FGardenSaveData& Save);
	void PlantSeed(AIngredientSeedActor* Seed);
	void GrowPlant();
	void MakeGrowStep();
	void SetEmpty();
	
public:
	UFUNCTION(BlueprintNativeEvent, Category = "Visual")
	void UpdateVisual();
	void UpdateVisual_Implementation();
	
public:
	const FGuid& GetGuid() const { return Id; }
	FGardenSaveData ExtractSaveData() const { return CurrentState; }

	UFUNCTION(BlueprintPure) void GetSeedData(FIngredientSeed& Seed) { Seed = CurrentSeedData == nullptr ? FIngredientSeed() : *CurrentSeedData;}
	UFUNCTION(BlueprintPure) const FGardenSaveData& GetCurrentState() const { return CurrentState; }
	FGardenSaveData& GetCurrentState() { return CurrentState; }
	
public:
	UFUNCTION(BlueprintPure) bool IsEmpty() const;
	UFUNCTION(BlueprintPure) bool IsGrown() const;
	UFUNCTION(BlueprintPure) bool IsRotted() const;

public:
	virtual bool CanInteract_Implementation(const FInteractContext& Context) const override;
	virtual void Interact_Implementation(const FInteractContext& Context) override;
	virtual FText GetPrompt_Implementation(const FInteractContext& Context) const override;
	
public: 
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component") TObjectPtr<USceneComponent> Root;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component") TObjectPtr<UStaticMeshComponent> Bed;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component") TObjectPtr<UStaticMeshComponent> Plant;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component") TObjectPtr<UInteractableComponent> Interactable;

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Settings|Take") TSubclassOf<AIngredientActor> IngredientClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Settings|Take") TSubclassOf<AFertilizerPlant> FertilizerClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Settings|Take", meta = (MakeEditWidget = true)) FTransform IngredientSpawnPoint;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Settings|Take") float SpawnOffsetZ = 30.0f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Settings|Take") float SpawnConeAngle = 45.0f;
	
private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Settings", meta = (AllowPrivateAccess = "true"))
	FGuid Id;
	
	FGardenSaveData CurrentState;
	const FIngredientSeed* CurrentSeedData = nullptr;
	
private:
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> GroundMID;
};
