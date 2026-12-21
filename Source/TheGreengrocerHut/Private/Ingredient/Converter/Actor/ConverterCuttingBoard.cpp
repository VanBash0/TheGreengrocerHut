#include "Ingredient/Converter/Actor/ConverterCuttingBoard.h"

#include "Animation/AnimInstance.h"
#include "Camera/CameraShakeBase.h"
#include "Components/BoxComponent.h"
#include "Components/DecalComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Curves/CurveFloat.h"
#include "GameFramework/PlayerController.h"
#include "Ingredient/IngredientActor.h"
#include "Kismet/GameplayStatics.h"

AConverterCuttingBoard::AConverterCuttingBoard()
{
	BoardMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Board"));
	BoardMesh->SetupAttachment(Root);
	
	KnifeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Knife"));
	KnifeMesh->SetupAttachment(Root);
	KnifeMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	
	KnifeHoverZone = CreateDefaultSubobject<UBoxComponent>(TEXT("KnifeHoverZone"));
	KnifeHoverZone->SetupAttachment(Root);
	KnifeHoverZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	KnifeHoverZone->SetCollisionResponseToAllChannels(ECR_Ignore);
	KnifeHoverZone->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	KnifeHoverZone->SetHiddenInGame(true);
	
	CutIngredient = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CutIngredient"));
	CutIngredient->SetupAttachment(IngredientRoot);
	CutIngredient->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CutIngredient->SetVisibility(false);
}

void AConverterCuttingBoard::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (!IsValid(BoardData)) { return; }
	
	if (BoardData->BoardMesh) { BoardMesh->SetStaticMesh(BoardData->BoardMesh); }
	if (BoardData->KnifeMesh) { KnifeMesh->SetStaticMesh(BoardData->KnifeMesh); }
}

void AConverterCuttingBoard::BeginPlay()
{
	Super::BeginPlay();

	KnifeIdleRelative = KnifeMesh->GetRelativeTransform();
	
	KnifeHoverZone->OnBeginCursorOver.AddUniqueDynamic(this, &AConverterCuttingBoard::HandleKnifeCursorBeginOverlap);
	KnifeHoverZone->OnEndCursorOver.AddUniqueDynamic(this, &AConverterCuttingBoard::HandleKnifeCursorEndOverlap);
	KnifeHoverZone->OnClicked.AddUniqueDynamic(this, &AConverterCuttingBoard::HandleKnifeCursorClick);
}

float AConverterCuttingBoard::GetParallaxScale() const
{
	const bool bBusy = KnifeState == EKnifeState::GoingToStart || KnifeState == EKnifeState::Held;
	return (bBusy && BoardData) ? BoardData->HeldParallaxScale : 1.f;
}

bool AConverterCuttingBoard::NeedTick() const
{
	return KnifeState != EKnifeState::Idle || bHovered || HoverAlpha > 0.001f || !ActiveSpots.IsEmpty();
}

void AConverterCuttingBoard::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	if (!BoardData) { return; }
	
	switch (KnifeState)
	{
	case EKnifeState::Idle:         TickIdle(DeltaTime);  break;
	case EKnifeState::GoingToStart:
	case EKnifeState::Returning:    TickSetup(DeltaTime); break;
	case EKnifeState::Held:         TickHeld(DeltaTime);  break;
	}
	
	TickSpots(DeltaTime);
}

void AConverterCuttingBoard::TickIdle(float DeltaTime)
{
	HoverAlpha = FMath::FInterpTo(HoverAlpha, bHovered ? 1.f : 0.f, DeltaTime, 12.f);

	const FTransform Idle = GetIdleKnifePose();
	const FVector Loc = Idle.GetLocation() + Root->GetUpVector() * BoardData->HoverLift * HoverAlpha;
	const FQuat Rot = Idle.GetRotation() * FRotator(BoardData->HoverPitch * HoverAlpha, 0.f, 0.f).Quaternion();
	KnifeMesh->SetWorldLocationAndRotation(Loc, Rot);
}

void AConverterCuttingBoard::TickSetup(float DeltaTime)
{
	KnifeElapsed += DeltaTime;
	const float A = KnifeDuration > KINDA_SMALL_NUMBER ? FMath::Clamp(KnifeElapsed / KnifeDuration, 0.f, 1.f) : 1.f;
	const float E = FMath::InterpEaseInOut(0.f, 1.f, A, 2.f);

	FVector Loc = FMath::Lerp(KnifeFrom.GetLocation(), KnifeTo.GetLocation(), E);
	Loc += Root->GetUpVector() * FMath::Sin(A * PI) * BoardData->KnifeArcHeight;
	const FQuat Rot = FQuat::Slerp(KnifeFrom.GetRotation(), KnifeTo.GetRotation(), E);
	KnifeMesh->SetWorldLocationAndRotation(Loc, Rot);

	if (A >= 1.f)
	{
		if (KnifeState == EKnifeState::GoingToStart)
		{
			KnifeState = EKnifeState::Held;
			StrikePhase = EStrikePhase::None;
			StrikeLineIndex = 1;
			LiftCm = 0.f;
			StrikeOffsetX = 0.f;
			StrikeAlpha = 0.f;
			CooldownLeft = 0.f;
			bHasLastMouse = false;
			MouseSamples.Reset();
		}
		else
		{
			if (IsValid(BoardData) && BoardData->ReturnSound)
			{
				UGameplayStatics::SpawnSoundAtLocation(this, BoardData->ReturnSound, KnifeMesh->GetComponentLocation());
			}
			
			KnifeState = EKnifeState::Idle;
		}
	}
}

void AConverterCuttingBoard::TickHeld(float DeltaTime)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !CutIngredient->GetSkeletalMeshAsset() || CurrentState != EConverterState::Process) { return; }
	
	const FVector Axis = Root->GetComponentTransform().TransformVectorNoScale(BoardData->MoveAxis.GetSafeNormal());
	const FVector Up = Root->GetUpVector();

	const FVector LinePos = CutIngredient->GetSocketLocation(BoardData->MakeCutName(StrikeLineIndex));
	const FVector Rest = LinePos + Up * BoardData->KnifeHeight;
	
	int32 VX = 0, VY = 0;
	PC->GetViewportSize(VX, VY);
	float MX = 0.f, MY = 0.f;
	const bool bMouse = VY > 0 && PC->GetMousePosition(MX, MY);
	const float YNorm = bMouse ? MY / VY : 0.f;

	CooldownLeft = FMath::Max(0.f, CooldownLeft - DeltaTime);
	
	if (StrikePhase == EStrikePhase::None)
	{
		FVector Origin, Dir;
		if (PC->DeprojectMousePositionToWorld(Origin, Dir))
		{
			const FVector Hit = FMath::LinePlaneIntersection(Origin, Origin + Dir * 10000.f, Rest, Up);
			StrikeOffsetX = FMath::Clamp(FVector::DotProduct(Hit - Rest, Axis) * BoardData->HorizontalSensitivity, -BoardData->MaxOffsetHorizontal, BoardData->MaxOffsetHorizontal);
			StrikeAlpha = StrikeOffsetX / FMath::Max(BoardData->MaxOffsetHorizontal, KINDA_SMALL_NUMBER);
		}
	}
	
	float Lift = 0.f;

	switch (StrikePhase)
	{
	case EStrikePhase::None:
	{
		if (bMouse && bHasLastMouse)
		{
			LiftCm -= (YNorm - LastMouseYNorm) * BoardData->VerticalSensitivity;
		}
		LiftCm = FMath::Clamp(LiftCm, BoardData->MaxOffsetVertical.Min, BoardData->MaxOffsetVertical.Max);
		Lift = LiftCm;

		if (bMouse && CooldownLeft <= 0.f && DetectSwing(GetWorld()->GetTimeSeconds(), YNorm))
		{
			const float ActualX = FVector::DotProduct(KnifeMesh->GetComponentLocation() - Rest, Axis);
			StrikeOffsetX = FMath::Clamp(ActualX, -BoardData->MaxOffsetHorizontal, BoardData->MaxOffsetHorizontal);
			StrikeAlpha = StrikeOffsetX / FMath::Max(BoardData->MaxOffsetHorizontal, KINDA_SMALL_NUMBER);

			StrikePhase = EStrikePhase::Down;
			StrikeElapsed = 0.f;
			StrikeStartLift = LiftCm;
			MouseSamples.Reset();
		}
		break;
	}
	case EStrikePhase::Down:
	{
		StrikeElapsed += DeltaTime;
		const float A = FMath::Clamp(StrikeElapsed / FMath::Max(BoardData->StrikeDownTime, KINDA_SMALL_NUMBER), 0.f, 1.f);
		const float E = BoardData->StrikeCurve ? BoardData->StrikeCurve->GetFloatValue(A) : A;
		Lift = FMath::Lerp(StrikeStartLift, -BoardData->KnifeHeight, E);

		if (A >= 1.f)
		{
			StrikePhase = EStrikePhase::Up;
			StrikeElapsed = 0.f;

			const FVector HitLoc = LinePos + Axis * StrikeOffsetX;
			CommitCut(FMath::Abs(StrikeAlpha) <= BoardData->CutTolerance, HitLoc);

			if (KnifeState != EKnifeState::Held) { return; }
		}
		break;
	}
	case EStrikePhase::Up:
	{
		StrikeElapsed += DeltaTime;
		const float A = FMath::Clamp(StrikeElapsed / FMath::Max(BoardData->StrikeUpTime, KINDA_SMALL_NUMBER), 0.f, 1.f);
		Lift = FMath::Lerp(-BoardData->KnifeHeight, 0.f, A);

		if (A >= 1.f)
		{
			StrikePhase = EStrikePhase::None;
			StrikeLineIndex = FMath::Clamp(CurrentActions + 1, 1, FMath::Max(RequiredActions, 1));
			LiftCm = 0.f;
			CooldownLeft = BoardData->SwingCooldown;
			MouseSamples.Reset();
		}
		break;
	}
	}

	LastMouseYNorm = YNorm;
	bHasLastMouse = bMouse;
	
	const FVector TargetLoc = Rest + Axis * StrikeOffsetX + Up * Lift;
	const float TiltDeg = StrikeAlpha * BoardData->MaxRotationOffset;
	const FQuat Tilt(BoardData->TiltAxis.GetSafeNormal(), FMath::DegreesToRadians(TiltDeg));
	const FQuat TargetRot = Root->GetComponentQuat() * Tilt;

	if (StrikePhase == EStrikePhase::None)
	{
		KnifeMesh->SetWorldLocationAndRotation(
			FMath::VInterpTo(KnifeMesh->GetComponentLocation(), TargetLoc, DeltaTime, BoardData->FollowSpeed),
			FMath::QInterpTo(KnifeMesh->GetComponentQuat(), TargetRot, DeltaTime, BoardData->RotationSpeed));
	}
	else
	{
		KnifeMesh->SetWorldLocationAndRotation(TargetLoc, TargetRot);
	}
}

void AConverterCuttingBoard::HandleKnifeCursorBeginOverlap(UPrimitiveComponent*)
{
	if (!CanUseKnife()) { return; }
	
	bHovered = true;
	
	if (IsValid(BoardData) && BoardData->HoverSound)
	{
		UGameplayStatics::SpawnSoundAtLocation(this,BoardData->HoverSound, KnifeMesh->GetComponentLocation());
	}
	
	SetActorTickEnabled(true);
}

void AConverterCuttingBoard::HandleKnifeCursorEndOverlap(UPrimitiveComponent*)
{
	if (!bHovered) { return; }
	
	bHovered = false;
	
	if (IsValid(BoardData) && BoardData->UnhoverSound)
	{
		UGameplayStatics::SpawnSoundAtLocation(this, BoardData->UnhoverSound, KnifeMesh->GetComponentLocation());
	}
}

void AConverterCuttingBoard::HandleKnifeCursorClick(UPrimitiveComponent*, FKey Button)
{
	if (Button != EKeys::LeftMouseButton || !CanUseKnife()) { return; }

	AIngredientActor* Ing = HeldIngredient.Get();
	if (!Ing || !BoardData) { return; }

	ActiveCut = BoardData->FindCutRecipe(Ing->IngredientNameRef.RowName);
	if (!ActiveCut || !ActiveCut->Mesh || !ActiveCut->Montage) { return; }
	
	StainColor = Ing->GetIngredientData()->MainColor; 
	
	BeginProcess();

	if (IsValid(BoardData) && BoardData->GrabSound)
	{
		UGameplayStatics::SpawnSoundAtLocation(this, BoardData->GrabSound, KnifeMesh->GetComponentLocation());
	}
	
	bHovered = false;
	KnifeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	
	CutIngredient->SetSkeletalMesh(ActiveCut->Mesh);
	CutIngredient->SetVisibility(true);
	
	PlayCutSection(0);    
	CutIngredient->TickAnimation(0.f, false);
	CutIngredient->RefreshBoneTransforms();
	
	Ing->SetActorHiddenInGame(true);

	RequiredActions = BoardData->GetRecipe(Ing->IngredientNameRef.RowName).UseAmount;
	CurrentActions = 0;
	ShowCutLines(RequiredActions);
	
	FVector StartLoc = CutIngredient->GetSocketLocation(BoardData->MakeCutName(1)) + Root->GetUpVector() * BoardData->KnifeHeight;
	const FTransform Start(Root->GetComponentQuat(), StartLoc, KnifeMesh->GetComponentScale());

	KnifeState = EKnifeState::GoingToStart;
	MoveKnifeTo(Start, BoardData->MoveToStartTime);
	SetActorTickEnabled(true);
}

void AConverterCuttingBoard::FinishRecipe()
{
	Super::FinishRecipe();

	ShowCutLines(0);
	
	StrikePhase = EStrikePhase::None;
	KnifeState = EKnifeState::Returning;
	
	MoveKnifeTo(GetIdleKnifePose(), BoardData->ReturnTime);
	SetActorTickEnabled(true);
}

void AConverterCuttingBoard::OnExitConverter_Implementation()
{
	ResetBoard();
	
	Super::OnExitConverter_Implementation();
}

void AConverterCuttingBoard::ResetBoard()
{
	if (AIngredientActor* Ing = HeldIngredient.Get()) { Ing->SetActorHiddenInGame(false); }
	if (UAnimInstance* Anim = CutIngredient->GetAnimInstance()) { Anim->Montage_Stop(0.f); }
	
	CutIngredient->SetVisibility(false);
	ShowCutLines(0);

	KnifeState = EKnifeState::Idle;
	StrikePhase = EStrikePhase::None;
	
	MouseSamples.Reset();
	CooldownLeft = 0.f;
	LiftCm = 0.f;
	bHovered = false;
	HoverAlpha = 0.f;
	bHasLastMouse = false;
	ActiveCut = nullptr;

	KnifeMesh->SetWorldTransform(GetIdleKnifePose());
	KnifeMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void AConverterCuttingBoard::MoveKnifeTo(const FTransform& To, float Duration)
{
	KnifeFrom = KnifeMesh->GetComponentTransform();
	KnifeTo = To;
	KnifeElapsed = 0.f;
	KnifeDuration = Duration;
}

bool AConverterCuttingBoard::DetectSwing(float NowTime, float YNorm)
{
	MouseSamples.Add({ NowTime, YNorm });
	while (MouseSamples.Num() > 1 && NowTime - MouseSamples[0].Time > BoardData->SwingWindow)
	{
		MouseSamples.RemoveAt(0);
	}
	if (MouseSamples.Num() < 2) { return false; }

	float MinY = MouseSamples[0].Y;
	for (const FMouseSample& S : MouseSamples) { MinY = FMath::Min(MinY, S.Y); }

	const float Drop = YNorm - MinY;
	const float Span = FMath::Max(NowTime - MouseSamples[0].Time, KINDA_SMALL_NUMBER);

	return Drop >= BoardData->SwingMinDrop && (Drop / Span) >= BoardData->SwingMinSpeed;
}

void AConverterCuttingBoard::CommitCut(bool bHit, const FVector& HitLocation)
{
	if (!bHit)
	{
		RegisterMiss();
		return;
	}

	RegisterAction();
	const int32 Done = CurrentActions;

	RemoveLine(Done - 1);
	PlayCutSection(Done);
	SpawnSpot(HitLocation);

	if (BoardData->CutShake)
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			PC->ClientStartCameraShake(BoardData->CutShake);
		}
	}
}

void AConverterCuttingBoard::PlayCutSection(int32 Index) const
{
	UAnimInstance* Anim = CutIngredient->GetAnimInstance();
	if (!Anim || !ActiveCut || !ActiveCut->Montage || !BoardData) { return; }

	UAnimMontage* M = ActiveCut->Montage;
	if (!Anim->Montage_IsPlaying(M))
	{
		Anim->Montage_Play(M, 1.f, EMontagePlayReturnType::MontageLength, 0.f, false);
	}

	const FName Section = Index <= 0 ? FName("Idle") : BoardData->MakeCutName(Index);
	Anim->Montage_JumpToSection(Section, M);
}

UStaticMeshComponent* AConverterCuttingBoard::AcquireLine()
{
	UStaticMeshComponent* L = LinePool.IsEmpty() ? nullptr : LinePool.Pop();
	if (!L)
	{
		L = NewObject<UStaticMeshComponent>(this);
		L->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		L->SetCastShadow(false);
		L->RegisterComponent();
		L->AttachToComponent(CutIngredient, FAttachmentTransformRules::KeepRelativeTransform);
	}
	
	if (BoardData) { L->SetStaticMesh(BoardData->CutLineMesh); }
	L->SetVisibility(true);
	
	return L;
}

void AConverterCuttingBoard::ReleaseLine(UStaticMeshComponent* Line)
{
	if (!Line) { return; }
	Line->SetVisibility(false);
	LinePool.Add(Line);
}

void AConverterCuttingBoard::RemoveLine(int32 Index)
{
	if (!ActiveLines.IsValidIndex(Index) || !ActiveLines[Index]) { return; }
	ReleaseLine(ActiveLines[Index]);
	ActiveLines[Index] = nullptr;
}

void AConverterCuttingBoard::ShowCutLines(int32 Count)
{
	for (int32 i = 0; i < ActiveLines.Num(); ++i) { RemoveLine(i); }
	ActiveLines.Reset();

	if (!BoardData) { return; }

	for (int32 i = 0; i < Count; ++i)
	{
		UStaticMeshComponent* L = AcquireLine();
		L->AttachToComponent(CutIngredient, FAttachmentTransformRules::SnapToTargetNotIncludingScale, BoardData->MakeCutName(i + 1));
		ActiveLines.Add(L);
	}
}

UDecalComponent* AConverterCuttingBoard::AcquireDecal()
{
	UDecalComponent* D = DecalPool.IsEmpty() ? nullptr : DecalPool.Pop();
	if (!D)
	{
		D = NewObject<UDecalComponent>(this);
		D->SetDecalMaterial(BoardData->SpotMaterial);
		D->CreateDynamicMaterialInstance();
		D->RegisterComponent();
		D->AttachToComponent(BoardMesh, FAttachmentTransformRules::KeepRelativeTransform);
	}
	D->SetVisibility(true);
	return D;
}

void AConverterCuttingBoard::ReleaseSpot(int32 ActiveIndex)
{
	if (!ActiveSpots.IsValidIndex(ActiveIndex)) { return; }

	if (UDecalComponent* D = ActiveSpots[ActiveIndex].Decal.Get())
	{
		D->SetVisibility(false);
		DecalPool.Add(D);
	}
	ActiveSpots.RemoveAt(ActiveIndex);
}

void AConverterCuttingBoard::SpawnSpot(const FVector& Location)
{
	if (!BoardData || !BoardData->SpotMaterial) { return; }
	
	FVector SurfaceLoc = Location;
	FHitResult Hit;
	const FVector Up = Root->GetUpVector();
	if (BoardMesh->LineTraceComponent(Hit, Location + Up * 10.f, Location - Up * 50.f, FCollisionQueryParams()))
	{
		SurfaceLoc = Hit.ImpactPoint;
	}

	UDecalComponent* D = AcquireDecal();
	D->SetWorldLocationAndRotation(SurfaceLoc, FRotator(-90.f, FMath::FRandRange(0.f, 360.f), 0.f));
	D->DecalSize = FVector(4.f, FMath::FRandRange(BoardData->SpotSizeMin.X, BoardData->SpotSizeMax.X), FMath::FRandRange(BoardData->SpotSizeMin.Y, BoardData->SpotSizeMax.Y));

	if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(D->GetDecalMaterial()))
	{
		MID->SetScalarParameterValue(TEXT("Seed"), FMath::Rand32());
		MID->SetVectorParameterValue(TEXT("Color"), StainColor);
		MID->SetScalarParameterValue(TEXT("Opacity"), 1.f);
	}

	ActiveSpots.Add({ D, 0.f });
	SetActorTickEnabled(true);
}

void AConverterCuttingBoard::TickSpots(float DeltaTime)
{
	for (int32 i = ActiveSpots.Num() - 1; i >= 0; --i)
	{
		FSpot& S = ActiveSpots[i];
		UDecalComponent* D = S.Decal.Get();
		if (!D) { ActiveSpots.RemoveAt(i); continue; }

		S.Age += DeltaTime;
		if (S.Age <= BoardData->SpotLifeDelay) { continue; }

		const float T = (S.Age - BoardData->SpotLifeDelay) / FMath::Max(BoardData->SpotFadeTime, KINDA_SMALL_NUMBER);
		if (T >= 1.f) { ReleaseSpot(i); continue; }

		if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(D->GetDecalMaterial()))
		{
			MID->SetScalarParameterValue(TEXT("Opacity"), 1.f - T);
		}
	}
}
