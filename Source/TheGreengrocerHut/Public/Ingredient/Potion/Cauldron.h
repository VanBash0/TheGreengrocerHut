#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interfaces/Interactable.h"
#include "IngredientStructures.h"
#include "Common/Viewer/ViewerSlotActor.h"
#include "Ingredient/Potion/CauldronViewer.h"
#include "Cauldron.generated.h"

class AIngredientActor;
class UInteractableComponent;
class UAudioComponent;
class UBoxComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnIngredientAdded, FName, IngredientName);

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API ACauldron : public AActor, public IInteractable, public IViewerSlotActor
{
	GENERATED_BODY()

public:
	ACauldron();
	virtual void Tick(float DeltaTime) override;
	
protected:
	virtual void BeginPlay() override;
	
public:
	UFUNCTION(BlueprintNativeEvent, Category = "Action")
	void OnIngredientAdded(AIngredientActor* Ingredient);
	void OnIngredientAdded_Implementation(AIngredientActor* Ingredient);
	
	UFUNCTION(BlueprintNativeEvent, Category = "Action")
	void OnBoilingOn();
	void OnBoilingOn_Implementation() { bBoiling = true; }
	
public:
	virtual bool CanInteract_Implementation(const FInteractContext& Context) const override;
	virtual void Interact_Implementation(const FInteractContext& Context) override;
	virtual FText GetPrompt_Implementation(const FInteractContext& Context) const override;

public:
	virtual AActor* GetActor_Implementation() override { return this; }
	virtual const UBoxComponent* ViewZone_Implementation() const override { return ViewAreaCollision; }
	virtual void SetViewer_Implementation(AActorViewer* Viewer) override {  OwnerViewer = Cast<ACauldronViewer>(Viewer); }
	virtual void OnViewerEnter_Implementation() override { /*OnEnter();*/ }
	virtual void OnViewerExit_Implementation() override { /*OnExit();*/ }
	
private:
	void ResetCauldron();
	void UpdateAfterReceiveIngredient();
	
private:
	void TakeIngredient(AIngredientActor* Ingredient);
	bool IsPotionBase(const AIngredientActor* const Ingredient) const;
	bool IsPotionBase(const FIngredient& Ingredient) const;
	
	void TakingTick(float DeltaTime);
	void WaterTick(float DeltaTime);
	
private:
	void AddFloating();
	void FloatingTick(float DeltaTime);
	
public:
	UPROPERTY(BlueprintAssignable, Category = "Event") FOnIngredientAdded OnAdded;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<USceneComponent> Root;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UStaticMeshComponent> CauldronMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UStaticMeshComponent> LadleMesh;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<USceneComponent> DropPoint;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<class UNiagaraComponent> FloatingComp;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Component")
	TObjectPtr<UBoxComponent> ViewAreaCollision;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UAudioComponent> WorkSound;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UInteractableComponent> Interactable;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Ingredient") float HoverHeight = 80.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Ingredient") float FlyTime = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Ingredient") float HoverTime = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Ingredient") float DiveTime = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Ingredient") float Overshoot = 2.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Take|Ingredient") TObjectPtr<USoundBase> TakeIngredientSound;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Water") float FullnessSpeed = 5.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Water") FRuntimeFloatCurve FullnessCurve;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Water") float MaxEmissive = 1.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Take|Water") TObjectPtr<USoundBase> TakePotionBaseSound;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Settings|Float") float WaterRadius = 20.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Settings|Float") float IdleBob = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Settings|Float") float BoilBob = 7.0f;
protected:
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "ConverterViewer")
	TObjectPtr<ACauldronViewer> OwnerViewer;
	
protected:
	bool bAddWater = false; 
	int32 TargetMixingCount = 0;
	int32 CurrentMixingCount = 0;
	TArray<FIngredient> Ingredients;
	
private:
	bool bTakingAnimation = false;
	float TakingProgress = 0.0f;
	
	TWeakObjectPtr<AIngredientActor> TakingIngredient;
	FVector TakeStart;
	
private:
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WaterMID;
	
	FLinearColor FirstColorDefault;
	FLinearColor SecondColorDefault;
	
	bool bWaterAnimation = false;
	float WaterProgress = 0.0f;
	
private:
	bool bBoiling = false;
	float Boil = 0.0f;
	float BobPhase = 0.0f;
};
