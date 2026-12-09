#include "Common/AttachTween.h"

#include "GameFramework/Actor.h"
#include "Components/PrimitiveComponent.h"

void FAttachTween::Begin(AActor* InActor, USceneComponent* InParent, float InDuration, float InArcHeight, const FQuat& InTargetRotation)
{
	Cancel();
	if (!IsValid(InActor) || !InParent) { return; }

	USceneComponent* Root = InActor->GetRootComponent();
	if (!Root) { return; }
	
	if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Root))
	{
		Prim->SetSimulatePhysics(false);
		Prim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	
	InActor->AttachToComponent(InParent, FAttachmentTransformRules::KeepWorldTransform);

	Actor = InActor;
	Start = Root->GetRelativeTransform();
	TargetRotation = InTargetRotation;
	Duration = InDuration;
	ArcHeight = InArcHeight;
	Elapsed = 0.f;
}

bool FAttachTween::Tick(float DeltaTime)
{
	AActor* A = Actor.Get();
	USceneComponent* Root = A ? A->GetRootComponent() : nullptr;
	if (!Root) { Actor.Reset(); return true; }

	Elapsed += DeltaTime;
	const float Alpha = Duration > KINDA_SMALL_NUMBER ? FMath::Clamp(Elapsed / Duration, 0.f, 1.f) : 1.f;
	const float Eased = FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f);

	FVector Loc = FMath::Lerp(Start.GetLocation(), FVector::ZeroVector, Eased);
	Loc.Z += FMath::Sin(Alpha * PI) * ArcHeight;

	Root->SetRelativeLocationAndRotation(Loc, FQuat::Slerp(Start.GetRotation(), TargetRotation, Eased));

	if (Alpha >= 1.f) { Actor.Reset(); return true; }
	return false;
}

void FAttachTween::Detach(AActor* InActor)
{
	if (!IsValid(InActor)) { return; }

	InActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

	if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(InActor->GetRootComponent()))
	{
		Prim->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Prim->SetSimulatePhysics(true);
	}
}