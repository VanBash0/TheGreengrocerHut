#include "Interaction/GrabbableComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/OverlapResult.h"

UGrabbableComponent::UGrabbableComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UGrabbableComponent::OnRegister()
{
	Super::OnRegister();
	
	AActor* Owner = GetOwner();
	if (!Owner) { return; }
	
	UStaticMeshComponent* Mesh = Owner->FindComponentByClass<UStaticMeshComponent>();
	if (!Mesh) { return; }
	
	Mesh->SetCollisionProfileName(TEXT("GrabbaleItem"));
	Mesh->SetSimulatePhysics(true);
}

void UGrabbableComponent::BeginPlay()
{
	Super::BeginPlay();
	
	AActor* Owner = GetOwner();
	if (!Owner) { return; }
	
	OwnerRoot = Cast<UPrimitiveComponent>(Owner->GetRootComponent());
	if (!ensureMsgf(OwnerRoot.IsValid(), TEXT("%s: root is not a primitive, move the mesh to root"), *GetNameSafe(GetOwner()))) { return; }
	
	DefaultScale = OwnerRoot->GetComponentScale();
	
	OwnerRoot->SetNotifyRigidBodyCollision(true);
	OwnerRoot->OnComponentHit.AddDynamic(this, &UGrabbableComponent::OnHit);
}

void UGrabbableComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!OwnerRoot.IsValid())
	{
		SetComponentTickEnabled(false);
		return;
	}

	ScaleAnimProgress = FMath::FInterpConstantTo(ScaleAnimProgress, TargetScale, DeltaTime, 1.0f / FMath::Max(ScaleAnimDuration, 0.01f));
	float SmoothScale = FMath::SmoothStep(0.0f, 1.0f, ScaleAnimProgress);
	
	FVector ResultScale = FMath::Lerp(DefaultScale, DefaultScale * HeldScale, SmoothScale);
	OwnerRoot->GetOwner()->SetActorScale3D(ResultScale);
	
	if (FMath::Abs(ScaleAnimProgress - TargetScale) < 0.001f)
	{
		SetComponentTickEnabled(false);
	}
}

void UGrabbableComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(CollisionIgnoreTimer);	
	}
	
	Super::EndPlay(EndPlayReason);
}

FVector UGrabbableComponent::GetGrabWorldLocation() const
{
	if (!OwnerRoot.IsValid()) { return FVector::Zero(); }
	return OwnerRoot->GetComponentTransform().TransformPosition(LocalGrabOffset);
}

bool UGrabbableComponent::PrepareForGrab()
{
	if (!bCanGrab || bHeld || !OwnerRoot.IsValid()) { return false; }
	
	if (!ensureMsgf(OwnerRoot->IsSimulatingPhysics(), TEXT("%s: root does not simulate physics"), *GetNameSafe(GetOwner()))) { return false; }
	OwnerRoot->WakeAllRigidBodies();
	
	GetWorld()->GetTimerManager().ClearTimer(CollisionIgnoreTimer);
	
	PreviousResponse = OwnerRoot->GetCollisionResponseToChannel(ECC_Pawn);
	PreviousCanStepOn = OwnerRoot->CanCharacterStepUpOn;
	bPreviousUseCCD = OwnerRoot->BodyInstance.bUseCCD;
	
	OwnerRoot->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	OwnerRoot->CanCharacterStepUpOn = ECanBeCharacterBase::ECB_No;
	OwnerRoot->SetAllUseCCD(true);
	
	bHeld = true;
	
	StartScaleAnim();
	
	OnHeldChanged.Broadcast(true);
	
	return true;
}

void UGrabbableComponent::RestoreAfterDrop()
{
	if (!bHeld || !OwnerRoot.IsValid()) { return; }
	
	GetWorld()->GetTimerManager().SetTimer(CollisionIgnoreTimer, this, &UGrabbableComponent::CheckCollisionAfterDrop, 0.1f, true);
	
	OwnerRoot->SetPhysicsLinearVelocity(OwnerRoot->GetPhysicsLinearVelocity().GetClampedToMaxSize(MaxLinearVelocity));
	OwnerRoot->SetPhysicsAngularVelocityInDegrees(OwnerRoot->GetPhysicsAngularVelocityInDegrees().GetClampedToMaxSize(MaxAngularVelocity));
	
	bHeld = false;

	LiftForRegrow();
	StartScaleAnim();

	OnHeldChanged.Broadcast(false);
}

void UGrabbableComponent::LiftForRegrow()
{
	const float CurrentZ = OwnerRoot->GetComponentScale().Z;
	if (CurrentZ <= KINDA_SMALL_NUMBER) { return; }

	const float Growth = DefaultScale.Z / CurrentZ;
	if (Growth <= 1.0f + KINDA_SMALL_NUMBER) { return; }

	const FBoxSphereBounds& Bounds = OwnerRoot->Bounds;
	const FVector Pivot = OwnerRoot->GetComponentLocation();
	const double BottomZ = Bounds.Origin.Z - Bounds.BoxExtent.Z;
	const double TopZ = Bounds.Origin.Z + Bounds.BoxExtent.Z;
	
	double Lift = (Pivot.Z - BottomZ) * (Growth - 1.0f);
	if (Lift <= 0.0) { return; }
	
	const double NewTopZ = Pivot.Z + Lift + (TopZ - Pivot.Z) * Growth;
	const FVector TraceStart(Bounds.Origin.X, Bounds.Origin.Y, TopZ);
	const FVector TraceEnd(Bounds.Origin.X, Bounds.Origin.Y, NewTopZ);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GrabbableRegrow), false, GetOwner());
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, Params))
	{
		Lift = FMath::Max(0.0, Lift - (NewTopZ - Hit.ImpactPoint.Z));
	}

	OwnerRoot->SetWorldLocation(Pivot + FVector(0.0, 0.0, Lift), false, nullptr, ETeleportType::TeleportPhysics);
}

void UGrabbableComponent::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (!IsValid(HitSound)) { return; }
	
	const float MinInterval = bHeld ? HeldMinTimeBetweenHitSound : MinTimeBetweenHitSound;
	const float MinVelocity = bHeld ? FMath::Max(HeldHitSoundMinVelocity, HitSoundVelocityRange.Min) : HitSoundVelocityRange.Min;

	double CurrentTime = GetWorld()->GetTimeSeconds();
	if (CurrentTime - LastHitSoundTime < (double)MinInterval) { return; }

	float Velocity = (float)NormalImpulse.Length() / FMath::Max(HitComponent->GetMass(), 0.01f);
	if (Velocity < MinVelocity) { return; }
	
	LastHitSoundTime = CurrentTime;
	
	float Volume = FMath::GetMappedRangeValueClamped(FVector2f(HitSoundVelocityRange.Min, HitSoundVelocityRange.Max), FVector2f(0.0f, 1.0f), Velocity);
	
	UGameplayStatics::PlaySoundAtLocation(GetWorld(), HitSound, Hit.ImpactPoint, FRotator::ZeroRotator, Volume);
}

void UGrabbableComponent::CheckCollisionAfterDrop()
{
	if (!OwnerRoot.IsValid())
	{
		GetWorld()->GetTimerManager().ClearTimer(CollisionIgnoreTimer);
		return;
	}
	
	FComponentQueryParams Params = {};
	Params.AddIgnoredActor(OwnerRoot->GetOwner());
	
	FCollisionObjectQueryParams CParams = FCollisionObjectQueryParams(ECC_Pawn);
	
	TArray<FOverlapResult> Results = {};
	GetWorld()->ComponentOverlapMulti(Results, OwnerRoot.Get(), OwnerRoot->GetComponentLocation(), OwnerRoot->GetComponentRotation(), Params, CParams);
	
	if (!Results.IsEmpty()) { return; }
		
	OwnerRoot->SetCollisionResponseToChannel(ECC_Pawn, PreviousResponse);
	OwnerRoot->CanCharacterStepUpOn = PreviousCanStepOn;
	OwnerRoot->SetAllUseCCD(bPreviousUseCCD);
	
	GetWorld()->GetTimerManager().ClearTimer(CollisionIgnoreTimer);
}

void UGrabbableComponent::StartScaleAnim()
{
	TargetScale = bHeld ? 1.0f : 0.0f;
	
	SetComponentTickEnabled(true);
}
