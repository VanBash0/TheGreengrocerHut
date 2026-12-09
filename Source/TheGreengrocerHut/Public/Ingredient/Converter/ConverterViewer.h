#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/TimerHandle.h"
#include "Common/AttachTween.h"
#include "ConverterViewer.generated.h"

class AIngredientActor;
class AConverterBase;
class APlayerController;

class UCameraComponent;
class UPointLightComponent;
class UInteractorComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnFocusedConverterChanged, AConverterBase*, PreviouseConverter, AConverterBase*, NewConverter, int32, NewIndex);

UENUM(BlueprintType)
enum class EConverterViewerState : uint8
{
	Inactive,
	Entering,
	Active,
	Exiting
};

USTRUCT(BlueprintType)
struct FConverterSlot
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AConverterBase> Converter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (MakeEditWidget = true))
	FTransform ViewTransform;
};

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API AConverterViewer : public AActor
{
	GENERATED_BODY()

public:
	AConverterViewer();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

public:
	void OnConverterEnter(AConverterBase* StartConverter);
	
	void EnterByIngredient(AIngredientActor* IngredientActor);
	
	UFUNCTION(BlueprintCallable, Category = "EnterExit")
	void RequestExit();

	UFUNCTION(BlueprintImplementableEvent, Category = "Enter")
	void OnStartEntering();
	
	UFUNCTION(BlueprintImplementableEvent, Category = "EnterExit")
	void OnStartExiting();

	UFUNCTION(BlueprintImplementableEvent, Category = "EnterExit")
	void OnFinishExiting();
	
public:
	bool CanHandleIngredient(const AIngredientActor* Ingredient) const { return !FindConverterForIngredient(Ingredient).IsEmpty(); }
	bool CanStartEnter() const { return CurrentState == EConverterViewerState::Inactive; }
	bool CanExit() const;

	void LockIngredient(AIngredientActor* Ing, bool bLock);
	
	bool HasCarriedIngredient() const { return CarriedIngredient.IsValid(); }
	bool IsConverterFocused(const AConverterBase* Converter) const { return Converter && GetFocusedConverter() == Converter; }
	AConverterBase* GetFocusedConverter() const;
	
private:
	TArray<int32> FindConverterForIngredient(const AIngredientActor* IngredientActor) const;
	int32 FindConverterSlotIndexByConverterActor(const AConverterBase* Book) const;
	
protected:
	UFUNCTION(BlueprintCallable, Category = "StateControl")
	void SetFocusedIndex(int32 NewIndex);
	
	UFUNCTION(BlueprintCallable, Category = "InitializeState")
	void SnapCameraToFocus();

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<USceneComponent> Root;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<USceneComponent> CarryAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<USceneComponent> CameraRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UPointLightComponent> Light;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Carry", meta = (ClampMin = "0.0"))
	float CarryDuration = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Carry")
	float CarryArcHeight = 8.0f;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Bind")
	TArray<FConverterSlot> ConverterSlots;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Blend", meta = (ClampMin = "0.0"))
	float EnterBlendTime = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Blend", meta = (ClampMin = "0.0"))
	float ExitBlendTime = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Switching", meta = (ClampMin = "0.0"))
	float CameraSwitchSpeed = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Switching", meta = (ClampMin = "0.0"))
	float SwitchHysteresis = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Switching")
	bool bRequireHoverBeforeSwitch = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Parallax")
	FVector2D ParallaxAmplitude = FVector2D(70.0, 10.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Parallax")
	FVector2D ParallaxMaxAngle = FVector2D(3.0, 6.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Parallax", meta = (ClampMin = "0.0"))
	float ParallaxInterpSpeed = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Parallax")
	FVector2D ParallaxSign = FVector2D(1.0, 1.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Light")
	float LightMaxIntensity = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Light")
	float LightSurfaceOffset = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Light", meta = (ClampMin = "0.0"))
	float LightFollowSpeed = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Light", meta = (ClampMin = "0.0"))
	float LightFadeSpeed = 3.0f;

public:
	UPROPERTY(BlueprintAssignable, Category = "Runtime|State")
	FOnFocusedConverterChanged OnConverterChanged;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runtime|State")
	EConverterViewerState CurrentState = EConverterViewerState::Inactive;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Runtime|State")
	int32 FocusedIndex = INDEX_NONE;

private:
	void SwitchFocusTo(int32 NewIndex);
	void CarryIngredient(AIngredientActor* Ingredient);
	void ReturnIngredientToPlayer();
	void TryAutoInsertCarried();
	const AConverterBase* FindConverterAtWorldPoint(const FVector& Point) const;

	TWeakObjectPtr<AIngredientActor> CarriedIngredient;
	TWeakObjectPtr<UInteractorComponent> ActiveInteractor;
	FAttachTween CarryTween;
	
private:
	void FinishEnter();
	void FinishExit();

	void UpdateFocusFromCursor();
	void UpdateCameraRig(float DeltaTime);
	void UpdateParallax(float DeltaTime);

	void InitLightAtFocus();
	void UpdateLightTarget(APlayerController* PC);
	void UpdateLight(float DeltaTime, bool bOn);

	bool GetConverterScreenRect(const AConverterBase* Converter, APlayerController* PC, FBox2D& OutRect) const;
	static float DistanceToRect(const FBox2D& Rect, const FVector2D& Point);

private:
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