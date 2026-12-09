#include "Book/BookViewer.h"
#include "Book/Actors/Book.h"

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"

#include "Engine/EngineTypes.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Book/Data/BookData.h"

ABookViewer::ABookViewer()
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

void ABookViewer::BeginPlay()
{
	Super::BeginPlay();

	for (FBookSlot& Slot : BookSlots)
	{
		if (!Slot.Book) { continue; }

		const UCameraComponent* BookCamera = Slot.Book->FindComponentByClass<UCameraComponent>();
		if (!BookCamera) { continue; }

		Slot.ViewTransfrom = BookCamera->GetComponentTransform().GetRelativeTransform(Root->GetComponentTransform());
	}

	Camera->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);

	for (const FBookSlot& Slot : BookSlots)
	{
		if (!Slot.Book) { continue; }

		Slot.Book->OwnerViewer = this;
		Slot.Book->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
	}
}

void ABookViewer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	APlayerController* PC = ActivePC.Get();
	const bool bActive = PC && CurrentState == EBookViewerState::Active;
	const bool bLightOn = PC && (CurrentState == EBookViewerState::Entering || CurrentState == EBookViewerState::Active);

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

	if (CurrentState == EBookViewerState::Inactive && LightIntensity <= 0.0f && ParallaxCurrent.IsNearlyZero(0.001))
	{
		SetActorTickEnabled(false);
	}
}

ABook* ABookViewer::GetBookByData(const UBookData* BookData)
{
	for (const auto& Slot : BookSlots)
	{
		if (!IsValid(Slot.Book)) { continue; }
		
		if (Slot.Book->BookData == BookData)
		{
			return Slot.Book;
		}
	}
	
	return nullptr;
}

bool ABookViewer::TryEnter(ABook* StartBook)
{
	if (CurrentState != EBookViewerState::Inactive || BookSlots.IsEmpty()) { return false; }

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PC) { return false; }

	const int32 StartIndex = FindBookSlotIndexByBookActor(StartBook);
	if (StartIndex != INDEX_NONE)
	{
		SetFocusedIndex(StartIndex);
	}
	else if (!BookSlots.IsValidIndex(FocusedIndex))
	{
		SetFocusedIndex(0);
	}

	SnapCameraToFocus();

	ActivePC = PC;
	PreviousViewTarget = PC->GetViewTarget();

	bPendingExit = false;
	bSwitchArmed = false;

	ParallaxInput = FVector2D::ZeroVector;
	ParallaxCurrent = FVector2D::ZeroVector;
	InitLightAtFocus();

	for (const auto& slot : BookSlots)
	{
		if (!slot.Book) { continue; }
		slot.Book->OnOpenBook();
	}

	OnStartEntering();

	CurrentState = EBookViewerState::Entering;
	SetActorTickEnabled(true);

	PC->SetViewTargetWithBlend(this, EnterBlendTime);

	if (EnterBlendTime > KINDA_SMALL_NUMBER)
	{
		GetWorldTimerManager().SetTimer(StateTimerHandle, this, &ABookViewer::FinishEnter, EnterBlendTime, false);
	}
	else
	{
		FinishEnter();
	}

	return true;
}

void ABookViewer::FinishEnter()
{
	if (CurrentState != EBookViewerState::Entering) { return; }

	CurrentState = EBookViewerState::Active;

	if (bPendingExit)
	{
		bPendingExit = false;
		TryExit();
	}
}

bool ABookViewer::TryExit()
{
	if (CurrentState == EBookViewerState::Entering)
	{
		bPendingExit = true;
		return true;
	}

	if (CurrentState != EBookViewerState::Active) { return false; }

	CurrentState = EBookViewerState::Exiting;

	if (APlayerController* PC = ActivePC.Get())
	{
		AActor* Target = PreviousViewTarget.Get();
		if (!Target)
		{
			Target = PC->GetPawn();
		}

		PC->SetViewTargetWithBlend(Target, ExitBlendTime);
	}

	if (ExitBlendTime > KINDA_SMALL_NUMBER)
	{
		GetWorldTimerManager().SetTimer(StateTimerHandle, this, &ABookViewer::FinishExit, ExitBlendTime, false);
	}
	else
	{
		FinishExit();
	}

	return true;
}

void ABookViewer::FinishExit()
{
	if (CurrentState != EBookViewerState::Exiting) { return; }

	CurrentState = EBookViewerState::Inactive;

	for (const auto& slot : BookSlots)
	{
		if (!slot.Book) { continue; }
		slot.Book->OnCloseBook();
	}

	OnFinishExiting();

	ActivePC.Reset();
	PreviousViewTarget.Reset();
}

void ABookViewer::SnapCameraToFocus()
{
	if (!BookSlots.IsValidIndex(FocusedIndex)) { return; }

	const FTransform& Pose = BookSlots[FocusedIndex].ViewTransfrom;

	RigLocation = Pose.GetLocation();
	RigRotation = Pose.GetRotation().GetNormalized();

	CameraRoot->SetRelativeLocationAndRotation(RigLocation, RigRotation);
}

void ABookViewer::SetFocusedIndex(int32 NewIndex)
{
	if (!BookSlots.IsValidIndex(NewIndex) || NewIndex == FocusedIndex) { return; }

	ABook* Previous = GetFocusedBook();
	FocusedIndex = NewIndex;

	OnFocusedBookChanged.Broadcast(Previous, GetFocusedBook(), FocusedIndex);
}

int32 ABookViewer::FindBookSlotIndexByBookActor(const ABook* Book) const
{
	if (!Book) { return INDEX_NONE; }

	return BookSlots.IndexOfByPredicate([Book](const FBookSlot& Slot) { return Slot.Book.Get() == Book; });
}

ABook* ABookViewer::GetFocusedBook() const
{
	return BookSlots.IsValidIndex(FocusedIndex) ? BookSlots[FocusedIndex].Book.Get() : nullptr;
}

void ABookViewer::UpdateFocusFromCursor()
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

	for (int32 i = 0; i < BookSlots.Num(); ++i)
	{
		FBox2D Rect(ForceInit);
		if (!GetBookScreenRect(BookSlots[i].Book, PC, Rect)) { continue; }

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

	if ((bSwitchArmed || !bRequireHoverBeforeSwitch)
		&& NearestIndex != INDEX_NONE
		&& NearestIndex != FocusedIndex
		&& NearestDistance + SwitchHysteresis < FocusedDistance)
	{
		SetFocusedIndex(NearestIndex);
	}

	const FVector2D Center = FocusedRect.GetCenter();
	const FVector2D Half = FocusedRect.GetExtent();

	ParallaxInput.X = FMath::Clamp((Cursor.X - Center.X) / FMath::Max(Half.X, 1.0), -1.0, 1.0);
	ParallaxInput.Y = FMath::Clamp((Cursor.Y - Center.Y) / FMath::Max(Half.Y, 1.0), -1.0, 1.0);
}

void ABookViewer::UpdateCameraRig(float DeltaTime)
{
	if (!BookSlots.IsValidIndex(FocusedIndex)) { return; }

	const FTransform& Pose = BookSlots[FocusedIndex].ViewTransfrom;

	RigLocation = FMath::VInterpTo(RigLocation, Pose.GetLocation(), DeltaTime, CameraSwitchSpeed);
	RigRotation = FMath::QInterpTo(RigRotation, Pose.GetRotation().GetNormalized(), DeltaTime, CameraSwitchSpeed);

	CameraRoot->SetRelativeLocationAndRotation(RigLocation, RigRotation);
}

void ABookViewer::UpdateParallax(float DeltaTime)
{
	ParallaxCurrent = FMath::Vector2DInterpTo(ParallaxCurrent, ParallaxInput, DeltaTime, ParallaxInterpSpeed);

	const FVector2D P(ParallaxCurrent.X * ParallaxSign.X, ParallaxCurrent.Y * ParallaxSign.Y);

	Camera->SetRelativeLocationAndRotation(
		FVector(0.0, P.X * ParallaxAmplitude.X, -P.Y * ParallaxAmplitude.Y),
		FRotator(-P.Y * ParallaxMaxAngle.Y, P.X * ParallaxMaxAngle.X, 0.0));
}

void ABookViewer::InitLightAtFocus()
{
	const ABook* Focused = GetFocusedBook();

	LightTarget = (Focused ? Focused->GetActorLocation() : GetActorLocation()) + FVector::UpVector * LightSurfaceOffset;
	Light->SetWorldLocation(LightTarget);
}

void ABookViewer::UpdateLightTarget(APlayerController* PC)
{
	FHitResult Hit;
	if (!PC->GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), false, Hit)) { return; }

	if (!FindBookAtWorldPoint(Hit.ImpactPoint)) { return; }

	LightTarget = Hit.ImpactPoint + FVector::UpVector * LightSurfaceOffset;
}

void ABookViewer::UpdateLight(float DeltaTime, bool bOn)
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

bool ABookViewer::GetBookScreenRect(const ABook* Book, APlayerController* PC, FBox2D& OutRect) const
{
	const UBoxComponent* Box = Book ? Book->BookCollision.Get() : nullptr;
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

float ABookViewer::DistanceToRect(const FBox2D& Rect, const FVector2D& Point)
{
	const double DX = FMath::Max3<double>(Rect.Min.X - Point.X, 0.0, Point.X - Rect.Max.X);
	const double DY = FMath::Max3<double>(Rect.Min.Y - Point.Y, 0.0, Point.Y - Rect.Max.Y);

	return static_cast<float>(FMath::Sqrt(DX * DX + DY * DY));
}

const ABook* ABookViewer::FindBookAtWorldPoint(const FVector& Point) const
{
	for (const FBookSlot& Slot : BookSlots)
	{
		const UBoxComponent* Box = Slot.Book ? Slot.Book->BookCollision.Get() : nullptr;
		if (!Box) { continue; }

		const FVector Local = Box->GetComponentTransform().InverseTransformPosition(Point);
		const FVector Extent = Box->GetUnscaledBoxExtent();

		if (FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z)
		{
			return Slot.Book;
		}
	}

	return nullptr;
}