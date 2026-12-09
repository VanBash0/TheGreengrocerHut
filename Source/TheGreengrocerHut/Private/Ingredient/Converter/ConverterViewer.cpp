#include "Ingredient/Converter/ConverterViewer.h"
#include "Ingredient/Converter/Actor/Base/ConverterBase.h"
#include "Ingredient/IngredientActor.h"
#include "Interaction/InteractorComponent.h"
#include "Interaction/GrabbableComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"

#include "Engine/EngineTypes.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AConverterViewer::AConverterViewer()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	CameraRoot = CreateDefaultSubobject<USceneComponent>(TEXT("CameraRoot"));
	CameraRoot->SetupAttachment(RootComponent);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraRoot);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetIntensity(0.0f);
	Light->SetVisibility(false);
	
	{
		CarryAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("CarryAnchor"));
		CarryAnchor->SetupAttachment(Camera);
		CarryAnchor->SetRelativeLocation(FVector(70.0, 0.0, -25.0));	
	}
}

void AConverterViewer::BeginPlay()
{
	Super::BeginPlay();

	Camera->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);

	//->MakeRuntimeSlots
	{
		for (const FConverterSlot& Slot : ConverterSlots)
		{
			if (!Slot.Converter) { continue; }

			Slot.Converter->OwnerViewer = this;
			Slot.Converter->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
		}	
	}
}

void AConverterViewer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	APlayerController* PC = ActivePC.Get();
	const bool bActive = PC && CurrentState == EConverterViewerState::Active;
	const bool bLightOn = PC && (CurrentState == EConverterViewerState::Entering || CurrentState == EConverterViewerState::Active);

	if (bActive)
	{
		UpdateFocusFromCursor();
		UpdateCameraRig(DeltaTime);
		UpdateLightTarget(PC);
	}
	else
	{
		ParallaxInput = FVector2D::ZeroVector;
	}

	UpdateParallax(DeltaTime);
	UpdateLight(DeltaTime, bLightOn);

	{
		if (CarryTween.IsActive()) { CarryTween.Tick(DeltaTime); }	
	}
	
	//NEED STOP TICK
	{
		if (CurrentState == EConverterViewerState::Inactive && LightIntensity <= 0.0f && ParallaxCurrent.IsNearlyZero(0.001) && !CarryTween.IsActive())
		{
			SetActorTickEnabled(false);
		}	
	}
}

void AConverterViewer::OnConverterEnter(AConverterBase* StartConverter)
{
	if (!IsValid(StartConverter)) { return; }
	if (CurrentState != EConverterViewerState::Inactive || ConverterSlots.IsEmpty()) { return; }

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PC) { return; }

	const int32 StartIndex = FindConverterSlotIndexByConverterActor(StartConverter);
	if (StartIndex == INDEX_NONE) { return; }
	
	SetFocusedIndex(StartIndex);
	SnapCameraToFocus();

	ActivePC = PC;
	PreviousViewTarget = PC->GetViewTarget();
	ActiveInteractor = PC->GetPawn() ? PC->GetPawn()->FindComponentByClass<UInteractorComponent>() : nullptr;

	CarriedIngredient.Reset();
	CarryTween.Cancel();
	
	bPendingExit = false;
	bSwitchArmed = false;
	ParallaxInput = FVector2D::ZeroVector;
	ParallaxCurrent = FVector2D::ZeroVector;
	InitLightAtFocus();

	StartConverter->OnEnterConverter();

	OnStartEntering();

	CurrentState = EConverterViewerState::Entering;
	SetActorTickEnabled(true);

	PC->SetViewTargetWithBlend(this, EnterBlendTime);

	if (EnterBlendTime > KINDA_SMALL_NUMBER)
	{
		GetWorldTimerManager().SetTimer(StateTimerHandle, this, &AConverterViewer::FinishEnter, EnterBlendTime, false);
	}
	else
	{
		FinishEnter();
	}
}

void AConverterViewer::EnterByIngredient(AIngredientActor* IngredientActor)
{
	if (!IsValid(IngredientActor) || CurrentState != EConverterViewerState::Inactive) { return; }

	const TArray<int32> Indices = FindConverterForIngredient(IngredientActor);
	if (Indices.IsEmpty()) { return; }

	AConverterBase* Target = ConverterSlots[Indices[0]].Converter;
	if (!IsValid(Target)) { return; }

	Target->EnterByIngredient(IngredientActor);
	OnConverterEnter(Target); 
}

bool AConverterViewer::CanExit() const
{
	const AConverterBase* Focused = GetFocusedConverter();
	return CurrentState == EConverterViewerState::Active && (!Focused || Focused->CanExitToAnotherConverter());
}

void AConverterViewer::LockIngredient(AIngredientActor* Ing, bool bLock)
{
	if (!IsValid(Ing) || !Ing->GrabbableComponent) { return; }
	Ing->GrabbableComponent->bCanGrab = !bLock;
}

void AConverterViewer::RequestExit()
{
	if (CurrentState == EConverterViewerState::Entering)
	{
		bPendingExit = true;
		return;
	}
	
	if (!CanExit()) { return; } 
	
	CurrentState = EConverterViewerState::Exiting;
	OnStartExiting();
	
	if (APlayerController* PC = ActivePC.Get())
	{
		AActor* Target = PreviousViewTarget.Get();
		if (!Target) { Target = PC->GetPawn(); }
		PC->SetViewTargetWithBlend(Target, ExitBlendTime);
	}

	if (ExitBlendTime > KINDA_SMALL_NUMBER)
	{
		GetWorldTimerManager().SetTimer(StateTimerHandle, this, &AConverterViewer::FinishExit, ExitBlendTime, false);
	}
	else
	{
		FinishExit();
	}
}

void AConverterViewer::FinishEnter()
{
	if (CurrentState != EConverterViewerState::Entering) { return; }

	CurrentState = EConverterViewerState::Active;

	if (bPendingExit)
	{
		bPendingExit = false;
		RequestExit();
	}
}

void AConverterViewer::FinishExit()
{
	if (CurrentState != EConverterViewerState::Exiting) { return; }

	CurrentState = EConverterViewerState::Inactive;

	for (const FConverterSlot& Slot : ConverterSlots)
	{
		if (Slot.Converter) { Slot.Converter->OnExitConverter(); }
	}

	OnFinishExiting();

	ActivePC.Reset();
	PreviousViewTarget.Reset();
	ActiveInteractor.Reset();
}

void AConverterViewer::ReturnIngredientToPlayer()
{
	AIngredientActor* Ing = CarriedIngredient.Get();
	CarriedIngredient.Reset();
	CarryTween.Cancel();

	if (!Ing)
	{
		for (const FConverterSlot& Slot : ConverterSlots)
		{
			if (Slot.Converter && Slot.Converter->HasIngredient())
			{
				Ing = Slot.Converter->TakeIngredient();
				break;
			}
		}
	}

	if (!IsValid(Ing)) { return; }

	FAttachTween::Detach(Ing);

	LockIngredient(Ing, true);
	
	UInteractorComponent* Interactor = ActiveInteractor.Get();
	UGrabbableComponent* Grabbable = Ing->FindComponentByClass<UGrabbableComponent>();
	if (Interactor && Grabbable)
	{
		Interactor->Grab(Grabbable);
	}
}

void AConverterViewer::TryAutoInsertCarried()
{
	if (CurrentState != EConverterViewerState::Active) { return; }

	AIngredientActor* Ing = CarriedIngredient.Get();
	AConverterBase* Target = GetFocusedConverter();
	if (!Ing || !IsValid(Target) || Target->HasIngredient() || !Target->CanAccept(Ing)) { return; }

	CarriedIngredient.Reset();
	CarryTween.Cancel();

	Target->EnterByIngredient(Ing);
	Target->OnEnterConverter();
}

const AConverterBase* AConverterViewer::FindConverterAtWorldPoint(const FVector& Point) const
{
	for (const FConverterSlot& Slot : ConverterSlots)
	{
		const UBoxComponent* Box = Slot.Converter ? Slot.Converter->ViewAreaCollision.Get() : nullptr;
		if (!Box) { continue; }

		const FVector Local = Box->GetComponentTransform().InverseTransformPosition(Point);
		const FVector Extent = Box->GetUnscaledBoxExtent();

		if (FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z)
		{
			return Slot.Converter;
		}
	}

	return nullptr;
}

void AConverterViewer::CarryIngredient(AIngredientActor* Ingredient)
{
	if (!IsValid(Ingredient)) { return; }

	LockIngredient(Ingredient, true);
	
	CarriedIngredient = Ingredient;
	CarryTween.Begin(Ingredient, CarryAnchor, CarryDuration, CarryArcHeight, CarryAnchor->GetComponentRotation().Quaternion());
	SetActorTickEnabled(true);
}

void AConverterViewer::SwitchFocusTo(int32 NewIndex)
{
	if (!ConverterSlots.IsValidIndex(NewIndex) || NewIndex == FocusedIndex) { return; }

	AConverterBase* Prev = GetFocusedConverter();
	if (Prev && Prev->HasIngredient() && !CarriedIngredient.IsValid())
	{
		CarryIngredient(Prev->TakeIngredient());
	}

	SetFocusedIndex(NewIndex);
	TryAutoInsertCarried(); 
}

TArray<int32> AConverterViewer::FindConverterForIngredient(const AIngredientActor* IngredientActor) const
{
	TArray<int32> Result;
	if (!IsValid(IngredientActor)) { return Result; }

	for (int32 i = 0; i < ConverterSlots.Num(); i++)
	{
		const AConverterBase* C = ConverterSlots[i].Converter;
		if (IsValid(C) && C->CanAccept(IngredientActor)) { Result.Add(i); }
	}
	return Result;
}

void AConverterViewer::SnapCameraToFocus()
{
	if (!ConverterSlots.IsValidIndex(FocusedIndex)) { return; }

	const FTransform& Pose = ConverterSlots[FocusedIndex].ViewTransform;

	RigLocation = Pose.GetLocation();
	RigRotation = Pose.GetRotation().GetNormalized();

	CameraRoot->SetRelativeLocationAndRotation(RigLocation, RigRotation);
}

void AConverterViewer::SetFocusedIndex(int32 NewIndex)
{
	if (!ConverterSlots.IsValidIndex(NewIndex) || NewIndex == FocusedIndex) { return; }

	AConverterBase* Previous = GetFocusedConverter();
	FocusedIndex = NewIndex;

	OnConverterChanged.Broadcast(Previous, GetFocusedConverter(), FocusedIndex);
}

int32 AConverterViewer::FindConverterSlotIndexByConverterActor(const AConverterBase* Converter) const
{
	if (!Converter) { return INDEX_NONE; }

	return ConverterSlots.IndexOfByPredicate([Converter](const FConverterSlot& Slot) { return Slot.Converter.Get() == Converter; });
}

AConverterBase* AConverterViewer::GetFocusedConverter() const
{
	return ConverterSlots.IsValidIndex(FocusedIndex) ? ConverterSlots[FocusedIndex].Converter.Get() : nullptr;
}

void AConverterViewer::UpdateFocusFromCursor()
{
	APlayerController* PC = ActivePC.Get();
	if (!PC) { return; }

	float MouseX = 0.0f;
	float MouseY = 0.0f;
	if (!PC->GetMousePosition(MouseX, MouseY)) { return; }

	const FVector2D Cursor(MouseX, MouseY);

	int32 NearestIndex = INDEX_NONE;
	float NearestDistance = TNumericLimits<float>::Max();

	float FocusedDistance = TNumericLimits<float>::Max();
	FBox2D FocusedRect(ForceInit);
	bool bHasFocusedRect = false;

	for (int32 i = 0; i < ConverterSlots.Num(); ++i)
	{
		FBox2D Rect(ForceInit);
		if (!GetConverterScreenRect(ConverterSlots[i].Converter, PC, Rect)) { continue; }

		const float Distance = DistanceToRect(Rect, Cursor);

		if (i == FocusedIndex)
		{
			FocusedDistance = Distance;
			FocusedRect = Rect;
			bHasFocusedRect = true;
		}

		if (Distance < NearestDistance)
		{
			NearestDistance = Distance;
			NearestIndex = i;
		}
	}

	if (!bHasFocusedRect) { return; }

	if (FocusedDistance <= 0.0f)
	{
		bSwitchArmed = true;
	}
	
	const AConverterBase* Current = GetFocusedConverter();
	const bool bCanLeave = !Current || Current->CanExitToAnotherConverter();

	if (bCanLeave
		&& (bSwitchArmed || !bRequireHoverBeforeSwitch)
		&& NearestIndex != INDEX_NONE
		&& NearestIndex != FocusedIndex
		&& NearestDistance + SwitchHysteresis < FocusedDistance)
	{
		SwitchFocusTo(NearestIndex);
	}

	const FVector2D Center = FocusedRect.GetCenter();
	const FVector2D Half = FocusedRect.GetExtent();

	ParallaxInput.X = FMath::Clamp((Cursor.X - Center.X) / FMath::Max(Half.X, 1.0), -1.0, 1.0);
	ParallaxInput.Y = FMath::Clamp((Cursor.Y - Center.Y) / FMath::Max(Half.Y, 1.0), -1.0, 1.0);
}

void AConverterViewer::UpdateCameraRig(float DeltaTime)
{
	if (!ConverterSlots.IsValidIndex(FocusedIndex)) { return; }

	const FTransform& Pose = ConverterSlots[FocusedIndex].ViewTransform;

	RigLocation = FMath::VInterpTo(RigLocation, Pose.GetLocation(), DeltaTime, CameraSwitchSpeed);
	RigRotation = FMath::QInterpTo(RigRotation, Pose.GetRotation().GetNormalized(), DeltaTime, CameraSwitchSpeed);

	CameraRoot->SetRelativeLocationAndRotation(RigLocation, RigRotation);
}

void AConverterViewer::UpdateParallax(float DeltaTime)
{
	ParallaxCurrent = FMath::Vector2DInterpTo(ParallaxCurrent, ParallaxInput, DeltaTime, ParallaxInterpSpeed);

	const FVector2D P(ParallaxCurrent.X * ParallaxSign.X, ParallaxCurrent.Y * ParallaxSign.Y);

	Camera->SetRelativeLocationAndRotation(
		FVector(0.0, P.X * ParallaxAmplitude.X, -P.Y * ParallaxAmplitude.Y),
		FRotator(-P.Y * ParallaxMaxAngle.Y, P.X * ParallaxMaxAngle.X, 0.0));
}

void AConverterViewer::InitLightAtFocus()
{
	const AConverterBase* Focused = GetFocusedConverter();

	LightTarget = (Focused ? Focused->GetActorLocation() : GetActorLocation()) + FVector::UpVector * LightSurfaceOffset;
	Light->SetWorldLocation(LightTarget);
}

void AConverterViewer::UpdateLightTarget(APlayerController* PC)
{
	FHitResult Hit;
	if (!PC->GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), false, Hit)) { return; }

	if (!FindConverterAtWorldPoint(Hit.ImpactPoint)) { return; }

	LightTarget = Hit.ImpactPoint + FVector::UpVector * LightSurfaceOffset;
}

void AConverterViewer::UpdateLight(float DeltaTime, bool bOn)
{
	if (bOn)
	{
		Light->SetWorldLocation(FMath::VInterpTo(Light->GetComponentLocation(), LightTarget, DeltaTime, LightFollowSpeed));
	}

	const float TargetIntensity = bOn ? LightMaxIntensity : 0.0f;
	LightIntensity = FMath::FInterpTo(LightIntensity, TargetIntensity, DeltaTime, LightFadeSpeed);

	if (TargetIntensity <= 0.0f && LightIntensity < 1.0f)
	{
		LightIntensity = 0.0f;
	}

	Light->SetIntensity(LightIntensity);

	const bool bShouldBeVisible = LightIntensity > 0.0f;
	if (Light->GetVisibleFlag() != bShouldBeVisible)
	{
		Light->SetVisibility(bShouldBeVisible);
	}
}

bool AConverterViewer::GetConverterScreenRect(const AConverterBase* Converter, APlayerController* PC, FBox2D& OutRect) const
{
	const UBoxComponent* Box = Converter ? Converter->ViewAreaCollision.Get() : nullptr;
	if (!Box) { return false; }

	const FTransform BoxTransform = Box->GetComponentTransform();
	const FVector Extent = Box->GetUnscaledBoxExtent();

	OutRect = FBox2D(ForceInit);

	int32 Projected = 0;
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector LocalCorner(
			(i & 1) ? Extent.X : -Extent.X,
			(i & 2) ? Extent.Y : -Extent.Y,
			(i & 4) ? Extent.Z : -Extent.Z);

		FVector2D Screen;
		if (UGameplayStatics::ProjectWorldToScreen(PC, BoxTransform.TransformPosition(LocalCorner), Screen, false))
		{
			OutRect += Screen;
			++Projected;
		}
	}

	return Projected == 8;
}

float AConverterViewer::DistanceToRect(const FBox2D& Rect, const FVector2D& Point)
{
	const double DX = FMath::Max3<double>(Rect.Min.X - Point.X, 0.0, Point.X - Rect.Max.X);
	const double DY = FMath::Max3<double>(Rect.Min.Y - Point.Y, 0.0, Point.Y - Rect.Max.Y);

	return static_cast<float>(FMath::Sqrt(DX * DX + DY * DY));
}