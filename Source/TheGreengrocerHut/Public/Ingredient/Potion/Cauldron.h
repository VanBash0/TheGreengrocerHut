#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interfaces/Interactable.h"
#include "IngredientStructures.h"
#include "Cauldron.generated.h"

class UInteractableComponent;
class UAudioComponent;

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API ACauldron : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	ACauldron();
	virtual void Tick(float DeltaTime) override;
	
protected:
	virtual void BeginPlay() override;
	
public:
	virtual bool CanInteract_Implementation(const FInteractContext& Context) const override;
	virtual void Interact_Implementation(const FInteractContext& Context) override;
	virtual FText GetPrompt_Implementation(const FInteractContext& Context) const override;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UStaticMeshComponent> CauldronMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UStaticMeshComponent> LadleMesh;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UAudioComponent> WorkSound;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UInteractableComponent> Interactable;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Visual")
	TObjectPtr<USoundBase> TakeIngredientSound;
	
protected:
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WaterMID;
	
};
