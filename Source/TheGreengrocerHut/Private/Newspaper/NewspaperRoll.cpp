#include "Newspaper/NewspaperRoll.h"

#include "Blueprint/UserWidget.h"
#include "Components/WidgetComponent.h"
#include "Engine/TextureRenderTarget2D.h"

#include "Interaction/GrabbableComponent.h"
#include "Interaction/InteractorComponent.h"
#include "Interaction/InteractableComponent.h"

#include "Managers/Loop/GameLoop.h"

ANewspaperRoll::ANewspaperRoll()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	WidgetCom = CreateDefaultSubobject<UWidgetComponent>(TEXT("Front"));
	WidgetCom->SetupAttachment(RootComponent);
	WidgetCom->SetWidgetSpace(EWidgetSpace::World);
	WidgetCom->SetRenderInMainPass(false);
	WidgetCom->SetVisibility(false);
	WidgetCom->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	
	Interactable = CreateDefaultSubobject<UInteractableComponent>(TEXT("Interactable"));
	
	ExitMark = CreateDefaultSubobject<UChildActorComponent>(TEXT("ExitMark"));
	ExitMark->SetupAttachment(RootComponent, TEXT("Exit"));
	
	OpenCurve.EditorCurveData.AddKey(0.0f, 0.0f);
	OpenCurve.EditorCurveData.AddKey(0.3f, 0.8f);
	OpenCurve.EditorCurveData.AddKey(0.6f, 1.0f);
}

void ANewspaperRoll::BeginPlay()
{
	Super::BeginPlay();

	if (NewspaperMaterials.Num() > 0)
	{
		if (USkeletalMeshComponent* Mesh = GetSkeletalMeshComponent())
		{
			int32 materialIndex = FMath::RandHelper(NewspaperMaterials.Num());
			MID_Newspaper = Mesh->CreateDynamicMaterialInstance(0, NewspaperMaterials[materialIndex]);
		}
	}

	if (WidgetCom && NewspaperWidgetClass)
	{
		if (UUserWidget* RightWidget = CreateWidget<UUserWidget>(GetWorld(), NewspaperWidgetClass))
		{
			WidgetCom->SetWidget(RightWidget);
			WidgetCom->SetVisibility(true);
		}
	}

	GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
				{
					if (MID_Newspaper && WidgetCom)
					{
						MID_Newspaper->SetTextureParameterValue(TEXT("FrontSide"), WidgetCom->GetRenderTarget());
					}

					WidgetCom->SetVisibility(false);
				}));
		}));
}

void ANewspaperRoll::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	
	if (!bIsAnimating) 	{ return; }
	
	if (bInNewspaper)
	{
		
	}
	else
	{
		TickOpenAnimation(DeltaSeconds);
	}
}

bool ANewspaperRoll::CanInteract_Implementation(const FInteractContext& Context) const
{
	return !IsValid(Context.HeldItem) && Context.Action == EInteractAction::Primary && !bInNewspaper;
}

void ANewspaperRoll::Interact_Implementation(const FInteractContext& Context)
{
	if (bInNewspaper) { return; }
	
	Interactor = Context.Interactor;
	
	StartOpenAnimation();
}

void ANewspaperRoll::DetectWallAndSetLocation()
{
	if (!Interactor.IsValid()) { return; }
	
	AActor* InteractorOwner = Interactor->GetOwner();
	FVector Forward = InteractorOwner->GetActorForwardVector();
	
	AttachToComponent(Interactor.Get(), FAttachmentTransformRules::KeepWorldTransform);
	
	FVector StartTrace = Interactor->GetComponentLocation() + 30.0f * FVector::UpVector;
	FVector EndTrace = StartTrace + Forward * TraceDistance;
	
	const FCollisionShape SphereShape = FCollisionShape::MakeSphere(TraceRadius);
	
	FCollisionQueryParams QueryParams;
	QueryParams.bTraceComplex = false;
	QueryParams.AddIgnoredActor(this);
	
	FHitResult OutHit;
	const bool bHit = GetWorld()->SweepSingleByChannel(OutHit, StartTrace, EndTrace, FQuat::Identity, ECC_Visibility, SphereShape, QueryParams);
	if (!bHit) { return; }
	
	const float DeltaDistance = FMath::Clamp(TraceDistance - OutHit.Distance, 0, TraceDistance); 
	
	FVector NewLocation = InteractorOwner->GetActorLocation() - Forward * DeltaDistance;
	
	InteractorOwner->SetActorLocation(NewLocation);
}

void ANewspaperRoll::StartOpenAnimation()
{
	if (bInNewspaper || bIsAnimating || !Interactor.IsValid()) { return; }
	
	AActor* InteractorOwner = Interactor->GetOwner();

	APlayerController* PC = nullptr;
	if (APawn* Pawn = Cast<APawn>(InteractorOwner))
	{
		PC = Cast<APlayerController>(Pawn->GetController());
		if (!IsValid(PC)) { return; }
	}
	
	DetectWallAndSetLocation();
	
	OpenTransform = RootComponent->GetRelativeTransform();
	InitialControlRotation = PC->GetControlRotation();
	
	OpenStartTime = GetWorld()->GetTimeSeconds();
	bIsAnimating  = true;
	
	OnOpenStart();
	
	SetActorTickEnabled(true);
}

void ANewspaperRoll::TickOpenAnimation(float DeltaTime)
{
	const float Elapsed  = GetWorld()->GetTimeSeconds() - OpenStartTime;
	const float RawAlpha = FMath::Clamp(Elapsed / OpenDuration, 0.f, 1.f);

	const FRichCurve* Curve = OpenCurve.GetRichCurveConst();
	const float Alpha = Curve ? Curve->Eval(RawAlpha) : RawAlpha;
	
	FTransform NewTransform;
	NewTransform.Blend(OpenTransform, OpenTargetTransform, Alpha);
	RootComponent->SetRelativeTransform(NewTransform);
	
	if (APawn* Pawn = Cast<APawn>(Interactor->GetOwner()))
	{
		if (APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
		{
			FRotator TargetCR = InitialControlRotation;
			TargetCR.Pitch = 0.0f;

			const FRotator NewCR = FQuat::Slerp(InitialControlRotation.Quaternion(), TargetCR.Quaternion(), Alpha).Rotator();

			PC->SetControlRotation(NewCR);	
		}
	}
	
	if (!bOpenBroadcasted && Elapsed >= OpenMeshAnimDelay)
	{
		bOpenBroadcasted = true;
		OnNewspaperOpen.Broadcast();
	}
	
	if (Elapsed > OpenMarkAnimDelay)
	{
		if (!bMarkVisibly) { ExitMark->SetVisibility(true); }
		
		const float MarkAlpha = (Elapsed - OpenMarkAnimDelay) / (OpenDuration - OpenMarkAnimDelay);
	
		ExitMark->SetRelativeScale3D(MarkAlpha * FVector::OneVector);
	}
	
	if (RawAlpha >= 1.0f) { FinishOpenAnimation(); }
}

void ANewspaperRoll::FinishOpenAnimation()
{
	if (!bIsAnimating || bInNewspaper) { return; }
	
	SetActorTickEnabled(false);
	
	bIsAnimating = false;
	bInNewspaper = true;
}

// void ANewspaperRoll::OnNewspaperClosed()
// {
// 	UGameLoop* Loop = GetWorld()->GetSubsystem<UGameLoop>();
// 	if (!IsValid(Loop)) { return; }
// 	
// 	Loop->SetNewState(EGameState::SpawnClient);
// 	
// 	GetWorld()->DestroyActor(this);
// }
