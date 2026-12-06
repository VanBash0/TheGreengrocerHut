#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interfaces/Interactable.h"
#include "ConverterBase.generated.h"

struct FConverterRecipe;

class AIngredientActor;
class UConverterBaseData;
class UInteractableComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnConverterProgress, float, Progress);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnConverterFinished, FName, ResultRowName);

UCLASS(Abstract)
class THEGREENGROCERHUT_API AConverterBase : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AConverterBase();
	
	virtual UConverterBaseData* GetData() const PURE_VIRTUAL(AConverterBase::GetData, return nullptr;);

	UFUNCTION(BlueprintPure, Category = "Converter")
	virtual bool CanAccept(FName IngredientRowName) const;

	UFUNCTION(BlueprintCallable, Category = "Converter")
	virtual bool InsertIngredient(AIngredientActor* Ingredient, FName IngredientRowName);
	
public:
	void Activate();
	void Deactivate();
	
public:
	virtual bool CanInteract_Implementation(const FInteractContext& Context) const override;
	virtual void Interact_Implementation(const FInteractContext& Context) override;
	virtual FText GetPrompt_Implementation(const FInteractContext& Context) const override;

public:
	UFUNCTION(BlueprintPure, Category = "Converter")
	bool IsActive() const { return bActive; }
	
	UFUNCTION(BlueprintPure, Category = "Converter")
	bool HasIngredient() const { return IngredientActor != nullptr; }
	
	UFUNCTION(BlueprintPure, Category = "Converter")
	float GetProgress() const { return Progress; }

public:
	UPROPERTY(BlueprintAssignable)
	FOnConverterProgress OnProgress;
	
	UPROPERTY(BlueprintAssignable)
	FOnConverterFinished OnFinished;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UInteractableComponent> InteractableComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<USceneComponent> IngredientSlot;

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Runtime")
	TObjectPtr<AIngredientActor> IngredientActor;

protected:
	void RegisterAction();
	void Finish();

	virtual void OnIngredientInserted() {}
	virtual void OnActivated() {}
	virtual void OnDeactivated() {}
	virtual void OnConverterFinished() {}

protected:
	const FConverterRecipe* CurrentReciep;

	int32 ActionsDone = 0;
	float Progress = 0.f;
	bool bActive = false;
};