#include "Interaction/GrabbableComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Kismet/GameplayStatics.h"

UGrabbableComponent::UGrabbableComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UGrabbableComponent::BeginPlay()
{
	Super::BeginPlay();
	
	AActor* Owner = GetOwner();
	if (!Owner) { return; }
	
	OwnerRoot = Cast<UPrimitiveComponent>(Owner->GetRootComponent());
	if (!ensureMsgf(OwnerRoot.IsValid(), TEXT("%s: root is not a primitive, move the mesh to root"), *GetNameSafe(GetOwner()))) { return; }
	
	OwnerRoot->SetNotifyRigidBodyCollision(true);
	OwnerRoot->OnComponentHit.AddDynamic(this, &UGrabbableComponent::OnHit);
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
	OnHeldChanged.Broadcast(false);
}

void UGrabbableComponent::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (!IsValid(HitSound)) { return; }
	
	double CurrentTime = GetWorld()->GetTimeSeconds();
	if (CurrentTime - LastHitSoundTime < (double)MinTimeBetweenHitSound) { return; }
	
	float Velocity = (float)NormalImpulse.Length() / FMath::Max(HitComponent->GetMass(), 0.01f);
	if (Velocity < HitSoundVelocityRange.Min) { return; }
	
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
	
	TArray<FOverlapResult> Results;
	
	FComponentQueryParams Params = {};
	Params.AddIgnoredActor(OwnerRoot->GetOwner());
	
	FCollisionObjectQueryParams CParams = FCollisionObjectQueryParams(ECC_Pawn);
	
	GetWorld()->ComponentOverlapMulti(Results, OwnerRoot.Get(), OwnerRoot->GetComponentLocation(), OwnerRoot->GetComponentRotation(), Params, CParams);
	
	if (!Results.IsEmpty()) { return; }
		
	OwnerRoot->SetCollisionResponseToChannel(ECC_Pawn, PreviousResponse);
	OwnerRoot->CanCharacterStepUpOn = PreviousCanStepOn;
	OwnerRoot->SetAllUseCCD(bPreviousUseCCD);
	
	GetWorld()->GetTimerManager().ClearTimer(CollisionIgnoreTimer);
}
