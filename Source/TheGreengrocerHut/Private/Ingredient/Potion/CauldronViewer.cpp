#include "Ingredient/Potion/CauldronViewer.h"

#include "Ingredient/Potion/Cauldron.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/KismetMathLibrary.h"

void ACauldronViewer::MakeRuntimeSlots()
{
	for (const auto& Slot : BindSlots)
	{
		if (IsValid(Slot.SlotActor))
		{
			if (ACauldron* Cauldron = Cast<ACauldron>(Slot.SlotActor))
			{
				CurrentCauldron = Cauldron;
				return;
			}
		}
	}
}

float ACauldronViewer::GetParallaxScale() const
{
	return CurrentCauldron.IsValid() ? CurrentCauldron->GetParallaxScale() : 1.0f;
}

FTransform ACauldronViewer::GetSlotViewTransform(int32 SlotIndex) const
{
	if (!BindSlots.IsValidIndex(SlotIndex)) { return FTransform::Identity; }

	const FTransform& PoseLocal = BindSlots[SlotIndex].ViewTransform;

	const AActor* SlotActor = BindSlots[SlotIndex].SlotActor;
	if (!IsValid(SlotActor) || !IsValid(GetRootComponent())) { return PoseLocal; }

	const APawn* Pawn = ActivePC.IsValid() ? ActivePC->GetPawn() : nullptr;
	if (!IsValid(Pawn)) { return PoseLocal; }
	
	const FTransform RootTM = GetRootComponent()->GetComponentTransform();
	const FTransform WorldPose = PoseLocal * RootTM;

	const FVector Pivot = SlotActor->GetActorLocation();

	FVector ToPlayer = Pawn->GetActorLocation() - Pivot;
	ToPlayer.Z = 0.0;

	FVector ToRig = WorldPose.GetLocation() - Pivot;
	ToRig.Z = 0.0;

	if (ToPlayer.SizeSquared() < 1.0 || ToRig.SizeSquared() < 1.0) { return PoseLocal; }

	ToPlayer.Normalize();
	ToRig.Normalize();

	float Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(ToRig, ToPlayer), -1.0, 1.0));
	if (FVector::CrossProduct(ToRig, ToPlayer).Z < 0.0) { Angle = -Angle; }
	
	const FQuat Orbit(FVector::UpVector, Angle);

	const FVector NewWorldLoc = Pivot + Orbit.RotateVector(WorldPose.GetLocation() - Pivot);
	const FQuat   NewWorldRot = (Orbit * WorldPose.GetRotation()).GetNormalized();
	
	return FTransform(NewWorldRot, NewWorldLoc).GetRelativeTransform(RootTM);
}