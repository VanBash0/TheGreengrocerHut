#include "Common/Viewer/ActorViewer.h"
#include "Common/Viewer/ViewerSlotActor.h"
#include "Interaction/InteractorComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/DataValidation.h"

AActorViewer::AActorViewer()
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
}

void AActorViewer::BeginPlay()
{
	Super::BeginPlay();
	
	Camera->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
	
	for (const auto& S : BindSlots)
	{
		if (!IsValid(S.SlotActor)) { continue; }
		
		IViewerSlotActor::Execute_SetViewer(S.SlotActor, this);
	}
	
	MakeRuntimeSlots();
}

void AActorViewer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	
	APlayerController* PC = ActivePC.Get();
	const bool bActive = PC && CurrentState == EViewerState::Active;
	const bool bLightOn = PC && (CurrentState == EViewerState::Entering || CurrentState == EViewerState::Active);

	if (bActive)
	{
		UpdateFocusFromCursor(PC);
		UpdateCameraRig(DeltaSeconds);
		UpdateLightTarget(PC);
	}
	else
	{
		ParallaxInput = FVector2D::ZeroVector;
	}

	UpdateParallax(DeltaSeconds);
	UpdateLight(DeltaSeconds, bLightOn);

	if (NeedStopTick()) { SetActorTickEnabled(false); }
	
	if (bPendingExit && CurrentState == EViewerState::Active && CanExit())
	{
		bPendingExit = false;
		RequestExit();
	}
}

void AActorViewer::SetFocusedIndex(int32 NewIndex)
{
	if (!BindSlots.IsValidIndex(NewIndex) || NewIndex == FocusedIndex) { return; }

	AActor* Previous = GetFocusedActor();
	FocusedIndex = NewIndex;

	OnSlotChanged.Broadcast(Previous, GetFocusedActor(), FocusedIndex);
}

bool AActorViewer::TryEnter(int32 StartIndex)
{
	if (!CanEnter() || !BindSlots.IsValidIndex(StartIndex)) { return false; }

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PC) { return false; }

	ActivePC = PC;
	PreviousViewTarget = PC->GetViewTarget();
	
	SetFocusedIndex(StartIndex);
	SnapCameraToFocus();

	bPendingExit = false;
	bSwitchArmed = false;
	ParallaxInput = ParallaxCurrent = FVector2D::ZeroVector;
	InitLightAtFocus();

	CurrentState = EViewerState::Entering;
	
	BeginEnter();
	NotifySlotsEnter();
	OnStartEntering(); 
	
	SetActorTickEnabled(true);
	PC->SetViewTargetWithBlend(this, EnterBlendTime);

	if (EnterBlendTime > KINDA_SMALL_NUMBER)
	{
		GetWorldTimerManager().SetTimer(StateTimerHandle, this, &AActorViewer::FinishEnter, EnterBlendTime, false);
	}
	else
	{
		FinishEnter();	
	}

	return true;
}

void AActorViewer::RequestExit()
{
	if (CurrentState == EViewerState::Entering)
	{
		bPendingExit = true;
		return;
	}
	
	if (!CanExit())
	{
		if (CurrentState == EViewerState::Active) { bPendingExit = true; }
		return;
	}
	
	BeginExit();
	
	CurrentState = EViewerState::Exiting;
	OnStartExiting();
	
	if (APlayerController* PC = ActivePC.Get())
	{
		AActor* Target = PreviousViewTarget.Get();
		if (!Target) { Target = PC->GetPawn(); }
		PC->SetViewTargetWithBlend(Target, ExitBlendTime);
	}

	if (ExitBlendTime > KINDA_SMALL_NUMBER)
	{
		GetWorldTimerManager().SetTimer(StateTimerHandle, this, &AActorViewer::FinishExit, ExitBlendTime, false);
	}
	else
	{
		FinishExit();
	}
}

void AActorViewer::BeginEnter()
{
	if (!ActivePC.IsValid()) { return; }
	
	ActiveInteractor = ActivePC->GetPawn() ? ActivePC->GetPawn()->FindComponentByClass<UInteractorComponent>() : nullptr;
	if (!ActiveInteractor.IsValid()) { return; }
	
	ActiveInteractor->OnAction.AddUniqueDynamic(this, &AActorViewer::HandlePlayerAction);
}

void AActorViewer::BeginExit()
{
	if (!ActiveInteractor.IsValid()) { return; }
	
	ActiveInteractor->OnAction.RemoveDynamic(this, &AActorViewer::HandlePlayerAction);
}

void AActorViewer::NotifySlotsEnter()
{
	AActor* Slot = GetFocusedActor();
	if (!IsValid(Slot)) { return; }
	
	IViewerSlotActor::Execute_OnViewerEnter(Slot);
}

void AActorViewer::NotifySlotsExit()
{
	for (const auto& Slot : BindSlots)
	{
		if (!IsValid(Slot.SlotActor)) { continue; }
		
		IViewerSlotActor::Execute_OnViewerExit(Slot.SlotActor);
	}
}

void AActorViewer::FinishEnter()
{
	if (CurrentState != EViewerState::Entering) { return; }

	CurrentState = EViewerState::Active;

	if (bPendingExit)
	{
		bPendingExit = false;
		RequestExit();
	}
}

void AActorViewer::FinishExit()
{
	if (CurrentState != EViewerState::Exiting) { return; }

	CurrentState = EViewerState::Inactive;

	NotifySlotsExit();
	OnFinishExiting();

	ActivePC.Reset();
	PreviousViewTarget.Reset();
	ActiveInteractor.Reset();
}

void AActorViewer::HandlePlayerAction(FInteractContext& Context)
{
	if (Context.Action == EInteractAction::Secondary)
	{
		RequestExit();
	}
}

void AActorViewer::SnapCameraToFocus()
{
	if (!BindSlots.IsValidIndex(FocusedIndex)) { return; }

	const FTransform Pose = GetSlotViewTransform(FocusedIndex);

	RigLocation = Pose.GetLocation();
	RigRotation = Pose.GetRotation().GetNormalized();

	CameraRoot->SetRelativeLocationAndRotation(RigLocation, RigRotation);
}

FTransform AActorViewer::GetSlotViewTransform(int32 SlotIndex) const
{
	return BindSlots.IsValidIndex(SlotIndex) ? BindSlots[SlotIndex].ViewTransform : FTransform::Identity;
}

void AActorViewer::UpdateFocusFromCursor(APlayerController* PC)
{
	float MouseX = 0.0f;
	float MouseY = 0.0f;
	if (!PC->GetMousePosition(MouseX, MouseY)) { return; }
	
	int32 NewIndex = INDEX_NONE;
	FBox2D FocusedRect(ForceInit);
	
	if (NeedSwitchFocus(PC, FocusedRect, NewIndex))
	{
		SetFocusedIndex(NewIndex);
	}
	
	if (FocusedRect.bIsValid)
	{
		const FVector2D Center = FocusedRect.GetCenter();
		const FVector2D Half = FocusedRect.GetExtent();

		ParallaxInput.X = FMath::Clamp((MouseX - Center.X) / FMath::Max(Half.X, 1.0), -1.0, 1.0);
		ParallaxInput.Y = FMath::Clamp((MouseY - Center.Y) / FMath::Max(Half.Y, 1.0), -1.0, 1.0);
	}
}

bool AActorViewer::NeedSwitchFocus(APlayerController* PC, FBox2D& FocusedRect, int32& OutIndex)
{
	OutIndex = INDEX_NONE;
	
	float MouseX = 0.0f;
	float MouseY = 0.0f;
	if (!PC->GetMousePosition(MouseX, MouseY)) { return false; }
	
	const FVector2D Cursor(MouseX, MouseY);

	int32 NearestIndex = INDEX_NONE;
	float NearestDistance = TNumericLimits<float>::Max();

	float FocusedDistance = TNumericLimits<float>::Max();
	bool bHasFocusedRect = false;

	for (int32 i = 0; i < BindSlots.Num(); ++i)
	{
		FBox2D Rect(ForceInit);
		if (!GetActorScreenRect(i, PC, Rect)) { continue; }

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

	if (!bHasFocusedRect) { return false; }

	if (FocusedDistance <= 0.0f)
	{
		bSwitchArmed = true;
	}
	
	OutIndex = NearestIndex;

	return (bSwitchArmed || !bRequireHoverBeforeSwitch)
			&& NearestIndex != INDEX_NONE
			&& NearestIndex != FocusedIndex
			&& NearestDistance + SwitchHysteresis < FocusedDistance;
}

void AActorViewer::UpdateCameraRig(float DeltaTime)
{
	if (!BindSlots.IsValidIndex(FocusedIndex)) { return; }

	const FTransform Pose = GetSlotViewTransform(FocusedIndex);

	RigLocation = FMath::VInterpTo(RigLocation, Pose.GetLocation(), DeltaTime, CameraSwitchSpeed);
	RigRotation = FMath::QInterpTo(RigRotation, Pose.GetRotation().GetNormalized(), DeltaTime, CameraSwitchSpeed);

	CameraRoot->SetRelativeLocationAndRotation(RigLocation, RigRotation);
}

void AActorViewer::UpdateParallax(float DeltaTime)
{
	ParallaxCurrent = FMath::Vector2DInterpTo(ParallaxCurrent, ParallaxInput, DeltaTime, ParallaxInterpSpeed);

	ParallaxScaleCurrent = FMath::FInterpTo(ParallaxScaleCurrent, GetParallaxScale(), DeltaTime, ParallaxInterpSpeed);

	ParallaxCurrent = FMath::Vector2DInterpTo(ParallaxCurrent, ParallaxInput, DeltaTime, ParallaxInterpSpeed);
	const FVector2D P(ParallaxCurrent.X * ParallaxSign.X * ParallaxScaleCurrent,
					  ParallaxCurrent.Y * ParallaxSign.Y * ParallaxScaleCurrent);

	Camera->SetRelativeLocationAndRotation(
		FVector(0.0, P.X * ParallaxAmplitude.X, -P.Y * ParallaxAmplitude.Y),
		FRotator(-P.Y * ParallaxMaxAngle.Y, P.X * ParallaxMaxAngle.X, 0.0));
}

void AActorViewer::InitLightAtFocus()
{
	const AActor* Focused = GetFocusedActor();

	LightTarget = (Focused ? Focused->GetActorLocation() : GetActorLocation()) + FVector::UpVector * LightSurfaceOffset;
	Light->SetWorldLocation(LightTarget);
}

void AActorViewer::UpdateLightTarget(APlayerController* PC)
{
	FHitResult Hit;
	if (!PC->GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), false, Hit)) { return; }

	if (!FindActorAtWorldPoint(Hit.ImpactPoint)) { return; }

	LightTarget = Hit.ImpactPoint + FVector::UpVector * LightSurfaceOffset;
}

void AActorViewer::UpdateLight(float DeltaTime, bool bOn)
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

bool AActorViewer::GetActorScreenRect(const int32 SlotIndex, APlayerController* PC, FBox2D& OutRect) const
{
	if (!BindSlots.IsValidIndex(SlotIndex) || !IsValid(BindSlots[SlotIndex].SlotActor)) { return false; }
	
	const UBoxComponent* Box = IViewerSlotActor::Execute_ViewZone(BindSlots[SlotIndex].SlotActor);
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

float AActorViewer::DistanceToRect(const FBox2D& Rect, const FVector2D& Point)
{
	const double DX = FMath::Max3<double>(Rect.Min.X - Point.X, 0.0, Point.X - Rect.Max.X);
	const double DY = FMath::Max3<double>(Rect.Min.Y - Point.Y, 0.0, Point.Y - Rect.Max.Y);

	return static_cast<float>(FMath::Sqrt(DX * DX + DY * DY));
}

const AActor* AActorViewer::FindActorAtWorldPoint(const FVector& Point) const
{
	for (int32 i = 0; i < BindSlots.Num(); i++)
	{
		if (!IsValid(BindSlots[i].SlotActor)) { continue; }
		
		const UBoxComponent* Box = IViewerSlotActor::Execute_ViewZone(BindSlots[i].SlotActor);
		if (!Box) { continue; }
		
		const FVector Local = Box->GetComponentTransform().InverseTransformPosition(Point);
		const FVector Extent = Box->GetUnscaledBoxExtent();

		if (FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z)
		{
			return BindSlots[i].SlotActor;
		}
	}

	return nullptr;
}

bool AActorViewer::NeedStopTick() const
{
	return CurrentState == EViewerState::Inactive && LightIntensity <= 0.0f && ParallaxCurrent.IsNearlyZero(0.001);
}

#if WITH_EDITOR
EDataValidationResult AActorViewer::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	for (int32 i = 0; i < BindSlots.Num(); ++i)
	{
		const AActor* Actor = BindSlots[i].SlotActor;

		if (!IsValid(Actor))
		{
			Context.AddError(FText::Format(
				NSLOCTEXT("ActorViewer", "MissingSlotActor", "Bind slot {0} has no valid SlotActor"), FText::AsNumber(i)));

			Result = EDataValidationResult::Invalid;
			continue;
		}

		if (!Actor->Implements<UViewerSlotActor>())
		{
			Context.AddError(FText::Format(
				NSLOCTEXT("ActorViewer", "InvalidBindSlot", "Bind slot {0}: Actor does not implement IViewerSlotActor"), FText::AsNumber(i)));

			Result = EDataValidationResult::Invalid;
		}
	}

	return Result;
}
#endif

#if WITH_EDITOR
#include "Editor.h"
#include "EditorViewportClient.h"
#include "LevelEditorViewport.h"

static FLevelEditorViewportClient* GetActiveLevelViewport()
{
	if (!GEditor) { return nullptr; }
	FViewport* Active = GEditor->GetActiveViewport();
	for (FLevelEditorViewportClient* C : GEditor->GetLevelViewportClients())
	{
		if (C && C->Viewport == Active) { return C; }
	}
	for (FLevelEditorViewportClient* C : GEditor->GetLevelViewportClients())
	{
		if (C && C->IsPerspective()) { return C; }
	}
	return nullptr;
}

void AActorViewer::CaptureViewFromEditorCamera()
{
	if (!BindSlots.IsValidIndex(CaptureSlotIndex))
	{
		UE_LOG(LogTemp, Warning, TEXT("CaptureSlotIndex %d is out of range"), CaptureSlotIndex);
		return;
	}

	FLevelEditorViewportClient* VC = GetActiveLevelViewport();
	if (!VC) { return; }

	const FTransform World(VC->GetViewRotation().Quaternion(), VC->GetViewLocation());

	Modify();
	BindSlots[CaptureSlotIndex].ViewTransform = World.GetRelativeTransform(GetRootComponent()->GetComponentTransform());

	MarkPackageDirty();
}

void AActorViewer::PreviewSlotInEditorCamera()
{
	if (!BindSlots.IsValidIndex(CaptureSlotIndex)) { return; }

	FLevelEditorViewportClient* VC = GetActiveLevelViewport();
	if (!VC) { return; }

	const FTransform World = BindSlots[CaptureSlotIndex].ViewTransform * GetRootComponent()->GetComponentTransform();
	VC->SetViewLocation(World.GetLocation());
	VC->SetViewRotation(World.Rotator());
	VC->Invalidate();
}
#endif