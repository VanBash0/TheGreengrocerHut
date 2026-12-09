#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ActorViewer.generated.h"

class UBoxComponent;
class APlayerController;

class UCameraComponent;
class UPointLightComponent;
class UInteractorComponent;

UENUM(BlueprintType)
enum class EViewerState : uint8
{
	Inactive,
	Entering,
	Active,
	Exiting
};

USTRUCT(BlueprintType)
struct FViewerSlot
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AActor> Actor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (MakeEditWidget = true))
	FTransform ViewTransform;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnFocusedSlotChanged, AActor*, Previouse, AActor*, New, int32, NewIndex);

UCLASS(Abstract)
class THEGREENGROCERHUT_API AActorViewer : public AActor
{
	GENERATED_BODY()
	
public:
	AActorViewer();
	virtual void BeginPlay() override;
	
public:
	virtual void Tick(float DeltaSeconds) override;
	virtual bool NeedStopTick() const;
	
protected:
	virtual void MakeRuntimeSlots() PURE_VIRTUAL(AActorViewer::MakeRuntimeSlots, return;);
	
public:
	UPROPERTY(BlueprintAssignable, Category = "Event")
	FOnFocusedSlotChanged OnSlotChanged;
	
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<USceneComponent> CameraRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UPointLightComponent> Light;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Bind")
	TArray<FViewerSlot> BindSlots;
	
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Blend", meta = (ClampMin = "0.0"))
	float EnterBlendTime = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Blend", meta = (ClampMin = "0.0"))
	float ExitBlendTime = 0.5f;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Switching", meta = (ClampMin = "0.0"))
	float CameraSwitchSpeed = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Switching", meta = (ClampMin = "0.0"))
	float SwitchHysteresis = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Switching")
	bool bRequireHoverBeforeSwitch = true;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Parallax")
	FVector2D ParallaxAmplitude = FVector2D(70.0, 10.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Parallax")
	FVector2D ParallaxMaxAngle = FVector2D(3.0, 6.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Parallax", meta = (ClampMin = "0.0"))
	float ParallaxInterpSpeed = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Parallax")
	FVector2D ParallaxSign = FVector2D(1.0, 1.0);
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Light")
	float LightMaxIntensity = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Light")
	float LightSurfaceOffset = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Light", meta = (ClampMin = "0.0"))
	float LightFollowSpeed = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Light", meta = (ClampMin = "0.0"))
	float LightFadeSpeed = 3.0f;
	
protected:
	EViewerState CurrentState = EViewerState::Inactive;
	int32 FocusedIndex = INDEX_NONE;
	
protected:
	void SetFocusedIndex(int32 NewIndex);
	void SnapCameraToFocus();
	
protected:
	AActor* GetFocusedActor() const { return BindSlots.IsValidIndex(FocusedIndex) ? BindSlots[FocusedIndex].Actor.Get() : nullptr; }
	const AActor* FindActorAtWorldPoint(const FVector& Point) const;
	
	void UpdateFocusFromCursor(APlayerController* PC);
	virtual bool NeedSwitchFocus(APlayerController* PC, FBox2D& FocusedRect, int32& OutIndex);
	
	void UpdateCameraRig(float DeltaTime);
	void UpdateParallax(float DeltaTime);

	void InitLightAtFocus();
	void UpdateLightTarget(APlayerController* PC);
	void UpdateLight(float DeltaTime, bool bOn);

	bool GetActorScreenRect(const int32 SlotIndex, APlayerController* PC, FBox2D& OutRect) const;
	static float DistanceToRect(const FBox2D& Rect, const FVector2D& Point);
	
	virtual const UBoxComponent* ExtractBoxComponent(const int32 SlotIndex) const;
	
protected:
	TWeakObjectPtr<APlayerController> ActivePC;
	TWeakObjectPtr<AActor> PreviousViewTarget;

	FTimerHandle StateTimerHandle;

	bool bPendingExit = false;
	bool bSwitchArmed = false;
	
	FVector RigLocation = FVector::ZeroVector;
	FQuat RigRotation = FQuat::Identity;

	FVector2D ParallaxInput = FVector2D::ZeroVector;
	FVector2D ParallaxCurrent = FVector2D::ZeroVector;

	FVector LightTarget = FVector::ZeroVector;
	float LightIntensity = 0.0f;
};
