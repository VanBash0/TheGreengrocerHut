#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;

struct FAttachTween
{
	void Begin(AActor* InActor, USceneComponent* InParent, float InDuration, float InArcHeight, const FQuat& InTargetRotation = FQuat::Identity);
	bool Tick(float DeltaTime);
	void Cancel() { Actor.Reset(); }
	bool IsActive() const { return Actor.IsValid(); }
	
	static void Detach(AActor* InActor);

private:
	TWeakObjectPtr<AActor> Actor;
	FTransform Start;
	FQuat TargetRotation = FQuat::Identity;
	float Duration = 0.f;
	float ArcHeight = 0.f;
	float Elapsed = 0.f;
};
