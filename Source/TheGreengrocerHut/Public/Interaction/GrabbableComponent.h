#pragma once

#include "CoreMinimal.h"
#include "Interaction/InteractableComponent.h"
#include "GrabbableComponent.generated.h"

class USoundBase;
class UPrimitiveComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHeldChangedGrabbableSignature, bool, bHeld);

UCLASS(ClassGroup = (Interaction), meta = (BlueprintSpawnableComponent))
class THEGREENGROCERHUT_API UGrabbableComponent : public UInteractableComponent
{
	GENERATED_BODY()

public:	
	UGrabbableComponent();
	
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
protected:
	virtual void OnRegister() override;
	
public:
	UFUNCTION(BlueprintPure, Category = "Grab")
	UPrimitiveComponent* GetGrabPrimitive() const { return OwnerRoot.Get(); }
	
	UFUNCTION(BlueprintPure, Category = "Grab")
	FVector GetDefaultScale() const { return DefaultScale; }
	
	UFUNCTION(BlueprintPure, Category = "Grab")
	bool IsHeld() const { return bHeld; }
	
	UFUNCTION(BlueprintPure, Category = "Grab")
	FVector GetGrabWorldLocation() const;
	
public:
	bool PrepareForGrab();
	void RestoreAfterDrop();
	
private:
	UFUNCTION()
	void OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);
	
	UFUNCTION()
	void CheckCollisionAfterDrop();
	
private:
	void StartScaleAnim();
	
	void LiftForRegrow();
	
public:
	UPROPERTY(BlueprintAssignable, Category = "Event")
	FOnHeldChangedGrabbableSignature OnHeldChanged;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	bool bCanGrab = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float HeldScale = 0.5f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float ScaleAnimDuration = 0.15f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	FVector LocalGrabOffset = FVector::Zero();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float MaxLinearVelocity = 1000.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float MaxAngularVelocity = 720.0f;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TObjectPtr<USoundBase> HitSound;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	FFloatInterval HitSoundVelocityRange = FFloatInterval(50.0f, 600.0f);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	float MinTimeBetweenHitSound = 0.25f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	float HeldHitSoundMinVelocity = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	float HeldMinTimeBetweenHitSound = 0.4f;

private:
	UPROPERTY()
	TWeakObjectPtr<UPrimitiveComponent> OwnerRoot;
	
private:
	UPROPERTY()
	FTimerHandle CollisionIgnoreTimer;
	
	bool bHeld = false;
	double LastHitSoundTime = -1.0;
	
	ECollisionResponse PreviousResponse = ECR_Block;
	ECanBeCharacterBase PreviousCanStepOn = ECB_Yes;
	bool bPreviousUseCCD = false;
	
private:
	FVector DefaultScale = FVector::One();
	
	float TargetScale = 0.0f;
	float ScaleAnimProgress = 0.0f;
};
