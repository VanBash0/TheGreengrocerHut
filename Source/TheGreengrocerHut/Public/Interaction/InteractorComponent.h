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

USTRUCT(BlueprintType)
struct FInteractionInfo
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Prompt = FText::GetEmpty();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bPrimaryInteraction = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bSecondaryInteraction = false;
	
	bool operator==(const FInteractionInfo& Other) const
	{
		return Prompt.EqualTo(Other.Prompt) && bPrimaryInteraction == Other.bPrimaryInteraction && bSecondaryInteraction == Other.bSecondaryInteraction;
	}
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAction, FInteractContext&, Context);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFocusChangedInteractorSignature, UInteractableComponent*, NewFocus);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractableInfoChangedInteractorSignature, FInteractionInfo, Info);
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
	UGrabbableComponent* Drop();
	
public:
	UFUNCTION(BlueprintPure, Category = "Hold")
	FVector GetPointToSpawn() const { return GetComponentLocation(); }
	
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
	FInteractionInfo ExtractInfo(UInteractableComponent* NewFocus);
	
	FInteractContext MakeContext(EInteractAction Action);
	
private:
	UPROPERTY()
	TObjectPtr<UPhysicsHandleComponent> PhysicsHandleComponent;
	
public:
	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnFocusChangedInteractorSignature OnFocusChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnInteractableInfoChangedInteractorSignature OnInfoChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnHeldChangedInteractorSignature OnHeldChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOnAction OnAction;
	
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
	FInteractionInfo LastInfo;
	
	float HeldYawOffset = 0.0f;
};