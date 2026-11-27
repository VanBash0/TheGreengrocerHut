#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "InteractionTypes.h"
#include "InteractorComponent.generated.h"

class AActor;
class UInteractableComponent;
class UGrabbableComponent;
class UPhysicsHandleComponent;
class UCameraComponent;
class UPrimitiveComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFocusChangedInteractorSignature, UInteractableComponent*, NewFocus);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPromptChangedInteractorSignature, FText, Prompt);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHeldChangedInteractorSignature, UGrabbableComponent*, Item);

UCLASS(ClassGroup = (Interaction), meta = (BlueprintSpawnableComponent))
class THEGREENGROCERHUT_API UInteractorComponent : public USceneComponent
{
	GENERATED_BODY()
	
public:
	UInteractorComponent();
	
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	
public:
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void HandleAction(EInteractAction Action);
	
	UFUNCTION(BlueprintCallable, Category = "Hold")
	bool Grab(UGrabbableComponent* Grabbable);
	
	UFUNCTION(BlueprintCallable, Category = "Hold")
	void Drop();
	
public:
	UFUNCTION(BlueprintPure, Category = "Interaction")
	UInteractableComponent* GetFocusedComponent() const { return FocusedActorComponent.Get(); }
	
	UFUNCTION(BlueprintPure, Category = "Interaction")
	UGrabbableComponent* GetHeldComponent() const { return HeldActorComponent.Get(); }
	
private:
	void UpdateHeldActor();
	
	bool SweepHeldShape(UPrimitiveComponent* HeldComp, const FVector& Start, const FVector& End, const FQuat& Rot, FVector& OutLocation) const;

	UInteractableComponent* DoTrace();
	void SetFocus(UInteractableComponent* NewFocus);
	bool CanFocused(UInteractableComponent* NewFocus);
	FText ExtractPrompt(UInteractableComponent* NewFocus);
	
private:
	UPROPERTY()
	TObjectPtr<UPhysicsHandleComponent> PhysicsHandleComponent;
	
public:
	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnFocusChangedInteractorSignature OnFocusChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnPromptChangedInteractorSignature OnPromptChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnHeldChangedInteractorSignature OnHeldChanged;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trace")
	float TraceDistance = 300.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trace")
	float TraceRadius = 5.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trace")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECollisionChannel::ECC_GameTraceChannel1;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trace")
	bool bShowDebugTrace = false;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold")
	float MinDownAngle = -75.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold")
	float HeldSurfaceGap = 2.0f;

private:
	UPROPERTY()
	TWeakObjectPtr<UCameraComponent> OwnerCamera = nullptr;
	
	UPROPERTY()
	TWeakObjectPtr<UInteractableComponent> FocusedActorComponent = nullptr;
	
	UPROPERTY()
	TWeakObjectPtr<UGrabbableComponent> HeldActorComponent = nullptr;
	
private:
	FText LastPrompt = FText::GetEmpty();
	
	float HeldYawOffset = 0.0f;
};