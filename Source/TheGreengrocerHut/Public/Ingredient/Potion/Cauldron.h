#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interfaces/Interactable.h"
#include "IngredientStructures.h"
#include "Common/Viewer/ViewerSlotActor.h"
#include "Ingredient/Potion/CauldronViewer.h"
#include "Cauldron.generated.h"

class APotionFlask;
class AIngredientActor;
class UInteractableComponent;
class UAudioComponent;
class UBoxComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnIngredientAdded, FName, IngredientName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStirTurn, bool, bClockwise, float, Accuracy);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPotionPicked);

UENUM(BlueprintType)
enum class ECauldronState : uint8
{
	Empty,
	TakingIngredient,
	FillingWater,
	Brewing,
	Ready,
	Bottling
};

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API ACauldron : public AActor, public IInteractable, public IViewerSlotActor
{
	GENERATED_BODY()

public:
	ACauldron();
	virtual void Tick(float DeltaTime) override;
	
protected:
	virtual void BeginPlay() override;
	
	UFUNCTION(BlueprintPure)
	bool InCauldron() const { return CurrentViewState != ViewState::None; }
	
	bool IsBrewComplete() const;
	bool IsBoiling() const;
	
	void SetState(ECauldronState NewState);
	void RefreshState();
	void StopStir();
	void StartBottling();
	
	void CompletePotion();
	
public:
	UFUNCTION(BlueprintNativeEvent, Category = "Action")
	void OnIngredientAdded(AIngredientActor* Ingredient);
	void OnIngredientAdded_Implementation(AIngredientActor* Ingredient);
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Action")
	void OnStartFilling();
	
	UFUNCTION(BlueprintCallable, Category = "Action")
	void ResetCauldron();
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Action")
	void OnReset();
	
	UFUNCTION(BlueprintCallable)
	void GetCurrentColors(FLinearColor& First, FLinearColor& Second) const { TPair<FLinearColor, FLinearColor> Colors = GetCurrentColors();  First = Colors.Key;  Second = Colors.Value; }
	TPair<FLinearColor, FLinearColor> GetCurrentColors() const;
	
public:
	virtual bool CanInteract_Implementation(const FInteractContext& Context) const override;
	virtual void Interact_Implementation(const FInteractContext& Context) override;
	virtual FText GetPrompt_Implementation(const FInteractContext& Context) const override;

public:
	virtual AActor* GetActor_Implementation() override { return this; }
	virtual const UBoxComponent* ViewZone_Implementation() const override { return ViewAreaCollision; }
	virtual void SetViewer_Implementation(AActorViewer* Viewer) override {  OwnerViewer = Cast<ACauldronViewer>(Viewer); }
	virtual void OnViewerEnter_Implementation() override;
	virtual void OnViewerExit_Implementation() override;
	float GetParallaxScale() const { return CurrentViewState == ViewState::None ? 1.0f : ProcessParallaxScale; }
	
private:
	void UpdateAfterReceiveIngredient();
	
private:
	void TakeIngredient(AIngredientActor* Ingredient);
	bool IsPotionBase(const AIngredientActor* const Ingredient) const;
	bool IsPotionBase(const FIngredient& Ingredient) const;
	
	void TakingTick(float DeltaTime);
	void WaterTick(float DeltaTime);

	void FloatingTick(float DeltaTime);
	
private:
	UFUNCTION() virtual void HandlePlayerAction(FInteractContext& Context);
	
	void LadleTick(float DeltaTime);
	float StirTick(float DeltaTime, APlayerController* PC);
	void StartStir();
	void ResetTurn();
	bool GetMouseOnStirPlane(APlayerController* PC, FVector& OutOffset) const;
	bool IsMouseOverLadle(APlayerController* PC) const;
	void MoveLadle(const FVector& Location, const FQuat& Rotation, float DeltaTime, float Speed);

private:
	UFUNCTION() void HandlePotionFlaskClick(AActor* TouchedActor, FKey ButtonPressed);
	
	void StartFlask();
	void FlaskTick(float DeltaTime);
	
public:
	UPROPERTY(BlueprintAssignable, Category = "Event") FOnIngredientAdded OnAdded;
	UPROPERTY(BlueprintAssignable, Category = "Event") FOnStirTurn OnStirTurn;
	UPROPERTY(BlueprintAssignable, Category = "Event") FOnPotionPicked OnPotionPicked;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component") TObjectPtr<USceneComponent> Root;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component") TObjectPtr<UStaticMeshComponent> CauldronMesh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component") TObjectPtr<UStaticMeshComponent> LadleMesh;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component") TObjectPtr<USceneComponent> DropPoint;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component") TObjectPtr<class UNiagaraComponent> FloatingComp;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component") TObjectPtr<USceneComponent> StirCenter;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component") TObjectPtr<UStaticMeshComponent> IdealLineMesh;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Component") TObjectPtr<UBoxComponent> ViewAreaCollision;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component") TObjectPtr<UAudioComponent> WorkSound;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component") TObjectPtr<UInteractableComponent> Interactable;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Ingredient") float HoverHeight = 80.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Ingredient") float FlyTime = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Ingredient") float HoverTime = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Ingredient") float DiveTime = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Ingredient") float Overshoot = 2.0f;

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Water") float FullnessSpeed = 5.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Water") FRuntimeFloatCurve FullnessCurve;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings|Take|Water") float MaxEmissive = 1.0f;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Settings|Float") float WaterRadius = 20.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Settings|Float") float IdleBob = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Settings|Float") float BoilBob = 7.0f;
	
public:
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Hover") float HoverLadleLift = 6.0f;
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Hover") FRotator HoverLadleRotation = FRotator(0.0f, 15.0f, 5.0f);
	
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Circle") float IdealRadius = 15.0f;
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Circle") float MinStirRadius = 6.0f;
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Circle") float MaxStirRadius = 22.0f;
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Circle") float StirTolerance = 5.0f;
	
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Movement") float StirFollowSpeed = 10.0f;
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Movement") float MaxAngularSpeed = 8.0f;
	
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Pose") FRotator StirRotation = FRotator::ZeroRotator;
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Pose") float StirBobHeight = 1.5f;
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Pose") float LeanToCenter = -8.0f;
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Pose") float SpeedTilt = 2.0f;
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Pose") float WobbleDegrees = 2.0f;
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Pose") float LadleYawOffset = 0.0f;
	
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Mouse") float MouseLiftHeight = 4.0f;
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Mouse") float MouseTiltDegrees = 10.0f;
	
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Camera") float ProcessParallaxScale = 0.5f;
	
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Water") float IdleSwirl = 0.2f;
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Water") float WaterSwirl = 0.4f;
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Water") float FloatingSwirl = 0.5f;
	
	UPROPERTY(EditAnywhere, Category = "Settings|Stir|Debug") bool bDrawStirDebug = true;
	
public:
	UPROPERTY(EditAnywhere, Category = "Settings|Flask") TSubclassOf<APotionFlask> PotionFlaskClass;
	UPROPERTY(EditAnywhere, Category = "Settings|Flask", meta = (MakeEditWidget = true)) FTransform IdleFlaskTransform;
	UPROPERTY(EditAnywhere, Category = "Settings|Flask") float FlaskExitTime = 0.4f;
	UPROPERTY(EditAnywhere, Category = "Settings|Flask") float FlaskAppearTime = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Settings|Flask") float FlaskSwingDegrees = 5.0f;
	UPROPERTY(EditAnywhere, Category = "Settings|Flask") float FlaskDiveTime = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Settings|Flask") float FlaskFillTime = 1.0f;

public:
	UPROPERTY(EditAnywhere, Category = "Settings|Sound") TObjectPtr<USoundBase> TakeIngredientSound;
	UPROPERTY(EditAnywhere, Category = "Settings|Sound") TObjectPtr<USoundBase> TakePotionBaseSound;
	UPROPERTY(EditAnywhere, Category = "Settings|Sound") TObjectPtr<USoundBase> FinishPotionSound;
	
protected:
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "ConverterViewer")
	TObjectPtr<ACauldronViewer> OwnerViewer;
	
protected:
	enum class ViewState { None, Idle, Stirring };
	
	UPROPERTY(BlueprintReadOnly)
	ECauldronState State = ECauldronState::Empty;
	
	ViewState CurrentViewState = ViewState::None;
	
	int32 TargetMixingCount = 0;
	int32 CurrentMixingCount = 0;
	
	UPROPERTY(BlueprintReadOnly)
	TArray<FIngredient> Ingredients;
	
private:
	TWeakObjectPtr<AIngredientActor> TakingIngredient;
	FVector TakeStart;
	float InteractionProgress = 0.0f;
	
private:
	FVector LadleHomeLocation;
	FQuat LadleHomeRotation;
	FLinearColor FirstColorFrom, FirstColorTo, SecondColorFrom, SecondColorTo;
	float ColorMix = 1.0f, ColorMixTurns = 1.0f;
	float StirAngle = 0.0f, CurrentStirRadius = 0.0f, StirSpeed = 0.0f, StirPhase = 0.0f;
	float TurnAngle = 0.0f, AccuracySum = 0.0f, WeightSum = 0.0f;
	int32 ClockwiseCount = 0, CounterClockwiseCount = 0;
	float MouseKick = 0.0f;
	float LastStirMouseY = -1.0f;;
	float LastStirDir = 1.f;
	bool bClickInTick = false;
	
	bool bLadleHover = false;
	float LastUnHoverTime = 0.0f;
	
protected:
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WaterMID;
	
private:
	float Boil = 0.0f;
	float SwirlAngle = 0.f;
	float BobPhase = 0.0f;
	
private:
	enum class FlaskPhase {  Exit, Hidden, Appear, Wait, Dive, Fill, Out };
	
	UPROPERTY() TObjectPtr<APotionFlask> PotionFlask;
	
	FlaskPhase CurrentFlaskPhase = FlaskPhase::Hidden;
	
	FVector FlaskStart;
	
	float FlaskElapsed = 0.0f;
	float FlaskHover = 0.0f;
	
private:
	FVector LadleBaseLocation;
	FQuat LadleBaseRotation;
	float LadleYaw = 0.0f, LadleTargetYaw = 0.0f;
};
