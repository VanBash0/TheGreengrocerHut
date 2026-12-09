#include "Interaction/InteractorComponent.h"
#include "Interaction/InteractableComponent.h"
#include "Interaction/Interfaces/Interactable.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "KismetTraceUtils.h"
#include "Camera/CameraComponent.h"
#include "Interaction/GrabbableComponent.h"

UInteractorComponent::UInteractorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UInteractorComponent::BeginPlay()
{
	Super::BeginPlay();
	
	AActor* Owner = GetOwner();
	if (!Owner) { return; }
	
	if (UCameraComponent* Camera = Owner->GetComponentByClass<UCameraComponent>()) { OwnerCamera = Camera; }
	
	if (UPhysicsHandleComponent* FinedHandle = Owner->FindComponentByClass<UPhysicsHandleComponent>())
	{
		PhysicsHandleComponent = FinedHandle;
	}
	else
	{
		PhysicsHandleComponent = NewObject<UPhysicsHandleComponent>(Owner, TEXT("Handle"));
		PhysicsHandleComponent->RegisterComponent();	
	}
}

void UInteractorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetFocus(nullptr);
	Drop();
	
	Super::EndPlay(EndPlayReason);
}

void UInteractorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	UpdateHeldActor();
	
	UInteractableComponent* Result = DoTrace();
	SetFocus(Result);
	
	FInteractionInfo NewInfo = ExtractInfo(FocusedActorComponent.Get());
	if (LastInfo != NewInfo)
	{
		LastInfo = NewInfo;
		OnInfoChanged.Broadcast(LastInfo);
	}
}

void UInteractorComponent::HandleAction(EInteractAction Action)
{
	FInteractContext Context = MakeContext(Action);	
	
	OnAction.Broadcast(Context);
	
	if (FocusedActorComponent.IsValid())
	{
		AActor* Owner = FocusedActorComponent->GetOwner();
		if (Owner->Implements<UInteractable>())
		{
			if (IInteractable::Execute_CanInteract(Owner, Context))
			{
				IInteractable::Execute_Interact(Owner, Context);
				FocusedActorComponent->NotifyInteracted(Action);
				return;
			}
			
			if (Action == EInteractAction::Primary) { return; }
		}
		else if (Action == EInteractAction::Primary)
		{
			if (UGrabbableComponent* Grabbable = Cast<UGrabbableComponent>(FocusedActorComponent.Get()))
			{
				Grab(Grabbable);
				return;
			}
		}
	}
	
	if (Action == EInteractAction::Secondary && HeldActorComponent.IsValid())
	{
		Drop();
	}
}

bool UInteractorComponent::Grab(UGrabbableComponent* Grabbable)
{
	if (!IsValid(PhysicsHandleComponent) || !OwnerCamera.IsValid() || HeldActorComponent.IsValid()) { return false; }
	if (!Grabbable || !Grabbable->PrepareForGrab()) { return false; }
	
	UPrimitiveComponent* CompToGrab = Grabbable->GetGrabPrimitive();
	PhysicsHandleComponent->GrabComponentAtLocationWithRotation(CompToGrab, NAME_None, Grabbable->GetGrabWorldLocation(), CompToGrab->GetComponentRotation());
	
	HeldYawOffset = CompToGrab->GetComponentRotation().Yaw - OwnerCamera->GetComponentRotation().Yaw;
	
	HeldActorComponent = Grabbable;
	
	OnHeldChanged.Broadcast(Grabbable);
	
	return true;
}

UGrabbableComponent* UInteractorComponent::Drop()
{
	if (!HeldActorComponent.IsValid()) { return nullptr; }
	
	UPrimitiveComponent* HeldComp = HeldActorComponent->GetGrabPrimitive();
	
	if (OwnerCamera.IsValid() && HeldComp)
	{
		FVector SafeLocation;
		if (SweepHeldShape(HeldComp, OwnerCamera->GetComponentLocation(), HeldComp->GetComponentLocation(), HeldComp->GetComponentQuat(), SafeLocation))
		{
			HeldComp->SetWorldLocation(SafeLocation, false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
	
	if (IsValid(PhysicsHandleComponent)) { PhysicsHandleComponent->ReleaseComponent(); }
	
	UGrabbableComponent* ToReturn = HeldActorComponent.Get();
	
	HeldActorComponent->RestoreAfterDrop();
	HeldActorComponent.Reset();
	
	OnHeldChanged.Broadcast(nullptr);
	
	return ToReturn;
}

void UInteractorComponent::UpdateHeldActor()
{
	if (!IsValid(PhysicsHandleComponent)) { return; }
	
	if (!HeldActorComponent.IsValid())
	{
		if (PhysicsHandleComponent->GetGrabbedComponent())
		{
			PhysicsHandleComponent->ReleaseComponent();
			OnHeldChanged.Broadcast(nullptr);
		}
		
		return;
	}
	
	if (!OwnerCamera.IsValid()) { return; }
	
	const FVector CameraPos = OwnerCamera->GetComponentLocation();
	const FRotator CameraRot = OwnerCamera->GetComponentRotation();
	
	FRotator ClampedRot = CameraRot;
	ClampedRot.Pitch = FMath::Max(ClampedRot.Pitch, MinDownAngle);
	
	FVector TargetPos = CameraPos + ClampedRot.RotateVector(GetRelativeLocation());
	const FRotator TargetRot(0.0f, CameraRot.Yaw + HeldYawOffset, 0.0f);
	
	if (UPrimitiveComponent* HeldComp = HeldActorComponent->GetGrabPrimitive())
	{
		FVector FreeLocation;
		if (SweepHeldShape(HeldComp, CameraPos, TargetPos, TargetRot.Quaternion(), FreeLocation))
		{
			TargetPos = FreeLocation;
		}
	}

	PhysicsHandleComponent->SetTargetLocationAndRotation(TargetPos, TargetRot);
}

bool UInteractorComponent::SweepHeldShape(UPrimitiveComponent* HeldComp, const FVector& Start, const FVector& End, const FQuat& Rot, FVector& OutLocation) const
{
	if (!HeldComp) { return false; }

	FComponentQueryParams Params(SCENE_QUERY_STAT(InteractorHeldSweep), GetOwner());
	Params.AddIgnoredActor(HeldComp->GetOwner());
	
	TArray<FHitResult> Hits;
	GetWorld()->ComponentSweepMulti(Hits, HeldComp, Start, End, Rot, Params);

	for (const FHitResult& Hit : Hits)
	{
		if (!Hit.bBlockingHit || Hit.bStartPenetrating) { continue; }

		const FVector Dir = (End - Start).GetSafeNormal();
		OutLocation = Hit.Location - Dir * HeldSurfaceGap;
		return true;
	}

	return false;
}

UInteractableComponent* UInteractorComponent::DoTrace()
{
	if (!OwnerCamera.IsValid()) { return nullptr; }
	
	FVector StartTrace = OwnerCamera->GetComponentLocation();
	FVector EndTrace = StartTrace + OwnerCamera->GetForwardVector() * TraceDistance;
	
	FCollisionQueryParams Params = FCollisionQueryParams::DefaultQueryParam;
	Params.AddIgnoredActor(GetOwner());
	if (HeldActorComponent.IsValid())
	{
		Params.AddIgnoredActor(HeldActorComponent->GetOwner());
	}
	
	FHitResult HitResult;
	bool bHit = GetWorld()->SweepSingleByChannel(HitResult, StartTrace, EndTrace, FQuat::Identity, TraceChannel, FCollisionShape::MakeSphere(TraceRadius), Params);
	
	if (bShowDebugTrace)
	{
#if ENABLE_DRAW_DEBUG
		DrawDebugSphereTraceSingle(GetWorld(), StartTrace, EndTrace, TraceRadius, EDrawDebugTrace::ForOneFrame, bHit, HitResult, FLinearColor::Red, FLinearColor::Green, 5.0f);
#endif
	}
	
	if (!bHit) { return nullptr; }
	
	AActor* HitActor = HitResult.GetActor();
	if (!HitActor) { return nullptr; }
	
	if (UInteractableComponent* Interactable = HitActor->GetComponentByClass<UInteractableComponent>())
	{
		return CanFocused(Interactable) ? Interactable : nullptr;
	}
	
	return nullptr;
}

void UInteractorComponent::SetFocus(UInteractableComponent* NewFocus)
{
	if (FocusedActorComponent == NewFocus) { return; }
	
	if (FocusedActorComponent.IsValid())
	{
		FocusedActorComponent->NotifyUnfocused();
	}
	
	FocusedActorComponent = NewFocus;
	
	if (FocusedActorComponent.IsValid())
	{
		FocusedActorComponent->NotifyFocused();
	}
	
	OnFocusChanged.Broadcast(FocusedActorComponent.Get());
}

bool UInteractorComponent::CanFocused(UInteractableComponent* NewFocus)
{
	if (!IsValid(NewFocus)) { return false; }
	
	if (!NewFocus->bEnabled) { return false; }
	
	AActor* Owner = NewFocus->GetOwner();
	if (Owner->Implements<UInteractable>())
	{
		bool bPrimary = IInteractable::Execute_CanInteract(Owner, MakeContext(EInteractAction::Primary));
		bool bSecondary = IInteractable::Execute_CanInteract(Owner, MakeContext(EInteractAction::Secondary));
	
		return bPrimary || bSecondary;
	}
	else if (UGrabbableComponent* Grabbable = Cast<UGrabbableComponent>(NewFocus))
	{
		return Grabbable->bCanGrab;
	}
	
	return true;
}

FInteractionInfo UInteractorComponent::ExtractInfo(UInteractableComponent* NewFocus)
{
	FInteractionInfo Result;
	
	const bool bHolding = HeldActorComponent.IsValid();
	Result.bSecondaryInteraction = bHolding;

	if (!IsValid(NewFocus)) { return Result; }
	
	AActor* Owner = NewFocus->GetOwner();
	
	if (Owner->Implements<UInteractable>())
	{
		Result.Prompt = IInteractable::Execute_GetPrompt(Owner, MakeContext(EInteractAction::None));

		Result.bPrimaryInteraction = IInteractable::Execute_CanInteract(Owner, MakeContext(EInteractAction::Primary));
		Result.bSecondaryInteraction |= IInteractable::Execute_CanInteract(Owner, MakeContext(EInteractAction::Secondary));
	}
	else if (const UGrabbableComponent* Grabbable = Cast<UGrabbableComponent>(NewFocus))
	{
		Result.bPrimaryInteraction = Grabbable->bCanGrab && !bHolding;
	}

	if (Result.Prompt.IsEmpty())
	{
		Result.Prompt = NewFocus->DefaultPrompt;
	}

	return Result;
}

FInteractContext UInteractorComponent::MakeContext(EInteractAction Action)
{
	FInteractContext Out;
	
	Out.Action = Action;
	Out.HeldItem = HeldActorComponent.IsValid() ? HeldActorComponent.Get() : nullptr;
	Out.Interactor = this;
	
	return Out;
}
