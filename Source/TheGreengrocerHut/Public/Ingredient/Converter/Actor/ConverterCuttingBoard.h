#pragma once

#include "CoreMinimal.h"
#include "Ingredient/Converter/Actor/Base/ConverterBase.h"
#include "Ingredient/Converter/Data/ConverterCuttingBoardData.h"
#include "ConverterCuttingBoard.generated.h"

class UStaticMeshComponent;
class UBoxComponent;
class USkeletalMeshComponent;
class UDecalComponent;

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API AConverterCuttingBoard : public AConverterBase
{
	GENERATED_BODY()

public:
	AConverterCuttingBoard();
	
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	
	virtual const UConverterBaseData* GetConverterData() const override { return BoardData.Get(); }
	virtual float GetParallaxScale() const override;
	
protected:
	virtual bool NeedTick() const override;
	virtual void FinishRecipe() override;
	virtual void OnExitConverter_Implementation() override;
	
private:
	enum class EKnifeState : uint8 { Idle, GoingToStart, Held, Returning };
	enum class EStrikePhase : uint8 { None, Down, Up };
	struct FMouseSample { float Time; float Y; };
	
	UFUNCTION() void HandleKnifeCursorBeginOverlap(UPrimitiveComponent* TouchedComponent);
	UFUNCTION() void HandleKnifeCursorEndOverlap(UPrimitiveComponent* TouchedComponent);
	UFUNCTION() void HandleKnifeCursorClick(UPrimitiveComponent* Comp, FKey Button);
	
	void TickIdle(float DeltaTime);
	void TickSetup(float DeltaTime);
	void TickHeld(float DeltaTime);
	
	FTransform GetIdleKnifePose() const { return KnifeIdleRelative * Root->GetComponentTransform(); }
	bool CanUseKnife() const { return KnifeState == EKnifeState::Idle && CurrentState == EConverterState::Ready && IsFocusedInViewer(); }
	
	void MoveKnifeTo(const FTransform& To, float Duration);
	void ResetBoard();
	
	bool DetectSwing(float NowTime, float YNorm);
	void CommitCut(bool bHit, const FVector& HitLocation);
	
	void PlayCutSection(int32 Index) const;
	void SpawnSpot(const FVector& Location);
	void ShowCutLines(int32 Count);
	
public:
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UStaticMeshComponent> BoardMesh;
	
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UStaticMeshComponent> KnifeMesh;
	
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UBoxComponent> KnifeHoverZone;
	
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<USkeletalMeshComponent> CutIngredient;
	
public:
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Data")
	TObjectPtr<UConverterCuttingBoardData> BoardData;
	
private:
	struct FSpot { TWeakObjectPtr<UDecalComponent> Decal; float Age = 0.f; };
	
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> LinePool;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ActiveLines;
	
	UStaticMeshComponent* AcquireLine();
	void ReleaseLine(UStaticMeshComponent* Line);
	void RemoveLine(int32 Index);
	
	UPROPERTY() TArray<TObjectPtr<UDecalComponent>> DecalPool;
	TArray<FSpot> ActiveSpots;
	
	UDecalComponent* AcquireDecal();
	void ReleaseSpot(int32 ActiveIndex);
	void TickSpots(float DeltaTime);
	
private:
	const FCutRecipe* ActiveCut = nullptr;
	
	EKnifeState KnifeState = EKnifeState::Idle;
	FTransform KnifeIdleRelative;
	
private:
	FTransform KnifeFrom, KnifeTo;
	
	float KnifeElapsed = 0.f;
	float KnifeDuration = 0.f;
	
	bool bHovered = false;
	float HoverAlpha = 0.f;
	
private:
	EStrikePhase StrikePhase = EStrikePhase::None;
	TArray<FMouseSample> MouseSamples;
	
	float LiftCm = 0.f;
	float StrikeStartLift = 0.f;
	float StrikeOffsetX = 0.f;
	float StrikeAlpha = 0.f;
	float StrikeElapsed = 0.f;
	int32 StrikeLineIndex = 1; 
	
	float CooldownLeft = 0.f;
	float LastMouseYNorm = 0.f;
	
	bool bHasLastMouse = false;
	
	FLinearColor StainColor = FLinearColor::White;
};
