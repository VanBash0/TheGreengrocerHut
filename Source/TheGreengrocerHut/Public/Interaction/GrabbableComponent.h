#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GrabbableComponent.generated.h"

class USoundBase;
class UPrimitiveComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHeldChangedGrabbableSignature, bool, bHeld);

UCLASS(ClassGroup = (Interaction), meta = (BlueprintSpawnableComponent))
class THEGREENGROCERHUT_API UGrabbableComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UGrabbableComponent();
	
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
public:
	UFUNCTION(BlueprintPure, Category = "Grab")
	UPrimitiveComponent* GetGrabPrimitive() const { return OwnerRoot.Get(); }
	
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
	
public:
	UPROPERTY(BlueprintAssignable, Category = "Event")
	FOnHeldChangedGrabbableSignature OnHeldChanged;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	bool bCanGrab = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	FVector LocalGrabOffset = FVector::Zero();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float MaxLinearVelocity = 400.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float MaxAngularVelocity = 720.0f;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	TObjectPtr<USoundBase> HitSound;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	FFloatInterval HitSoundVelocityRange = FFloatInterval(50.0f, 600.0f);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sound")
	float MinTimeBetweenHitSound = 0.1f;
	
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
};
