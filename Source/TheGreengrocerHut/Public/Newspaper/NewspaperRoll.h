#pragma once

#include "CoreMinimal.h"
#include "Animation/SkeletalMeshActor.h"
#include "Interaction/Interfaces/Interactable.h"
#include "NewspaperRoll.generated.h"

class UUserWidget;
class UWidgetComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UInteractableComponent;
class UChildActorComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnNewspaperOpen_Anim);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnNewspaperClose_Anim);

UCLASS(Blueprintable, BlueprintType)
class THEGREENGROCERHUT_API ANewspaperRoll : public ASkeletalMeshActor, public IInteractable
{
	GENERATED_BODY()

public:
	ANewspaperRoll();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	virtual bool CanInteract_Implementation(const FInteractContext& Context) const override;
	virtual void Interact_Implementation(const FInteractContext& Context) override;
	virtual FText GetPrompt_Implementation(const FInteractContext& Context) const override { return FText::GetEmpty(); }
	
public:
	UFUNCTION(BlueprintImplementableEvent, Category = "Event")
	void OnOpenStart();
	
	UFUNCTION(BlueprintNativeEvent, Category = "Event")
	void OnCloseFinish();
	void OnCloseFinish_Implementation();
	
protected:
	UFUNCTION(BlueprintCallable, Category = "State")
	void DetectWallAndSetLocation();
	
	void StartOpenAnimation();
	void TickOpenAnimation(float DeltaTime);
	void FinishOpenAnimation();
	
	UFUNCTION(BlueprintCallable)
	void StartCloseAnimation();
    void TickCloseAnimation(float DeltaTime);
    void FinishCloseAnimation();
	
public:
	UPROPERTY(BlueprintCallable, BlueprintAssignable, Category = "Event") FOnNewspaperOpen_Anim OnNewspaperOpen;
	UPROPERTY(BlueprintCallable, BlueprintAssignable, Category = "Event") FOnNewspaperClose_Anim OnNewspaperClose;
	
public:
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "Components")
	TObjectPtr<UInteractableComponent> Interactable;
	
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "Components")
	TObjectPtr<UWidgetComponent> WidgetCom;
	
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "Components")
	TObjectPtr<UChildActorComponent> ExitMark;

public:
	UPROPERTY(EditAnywhere, Category = "Settings|Widget")
	TSubclassOf<UUserWidget> NewspaperWidgetClass;

	UPROPERTY(EditAnywhere, Category = "Settings|Widget")
	TArray<TObjectPtr<UMaterialInterface>> NewspaperMaterials;
	
public:
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Trace")
	float TraceRadius = 50.0f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Trace")
	float TraceDistance = 200.0f;
	
public:
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Open")
	float OpenDuration = 1.25f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Open")
	float OpenMeshAnimDelay = 0.75f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Open")
	float OpenMarkAnimDelay = 1.0f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Open")
	FRuntimeFloatCurve OpenCurve;
	
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Open")
	FTransform OpenTargetTransform = FTransform(FRotator(0.f, 90.f, 90.f), FVector(200.f, 0.f, 50.f), FVector(1.f, 1.f, 1.f));
	
public:
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Close")
	float CloseDuration = 1.1f;

	UPROPERTY(EditDefaultsOnly, Category = "Settings|Close")
	float CloseMarkDuration = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Settings|Close")
	float CloseMoveDuration = 0.5f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Close")
	float CloseMeshAnimDelay = 0.5f; 

	UPROPERTY(EditDefaultsOnly, Category = "Settings|Close")
	float CloseFallDelay = 0.9f;

	UPROPERTY(EditDefaultsOnly, Category = "Settings|Close")
	float CloseFallDistance = 200.f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Close")
	FTransform CloseTargetTransform = FTransform(FRotator(0.f, 90.f, 90.f), FVector(200.f, 0.f, 50.f), FVector(1.f, 1.f, 1.f));
	
protected:
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "Runtime|Widget")
	TObjectPtr<UMaterialInstanceDynamic> MID_Newspaper;
	
	UPROPERTY(BlueprintReadWrite, Category="Runtime|Flags")
	bool bInNewspaper = false;
	
	UPROPERTY(BlueprintReadWrite, Category="Runtime|Flags")
	bool bIsAnimating  = false;

private:
	UPROPERTY() TWeakObjectPtr<UInteractorComponent> Interactor;
	
	FTransform OpenTransform;
	FRotator InitialControlRotation;
	float OpenStartTime = 0.f;
	bool bOpenBroadcasted = false;
	bool bMarkVisibly = false;
	
	float CloseStartTime = 0.f;
	float FallStartZ = 0.f;
	bool  bCloseFallStarted = false;
	bool  bCloseBroadcasted = false;
	
	UPROPERTY() FTimerHandle DestroyTimer;
};
