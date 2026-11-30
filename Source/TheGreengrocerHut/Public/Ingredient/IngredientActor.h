#pragma once

#include "CoreMinimal.h"
#include "IngredientStructures.h"
#include "Engine/StaticMeshActor.h"
#include "IngredientActor.generated.h"

class UGrabbableComponent;
struct FIngredient;

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API AIngredientActor : public AStaticMeshActor
{
	GENERATED_BODY()
	
public:
	AIngredientActor();
	
	virtual void OnConstruction(const FTransform& Transform) override;
	
	virtual void BeginPlay() override;
	
public:
	UFUNCTION(BlueprintCallable, Category = "Main")
	bool InitializeByRowName(FName RowName);
	
	void Initialize(const FIngredient& Data);
	
	const FIngredient* GetIngredientData() const { return CurrentData; }
	
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Component", meta = (HideInDetailPanel))
	TObjectPtr<UStaticMeshComponent> MeshComp;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Component")
	TObjectPtr<UGrabbableComponent> GrabbableComponent;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings", meta = (ExposeOnSpawn = true))
	FIngredientRowNameRef IngredientNameRef;
	
private:
	const FIngredient* CurrentData = nullptr;
};
