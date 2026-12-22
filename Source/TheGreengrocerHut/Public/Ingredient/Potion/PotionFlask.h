#pragma once

#include "CoreMinimal.h"
#include "IngredientStructures.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StreamableManager.h"
#include "PotionFlask.generated.h"

class UGrabbableComponent;
class UMaterialInstanceDynamic;

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API APotionFlask : public AStaticMeshActor
{
	GENERATED_BODY()
	
public:
	APotionFlask();
	virtual void OnConstruction(const FTransform& Transform) override;
	
	UFUNCTION(BlueprintCallable)
	void Initialize(const TArray<FIngredient>& Ingredients);
	
	UFUNCTION(BlueprintCallable)
	const TArray<FIngredient>& GetIngredients() const { return CurrentIngredients; }
	
protected:
	virtual void BeginPlay() override;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UGrabbableComponent> Grabbable;
	
public:
	UPROPERTY(EditDefaultsOnly, Category = "Settings")
	TArray<TSoftObjectPtr<UStaticMesh>> PotionMeshes;
	
	UPROPERTY(EditDefaultsOnly, Category = "Settings")
	int32 WaterSlotIndex = 0;
	
	UPROPERTY(EditDefaultsOnly, Category = "Settings")
	int32 SecretSlotIndex = 2;
	
	UPROPERTY(EditDefaultsOnly, Category = "Settings")
	FFloatRange FullnessRange = FFloatRange(0.6f, -0.3f);
	
	UPROPERTY(EditDefaultsOnly, Category = "Settings")
	int32 MaxIngredientForFullness = 6;
	
protected:
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> WaterMID;
	
	UPROPERTY(Transient) TArray<FIngredient> CurrentIngredients;

private:
	void SetRandomPotionMesh();
	void OnPotionMeshLoaded(TSoftObjectPtr<UStaticMesh> SoftMesh);
	void ApplyVisuals();

	TSharedPtr<FStreamableHandle> PotionMeshLoadHandle;

	FLinearColor FirstColor = FLinearColor::White;
	FLinearColor SecondColor = FLinearColor::White;
	float Fullness = 0.f;
	float ValidFraction = 0.f;
};
