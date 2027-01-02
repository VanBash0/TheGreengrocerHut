#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interfaces/Interactable.h"
#include "Common/AttachTween.h"
#include "Common/Viewer/ActorViewer.h"
#include "Common/Viewer/ViewerSlotActor.h"
#include "Ingredient/Converter/ConverterViewer.h"
#include "ConverterBase.generated.h"

class UInteractableComponent;
class AIngredientActor;
class UConverterBaseData;
class AConverterViewer;
class UBoxComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEnter);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnConverterProgress, float, Progress);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnConverterFinished, FName, ResultRowName);

UENUM()
enum class EConverterState : uint8
{
	Inactive,
	Entering,
	Ready,
	Process,
	Finished
};

UCLASS(Abstract)
class THEGREENGROCERHUT_API AConverterBase : public AActor, public IInteractable, public IViewerSlotActor
{
	GENERATED_BODY()

public:
	AConverterBase();
	
	virtual void Tick(float DeltaTime) override;
	
protected:
	void BeginProcess() { if (CurrentState == EConverterState::Ready) { CurrentState = EConverterState::Process; } }
	virtual bool NeedTick() const { return false; }
	
public:
	UFUNCTION(BlueprintPure)
	virtual const UConverterBaseData* GetConverterData() const PURE_VIRTUAL(AConverterBase::GetConverterData, return nullptr;);
	
	UFUNCTION(BlueprintPure)
	FName GetHeldIngredientName() const;
	
	virtual float GetParallaxScale() const { return 1.f; }
	
	const AIngredientActor* GetHeldIngredient() const { return HeldIngredient.Get(); }
	EConverterState GetState() const { return CurrentState; }
	bool HasIngredient() const { return HeldIngredient.IsValid(); }
	float GetProgress() const;
	bool CanAccept(const AIngredientActor* Ingredient) const;
	bool IsFocusedInViewer() const;
	bool CanExitToAnotherConverter() const;
	
public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Base")
	void OnEnterConverter();
	virtual void OnEnterConverter_Implementation();
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Base")
	void OnExitConverter();
	virtual void OnExitConverter_Implementation();
	
	void EnterByIngredient(AIngredientActor* Ingredient);
	AIngredientActor* TakeIngredient();
	void ExitFromConverter();

protected:
	UFUNCTION(BlueprintCallable, Category = "Viewer")
	void InvokeViewerOnEnter();

	UFUNCTION(BlueprintCallable, Category = "Viewer")
	void InvokeViewerOnExit();
	
	UFUNCTION(BlueprintCallable, Category = "Viewer")
	void EnterInAnotherConverter(AIngredientActor* Ingredient);
	
public:
	virtual bool CanInteract_Implementation(const FInteractContext& Context) const override;
	virtual void Interact_Implementation(const FInteractContext& Context) override;
	virtual FText GetPrompt_Implementation(const FInteractContext& Context) const override;

public:
	virtual AActor* GetActor_Implementation() override { return this; }
	virtual const UBoxComponent* ViewZone_Implementation() const override { return ViewAreaCollision; }
	virtual void SetViewer_Implementation(AActorViewer* Viewer) override {  OwnerViewer = Cast<AConverterViewer>(Viewer); }
	virtual void OnViewerEnter_Implementation() override { OnEnterConverter(); }
	virtual void OnViewerExit_Implementation() override { OnExitConverter(); }
	
protected:
	UFUNCTION(BlueprintNativeEvent, Category = "Base")
	void OnIngredientAttached();
	virtual void OnIngredientAttached_Implementation() {}
	
	virtual void ConvertIngredient(AIngredientActor* Old, FName ResultRowName);

	void RegisterAction(int32 Amount = 1);
	void RegisterMiss();
	virtual void FinishRecipe();
	
private:
	void AttachIngredient();
	void ResetStation();
	
public:
	UPROPERTY(BlueprintAssignable) FOnEnter OnEnter;
	UPROPERTY(BlueprintAssignable) FOnConverterProgress OnProgress;
	UPROPERTY(BlueprintAssignable) FOnConverterFinished OnFinished;
	
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Component")
	TObjectPtr<USceneComponent> IngredientRoot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Component")
	TObjectPtr<UBoxComponent> ViewAreaCollision;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Component")
	TObjectPtr<UInteractableComponent> Interaction;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "ConverterViewer")
	TObjectPtr<AConverterViewer> OwnerViewer;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attach", meta = (ClampMin = "0.0"))
	float AttachDuration = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attach")
	float AttachArcHeight = 12.0f;
	
protected:
	EConverterState CurrentState = EConverterState::Inactive;

	TWeakObjectPtr<AIngredientActor> HeldIngredient;

	FName ResultRow = NAME_None;
	int32 RequiredActions = 0;
	int32 CurrentActions = 0;

private:
	FAttachTween AttachTween;
};