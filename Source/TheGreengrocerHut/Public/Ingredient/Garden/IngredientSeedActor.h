#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "IngredientSeedActor.generated.h"

class UGrabbableComponent;
struct FIngredientSeed;

UCLASS(BlueprintType)
class AIngredientSeedActor : public AStaticMeshActor
{
	GENERATED_BODY()
	
public:
	AIngredientSeedActor();
	
	virtual void OnConstruction(const FTransform& Transform) override;
	
	virtual void BeginPlay() override;
	
public:
	UFUNCTION(BlueprintCallable, Category = "Main")
	bool InitializeByRowName(FName RowName);
	
	void Initialize(const FIngredientSeed& Data);
	
	const FIngredientSeed* GetIngredientData() const { return CurrentData; }
	
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Component", meta = (HideInDetailPanel))
	TObjectPtr<UStaticMeshComponent> MeshComp;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Component")
	TObjectPtr<UGrabbableComponent> GrabbableComponent;
	
private:
#if WITH_EDITOR
	UFUNCTION()
	TArray<FName> GetEditorRowDataNames() const;
#endif
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings", meta = (ExposeOnSpawn = true, GetOptions = "GetEditorRowDataNames"))
	FName SeedRowName;
	
private:
	const FIngredientSeed* CurrentData = nullptr;
};
