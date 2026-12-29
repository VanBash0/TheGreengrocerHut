#include "Ingredient/Potion/Cauldron.h"

#include "NiagaraComponent.h"
#include "Niagara/Internal/DataInterface/NiagaraDataInterfaceArrayMesh.h"

#include "GameSettings.h"
#include "Kismet/GameplayStatics.h"

#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"

#include "IngredientFunctionLibary.h"
#include "NiagaraDataInterfaceArrayFunctionLibrary.h"
#include "Ingredient/IngredientActor.h"
#include "Ingredient/Potion/PotionFlask.h"
#include "Interaction/GrabbableComponent.h"
#include "Interaction/InteractableComponent.h"
#include "Interaction/InteractorComponent.h"

ACauldron::ACauldron()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("ROOT"));
	SetRootComponent(Root);
	
	CauldronMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cauldron"));
	CauldronMesh->SetupAttachment(Root);
	
	LadleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ladle"));
	LadleMesh->SetupAttachment(Root);
	LadleMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	
	DropPoint = CreateDefaultSubobject<USceneComponent>(TEXT("DropPoint"));
	DropPoint->SetupAttachment(Root);
	
	FloatingComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("Floating"));
	FloatingComp->SetupAttachment(Root);
	FloatingComp->bAutoActivate = false;
	
	StirCenter = CreateDefaultSubobject<USceneComponent>(TEXT("StirCenter"));
	StirCenter->SetupAttachment(Root);
	
	IdealLineMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("IdealLine"));
	IdealLineMesh->SetupAttachment(Root);
	IdealLineMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	IdealLineMesh->SetVisibility(false);
	
	ViewAreaCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("ViewArea"));
	ViewAreaCollision->SetupAttachment(Root);
	
	WorkSound = CreateDefaultSubobject<UAudioComponent>(TEXT("WorkSound"));
	WorkSound->SetupAttachment(Root);
	
	Interactable = CreateDefaultSubobject<UInteractableComponent>(TEXT("Interactable"));
}

void ACauldron::BeginPlay()
{
	Super::BeginPlay();
	
	WaterMID = CauldronMesh->CreateDynamicMaterialInstance(1);
	
	LadleHomeLocation = LadleMesh->GetRelativeLocation();
	LadleHomeRotation = LadleMesh->GetRelativeRotation().Quaternion();
	
	LadleBaseLocation = LadleHomeLocation;
	LadleBaseRotation = LadleHomeRotation;
	
	ResetCauldron();
}

void ACauldron::OnViewerEnter_Implementation()
{
	CurrentViewState = ViewState::Idle;
	
	UInteractorComponent* Interactor = OwnerViewer->GetCurrentInteractor();
	if (Interactor)
	{
		Interactor->OnAction.AddUniqueDynamic(this, &ACauldron::HandlePlayerAction);	
	}
	
	if (const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		const FVector Center = StirCenter->GetRelativeLocation();
		const FVector ToPlayer = GetActorTransform().InverseTransformPosition(Pawn->GetActorLocation()) - Center;
		const FVector ToHome = LadleBaseLocation - Center;

		LadleTargetYaw = ToPlayer.Rotation().Yaw - ToHome.Rotation().Yaw + LadleYawOffset;
	}
	
	SetActorTickEnabled(true);
}

void ACauldron::OnViewerExit_Implementation()
{
	StopStir();
	CurrentViewState = ViewState::None;
	
	if (State != ECauldronState::Bottling && IsValid(PotionFlask))
	{
		PotionFlask->OnClicked.RemoveDynamic(this, &ACauldron::HandlePotionFlaskClick);

		FlaskElapsed = 0.f;
		CurrentFlaskPhase = FlaskPhase::Exit;
	}
	
	UInteractorComponent* Interactor = OwnerViewer->GetCurrentInteractor();
	if (Interactor)
	{
		Interactor->OnAction.RemoveDynamic(this, &ACauldron::HandlePlayerAction);	
	}
	
	SetActorTickEnabled(true);
}

void ACauldron::HandlePlayerAction(FInteractContext& Context)
{
	if (Context.Action == EInteractAction::Primary && !bClickInTick)
	{
		bClickInTick = true;
	}
}

void ACauldron::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	switch (State)
	{
		case ECauldronState::TakingIngredient: TakingTick(DeltaTime); break;
		case ECauldronState::FillingWater: WaterTick(DeltaTime); break;
		default: break;
	}

	LadleTick(DeltaTime);
	FloatingTick(DeltaTime);
	
	FlaskTick(DeltaTime);
	
	const bool bLadleAway = !LadleMesh->GetRelativeLocation().Equals(LadleHomeLocation, 0.05f) || !LadleMesh->GetRelativeRotation().Quaternion().Equals(LadleHomeRotation, 0.001f);

	SetActorTickEnabled(bLadleAway || CurrentViewState != ViewState::None || State != ECauldronState::Empty || CurrentFlaskPhase != FlaskPhase::Hidden);
}

void ACauldron::TakingTick(float DeltaTime)
{
	AIngredientActor* Ing = TakingIngredient.Get();
	if (!IsValid(Ing)) { RefreshState(); return; }

	InteractionProgress += DeltaTime;

	const FVector End = DropPoint->GetComponentLocation();
	const FVector PointA = End + FVector(0.f, 0.f, HoverHeight);

	FVector Location;

	if (InteractionProgress < FlyTime)
	{
		const float T = InteractionProgress / FlyTime;
		const float A = 1.f - FMath::Pow(1.f - T, 3.f);

		const FVector Control(TakeStart.X, TakeStart.Y, FMath::Max(TakeStart.Z, PointA.Z) + 40.f);

		Location = FMath::Lerp(FMath::Lerp(TakeStart, Control, A), FMath::Lerp(Control, PointA, A), A);
	}
	else
	{
		const float T = FMath::Clamp((InteractionProgress - FlyTime - HoverTime) / FMath::Max(DiveTime, 0.01f), 0.f, 1.f);
		const float A = T * T * ((Overshoot + 1.f) * T - Overshoot);

		Location = FMath::Lerp(PointA, End, A);
	}

	Ing->SetActorLocation(Location);

	if (InteractionProgress >= FlyTime + HoverTime + DiveTime)
	{
		OnAdded.Broadcast(Ing->IngredientNameRef.RowName);
		if (State != ECauldronState::TakingIngredient) { return; }
		OnIngredientAdded(Ing);
	}
}

void ACauldron::WaterTick(float DeltaTime)
{
	InteractionProgress = FMath::Clamp(InteractionProgress + FullnessSpeed * DeltaTime, 0.f, 1.f);

	const FRichCurve* Curve = FullnessCurve.GetRichCurveConst();
	const float Fullness = Curve ? Curve->Eval(InteractionProgress) : InteractionProgress;
	const float Emissive = FMath::Lerp(0.0f, MaxEmissive, InteractionProgress);
	
	WaterMID->SetScalarParameterValue(TEXT("Fullness"), Fullness);
	WaterMID->SetScalarParameterValue(TEXT("Emissive"), Emissive);
	
	if (InteractionProgress >= 1.0f)
	{
		RefreshState();
	}
}

void ACauldron::FloatingTick(float DeltaTime)
{
	if (!FloatingComp) { return; }
	
	Boil = FMath::FInterpTo(Boil, IsBoiling() ? 1.0f : 0.0f, DeltaTime, 1.0f);
	BobPhase += FMath::Lerp(1.5f, 7.f, Boil) * DeltaTime;
	
	FloatingComp->SetVariableFloat(TEXT("BobPhase"), BobPhase);
	FloatingComp->SetVariableFloat(TEXT("BobHeight"), FMath::Lerp(IdleBob, BoilBob, Boil));
	FloatingComp->SetVariableFloat(TEXT("WaterRadius"), WaterRadius);
}

void ACauldron::LadleTick(float DeltaTime)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC) { return; }
	
	bool bClick = false;
	if (bClickInTick)
	{
		bClick = true;
		bClickInTick = false;
	}

	float Step = 0.0f;

	LadleYaw += FMath::FindDeltaAngleDegrees(LadleYaw, LadleTargetYaw) * FMath::Min(1.0f, DeltaTime * 6.0f);

	const FVector Center = StirCenter->GetRelativeLocation();
	const FQuat Turn(FVector::UpVector, FMath::DegreesToRadians(LadleYaw));

	LadleHomeLocation = Center + Turn.RotateVector(LadleBaseLocation - Center);
	LadleHomeRotation = Turn * LadleBaseRotation;
	
	switch (CurrentViewState)
	{
	case ViewState::None: MoveLadle(LadleHomeLocation, LadleHomeRotation, DeltaTime, 8.0f); break;
	case ViewState::Idle:
		{
			const bool bHover = State == ECauldronState::Brewing && IsMouseOverLadle(PC) && (GetWorld()->GetTimeSeconds() - LastUnHoverTime) >= 0.5f;
			
			if (bLadleHover && !bHover) { LastUnHoverTime= GetWorld()->GetTimeSeconds(); }
			bLadleHover = bHover;
			
			FVector Location = LadleHomeLocation + FVector(0.0f, 0.0f, bHover ? HoverLadleLift : 0.0f);
			FQuat Rotation = bHover ? HoverLadleRotation.Quaternion() * LadleHomeRotation : LadleHomeRotation;
			
			MoveLadle(Location, Rotation, DeltaTime, 10.0f);

			if (bHover && bClick) { StartStir(); }
			break;
		}
	case ViewState::Stirring:
		if (bClick)
		{
			StopStir();
			break;
		}
		Step = StirTick(DeltaTime, PC);
		break;
	default:
		break;
	}
	
	const float Speed = Step / FMath::Max(DeltaTime, KINDA_SMALL_NUMBER);
	
	StirSpeed = FMath::FInterpTo(StirSpeed, Speed, DeltaTime, 2.f);
	if (FMath::Abs(StirSpeed) > 0.3f) { LastStirDir = FMath::Sign(StirSpeed); }

	const float Speed01 = FMath::Clamp(FMath::Abs(StirSpeed) / MaxAngularSpeed, 0.0f, 1.0f);
	WorkSound->SetFloatParameter(TEXT("SwirlStrength"), Speed01);
	
	StirPhase = FMath::Fmod(StirPhase + (IdleSwirl * LastStirDir + StirSpeed * WaterSwirl) * DeltaTime, UE_TWO_PI);
	
	WaterMID->SetScalarParameterValue(TEXT("StirAngle"), StirPhase);
	WaterMID->SetScalarParameterValue(TEXT("StirSpeed"), StirSpeed);
	
	const float CurrentTurnProgress = FMath::Abs(TurnAngle) / UE_TWO_PI;
	const float CurrentProgress = CurrentMixingCount + CurrentTurnProgress;
	
	TArray<float> Scales;
	int32 SumMixing = 0;

	for (const auto& Ing : Ingredients)
	{
		if (IsPotionBase(Ing)) { continue; }

		const int32 PreviousMixing = SumMixing;
		SumMixing += Ing.TermsOfUse.Mixing;

		const float Progress = 1.0f - FMath::GetMappedRangeValueClamped(FVector2D(PreviousMixing, SumMixing), FVector2D(0.0f, 1.0f), CurrentProgress);

		Scales.Add(Progress);
	}

	UNiagaraDataInterfaceArrayFunctionLibrary::SetNiagaraArrayFloat(FloatingComp, TEXT("IngredientsMixingScale"), Scales);
	
	SwirlAngle = FMath::Fmod(SwirlAngle + StirSpeed * FloatingSwirl * DeltaTime, UE_TWO_PI);
	FloatingComp->SetVariableFloat(TEXT("SwirlAngle"), SwirlAngle);
}

float ACauldron::StirTick(float DeltaTime, APlayerController* PC)
{
	const float OldAngle = StirAngle;
	const FVector Center = StirCenter->GetRelativeLocation();

	FVector Offset;
	if (GetMouseOnStirPlane(PC, Offset))
	{
		const float Delta = FMath::FindDeltaAngleRadians(StirAngle, FMath::Atan2(Offset.Y, Offset.X));
		const float MaxStep = MaxAngularSpeed * DeltaTime;
		StirAngle += FMath::Clamp(Delta * FMath::Min(1.f, StirFollowSpeed * DeltaTime), -MaxStep, MaxStep);
		CurrentStirRadius = FMath::FInterpTo(CurrentStirRadius, FMath::Clamp(Offset.Size2D(), MinStirRadius, MaxStirRadius), DeltaTime, StirFollowSpeed);
	}

	const float Step = StirAngle - OldAngle;
	const float AngularSpeed = Step / FMath::Max(DeltaTime, KINDA_SMALL_NUMBER);
	const float Moving = FMath::Clamp(FMath::Abs(AngularSpeed) / 3.f, 0.f, 1.f);
	
	const FVector Radial(FMath::Cos(StirAngle), FMath::Sin(StirAngle), 0.f);
	const FVector Tangent(-Radial.Y, Radial.X, 0.f);
	const float Time = GetWorld()->GetTimeSeconds();

	FVector Location = Center + Radial * CurrentStirRadius;
	Location.Z += FMath::Sin(StirAngle * 2.f) * StirBobHeight * Moving;

	const FQuat Lean(FVector::CrossProduct(FVector::UpVector, Radial), FMath::DegreesToRadians(LeanToCenter));
	const FQuat Drag(FVector::CrossProduct(FVector::UpVector, Tangent), FMath::DegreesToRadians(AngularSpeed * SpeedTilt));
	const FQuat Wobble = FRotator(FMath::PerlinNoise1D(Time * 2.3f) * WobbleDegrees * Moving, 0.f, FMath::PerlinNoise1D(Time * 1.7f + 31.f) * WobbleDegrees * Moving).Quaternion();

	int32 VX = 0, VY = 0;
	float MX = 0.f, MY = 0.f;
	PC->GetViewportSize(VX, VY);
	if (VY > 0 && PC->GetMousePosition(MX, MY))
	{
		const float YNorm = MY / VY;
		const float VelY = LastStirMouseY < 0.f ? 0.f : (LastStirMouseY - YNorm) / FMath::Max(DeltaTime, KINDA_SMALL_NUMBER);
		MouseKick = FMath::FInterpTo(MouseKick, FMath::Clamp(VelY, -1.f, 1.f), DeltaTime, 8.f);
		LastStirMouseY = YNorm;
	}

	Location.Z += MouseKick * MouseLiftHeight;
	
	FVector CamForward = Root->GetComponentTransform().InverseTransformVectorNoScale(PC->PlayerCameraManager->GetCameraRotation().Vector());
	CamForward = CamForward.GetSafeNormal2D();
	const FQuat MouseTilt(FVector::CrossProduct(FVector::UpVector, CamForward), FMath::DegreesToRadians(MouseKick * MouseTiltDegrees));

	MoveLadle(Location, MouseTilt * Wobble * Drag * Lean * LadleHomeRotation, DeltaTime, 20.f);

	const float Accuracy = 1.0f - FMath::Clamp(FMath::Abs(CurrentStirRadius - IdealRadius) / FMath::Max(StirTolerance, 0.1f), 0.f, 1.f);

	if (bDrawStirDebug)
	{
		const FTransform& T = Root->GetComponentTransform();
		DrawDebugCircle(GetWorld(), T.TransformPosition(Center), IdealRadius, 48, Accuracy > 0.5f ? FColor::Green : FColor::Red, false, -1.f, 0, 0.3f, T.GetUnitAxis(EAxis::X), T.GetUnitAxis(EAxis::Y), false);
	}
	
	if (State != ECauldronState::Brewing || TargetMixingCount <= 0)
	{
		ResetTurn();
		return Step;
	}
	
	ColorMix = FMath::Min(1.0f, ColorMix + FMath::Abs(Step) / (UE_TWO_PI * ColorMixTurns));
	
	FLinearColor First, Second;
	GetCurrentColors(First, Second);
	
	WaterMID->SetVectorParameterValue(TEXT("FirstColor"), First);
	WaterMID->SetVectorParameterValue(TEXT("SecondColor"), Second);
	
	const float OldTurn = TurnAngle;
	TurnAngle += Step;
	if (OldTurn * TurnAngle < 0.f) { AccuracySum = WeightSum = 0.f; }
	AccuracySum += Accuracy * FMath::Abs(Step);
	WeightSum += FMath::Abs(Step);

	if (FMath::Abs(TurnAngle) >= UE_TWO_PI)
	{
		const float Result = WeightSum > 0.f ? AccuracySum / WeightSum : 0.f;
		const bool bClockwise = TurnAngle > 0.f;

		++CurrentMixingCount;
		
		OnStirTurn.Broadcast(bClockwise, Result);
		ResetTurn();
	}
	
	if (IsBrewComplete())
	{
		SetState(ECauldronState::Ready);
	}

	return Step;
}

void ACauldron::FlaskTick(float DeltaTime)
{
	if (CurrentFlaskPhase == FlaskPhase::Hidden)
	{
		if (CurrentViewState != ViewState::None && State == ECauldronState::Ready) { StartFlask(); }
		return;
	}

	if (!IsValid(PotionFlask))
	{
		const bool bDrained = CurrentFlaskPhase == FlaskPhase::Fill || CurrentFlaskPhase == FlaskPhase::Out;
		PotionFlask = nullptr;
		
		FlaskHover = 0.0f;
		FlaskElapsed = 0.0f;
		CurrentFlaskPhase = FlaskPhase::Hidden;
		
		if (bDrained) { ResetCauldron(); }
		else if (State == ECauldronState::Bottling) { SetState(ECauldronState::Ready); }
		return;
	}

	FlaskElapsed += DeltaTime;

	const FVector Top = GetActorTransform().TransformPosition(IdleFlaskTransform.GetLocation());
	const FVector Bottom = DropPoint->GetComponentLocation();
	const FQuat BaseRot = GetActorTransform().TransformRotation(IdleFlaskTransform.GetRotation());

	auto Progress = [this](float Duration) { return FMath::Clamp(FlaskElapsed / FMath::Max(Duration, 0.01f), 0.f, 1.f); };

	switch (CurrentFlaskPhase)
	{
	case FlaskPhase::Exit:
		{
			const float T = Progress(FlaskExitTime);
			const float Alpha = FMath::InterpEaseIn(0.f, 1.f, T, 2.f);

			PotionFlask->SetActorLocation(FMath::Lerp(GetActorTransform().TransformPosition(IdleFlaskTransform.GetLocation()), FlaskStart, Alpha));

			if (T >= 1.f)
			{
				PotionFlask->Destroy();
				PotionFlask = nullptr;

				FlaskElapsed = 0.f;
				CurrentFlaskPhase = FlaskPhase::Hidden;
			}

			break;
		}
		case FlaskPhase::Appear:
		{
			const float T = Progress(FlaskAppearTime);
			PotionFlask->SetActorLocation(FMath::Lerp(FlaskStart, Top, FMath::InterpEaseOut(0.f, 1.f, T, 3.f)));
			if (T >= 1.0f)
			{
				FlaskElapsed = 0.0f;
				CurrentFlaskPhase = FlaskPhase::Wait;
			}
			break;
		}
		case FlaskPhase::Wait:
		{
			APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
			if (!PC) { return; }

			bool bHover = false;
			FVector Origin, Dir;
			UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(PotionFlask->GetRootComponent());
			if (Prim && PC->DeprojectMousePositionToWorld(Origin, Dir))
			{
				FHitResult Hit;
				bHover = Prim->LineTraceComponent(Hit, Origin, Origin + Dir * 10000.f, FCollisionQueryParams(NAME_None, true));
			}

			FlaskHover = FMath::FInterpTo(FlaskHover, bHover ? 1.f : 0.f, DeltaTime, 8.f);
			const float Swing = FMath::Sin(GetWorld()->GetTimeSeconds() * 7.f) * FlaskSwingDegrees * FlaskHover;

			PotionFlask->SetActorLocationAndRotation(
				Top + FVector(0.f, 0.f, 2.f * FlaskHover),
				BaseRot * FRotator(0.f, 0.f, Swing).Quaternion());

			if (bHover && PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
			{
				StartBottling();
			}
			break;
		}
		case FlaskPhase::Dive:
		{
			const float T = Progress(FlaskDiveTime);
			PotionFlask->SetActorLocationAndRotation(
				FMath::Lerp(Top, Bottom, FMath::InterpEaseIn(0.f, 1.f, T, 2.f)), BaseRot);

			if (T >= 1.f)
			{
				UGameplayStatics::SpawnSoundAtLocation(GetWorld(), TakeIngredientSound, Bottom);
				PotionFlask->Initialize(Ingredients);
				
				UGameplayStatics::SpawnSoundAtLocation(GetWorld(), FinishPotionSound, Bottom);
				
				WorkSound->FadeOut(FlaskFillTime, 0.f);
				FloatingComp->Deactivate();
				
				FlaskElapsed = 0.0f;
				CurrentFlaskPhase = FlaskPhase::Fill;
			}
			break;
		}
		case FlaskPhase::Fill:
		{
			const float T = Progress(FlaskFillTime);
			
			const FRichCurve* Curve = FullnessCurve.GetRichCurveConst();
			const float Fullness = Curve ? Curve->Eval(1.0f - T) : 1.0f - T;
			const float Emissive = FMath::Lerp(MaxEmissive, 0, T);
	
			WaterMID->SetScalarParameterValue(TEXT("Fullness"), Fullness);
			WaterMID->SetScalarParameterValue(TEXT("Emissive"), Emissive);
			
			if (T >= 1.f)
			{
				FloatingComp->DeactivateImmediate();
				FlaskElapsed = 0.0f;
				CurrentFlaskPhase = FlaskPhase::Out;
			}
			break;
		}
		case FlaskPhase::Out:
		{
			const float T = Progress(FlaskDiveTime);
			PotionFlask->SetActorLocation(FMath::Lerp(Bottom, Top, FMath::InterpEaseInOut(0.f, 1.f, T, 2.f)));
			if (T >= 1.f) { CompletePotion(); }
			break;
		}
		default:
			break;
	}
}

void ACauldron::TakeIngredient(AIngredientActor* Ingredient)
{
	if (!IsValid(Ingredient)) { return; }
	
	if (Ingredients.IsEmpty() && !IsPotionBase(Ingredient)) { return; }
	
	TakingIngredient = Ingredient;

	if (Ingredient->GrabbableComponent) { Ingredient->GrabbableComponent->bCanGrab = false; }

	if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Ingredient->GetRootComponent()))
	{
		Prim->SetSimulatePhysics(false);
		Prim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	
	TakeStart = Ingredient->GetActorLocation();
	
	InteractionProgress = 0.0f;
	SetState(ECauldronState::TakingIngredient);
	
	SetActorTickEnabled(true);
}

void ACauldron::StartStir()
{
	const FVector Offset = LadleMesh->GetRelativeLocation() - StirCenter->GetRelativeLocation();
	StirAngle = FMath::Atan2(Offset.Y, Offset.X);
	CurrentStirRadius = FMath::Clamp(Offset.Size2D(), MinStirRadius, MaxStirRadius);
	
	MouseKick = 0.0f;
	LastStirMouseY = -1.0f;
	
	ResetTurn();
	CurrentViewState = ViewState::Stirring;
	IdealLineMesh->SetVisibility(true);
}

void ACauldron::StopStir()
{
	if (CurrentViewState != ViewState::Stirring) { return; }
	
	CurrentViewState = ViewState::Idle;
	IdealLineMesh->SetVisibility(false);
	ResetTurn();
}

void ACauldron::SetState(ECauldronState NewState)
{
	if (State == NewState) { return; }
	
	UE_LOG(LogTemp, Log, TEXT("Cauldron: %s -> %s"), *UEnum::GetValueAsString(State), *UEnum::GetValueAsString(NewState));
	State = NewState;
	
	if (State != ECauldronState::Brewing) { StopStir(); }
}

void ACauldron::RefreshState()
{
	if (Ingredients.IsEmpty()) { SetState(ECauldronState::Empty); }
	else { SetState(IsBrewComplete() ? ECauldronState::Ready : ECauldronState::Brewing); }
}

void ACauldron::StartBottling()
{
	if (State != ECauldronState::Ready || CurrentViewState == ViewState::None || CurrentFlaskPhase != FlaskPhase::Wait) { return; }
	
	PotionFlask->OnClicked.RemoveDynamic(this, &ACauldron::HandlePotionFlaskClick);
	
	FlaskElapsed = 0.0f;
	CurrentFlaskPhase = FlaskPhase::Dive;
	
	OnStartFilling();
	
	SetState(ECauldronState::Bottling);
}

void ACauldron::StartFlask()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PotionFlaskClass) { return; }
	
	int32 VX = 0, VY = 0;
	PC->GetViewportSize(VX, VY);

	FVector Origin, Dir;
	if (!PC->DeprojectScreenPositionToWorld(VX * 0.5f, VY * 1.25f, Origin, Dir)) { return; }
	FlaskStart = Origin + Dir * FVector::Dist(Origin, GetActorTransform().TransformPosition(IdleFlaskTransform.GetLocation()));

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	PotionFlask = GetWorld()->SpawnActor<APotionFlask>(PotionFlaskClass, FlaskStart, GetActorTransform().TransformRotation(IdleFlaskTransform.GetRotation()).Rotator(), Params);
	if (!PotionFlask) { return; }
	
	PotionFlask->SetActorScale3D(IdleFlaskTransform.GetScale3D());

	PotionFlask->Grabbable->bCanGrab = false;
	if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(PotionFlask->GetRootComponent()))
	{
		Prim->SetSimulatePhysics(false);
		Prim->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	
	PotionFlask->OnClicked.AddUniqueDynamic(this, &ACauldron::HandlePotionFlaskClick);
	
	CurrentFlaskPhase = FlaskPhase::Appear;
	FlaskElapsed = 0.0f;
}

void ACauldron::OnIngredientAdded_Implementation(AIngredientActor* Ingredient)
{
	const bool bFirst = Ingredients.IsEmpty();
	const FLinearColor MainColor = Ingredient->GetIngredientData()->MainColor;
	
	FLinearColor CurrentFirst, CurrentSecond;
	GetCurrentColors(CurrentFirst, CurrentSecond);
	
	UGameplayStatics::SpawnSoundAtLocation(GetWorld(), bFirst ? TakePotionBaseSound : TakeIngredientSound, GetActorLocation());	

	Ingredients.Add(*Ingredient->GetIngredientData());
	GetWorld()->DestroyActor(Ingredient);
	
	UpdateAfterReceiveIngredient();
	
	if (bFirst)
	{
		InteractionProgress = 0.0f;
		
		FirstColorFrom = FirstColorTo = MainColor;
		SecondColorFrom = SecondColorTo = MainColor;
		ColorMix = 1.0f;
		
		WaterMID->SetVectorParameterValue(TEXT("FirstColor"), MainColor);
		WaterMID->SetVectorParameterValue(TEXT("SecondColor"), MainColor);

		SetState(ECauldronState::FillingWater);
		WorkSound->Play();
	}
	else
	{
		FirstColorFrom = CurrentFirst;
		SecondColorFrom = CurrentSecond;
		
		UIngredientFunctionLibary::GetTwoStrongestColors(Ingredients, FirstColorTo, SecondColorTo);
		if (SecondColorTo.IsAlmostBlack()) { SecondColorTo = FirstColorTo; }

		ColorMix = 0.0f;
		ColorMixTurns = FMath::Max(TargetMixingCount - CurrentMixingCount, 1);

		RefreshState();
	}
}

void ACauldron::ResetCauldron()
{
	AIngredientActor* Flying = TakingIngredient.Get();
	if (State == ECauldronState::TakingIngredient && IsValid(Flying))
	{
		if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Flying->GetRootComponent()))
		{
			Prim->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Prim->SetSimulatePhysics(true);
		}
		if (Flying->GrabbableComponent) { Flying->GrabbableComponent->bCanGrab = true; }
	}
	TakingIngredient.Reset();
	
	if (IsValid(PotionFlask))
	{
		PotionFlask->OnClicked.RemoveDynamic(this, &ACauldron::HandlePotionFlaskClick);
		PotionFlask->Destroy();
	}
	PotionFlask = nullptr;
	CurrentFlaskPhase = FlaskPhase::Hidden;
	FlaskElapsed = FlaskHover = 0.0f;
	
	bLadleHover = false;
	LastUnHoverTime = 0.0f;
	
	StopStir();
	bClickInTick = false;
	Boil = BobPhase = SwirlAngle = 0.0f;
	StirSpeed = StirPhase = MouseKick = 0.0f;
	
	WorkSound->Stop();
	FloatingComp->DeactivateImmediate();
	
	Ingredients.Empty();
	TargetMixingCount = 0;
	CurrentMixingCount = 0;
	
	SetState(ECauldronState::Empty);
	InteractionProgress = 0.0f;
	
	ResetTurn();
	ClockwiseCount = CounterClockwiseCount = 0;
	FirstColorFrom = FirstColorTo = FLinearColor::Blue;
	SecondColorFrom = SecondColorTo = FLinearColor::Blue;
	ColorMix = 1.f;
	
	WaterMID->SetScalarParameterValue(TEXT("Fullness"), FullnessCurve.GetRichCurve() ? FullnessCurve.GetRichCurve()->Eval(0.0f) : 0.0f);
	WaterMID->SetScalarParameterValue(TEXT("Emissive"), 0.0f);
	WaterMID->SetVectorParameterValue(TEXT("FirstColor"), FLinearColor::Blue);
	WaterMID->SetVectorParameterValue(TEXT("SecondColor"), FLinearColor::Blue);
	
	FloatingComp->SetVariableFloat(TEXT("Seed"), FMath::FRandRange(0.f, 100.f));
	UNiagaraDataInterfaceArrayMesh::SetNiagaraArrayMeshSM(FloatingComp, TEXT("IngredientsMesh"), TArray<UStaticMesh*>());
	UNiagaraDataInterfaceArrayFunctionLibrary::SetNiagaraArrayFloat(FloatingComp, TEXT("IngredientsMixingScale"), TArray<float>());
	WaterMID->SetScalarParameterValue(TEXT("StirAngle"), 0.0f);
	WaterMID->SetScalarParameterValue(TEXT("StirSpeed"), 0.0f);
	
	OnReset();
	
	SetActorTickEnabled(true);
}

void ACauldron::ResetTurn()
{
	TurnAngle = AccuracySum = WeightSum = 0.f;
}

void ACauldron::UpdateAfterReceiveIngredient()
{
	{
		TargetMixingCount = 0;
		for (const auto& Ing : Ingredients) { TargetMixingCount += Ing.TermsOfUse.Mixing; }
	}
	
	{
		TArray<UStaticMesh*> ToAdd;
		for (const auto& Ing : Ingredients) {if (!IsPotionBase(Ing)) { ToAdd.Add(Ing.Mesh); }}
		
		UNiagaraDataInterfaceArrayMesh::SetNiagaraArrayMeshSM(FloatingComp, TEXT("IngredientsMesh"), ToAdd);
		
		FloatingTick(0.0f);
		if (FloatingComp->IsActive()) { FloatingComp->ReinitializeSystem(); }
		else { FloatingComp->Activate(true); }
		SetActorTickEnabled(true);	
	}
}

void ACauldron::CompletePotion()
{
	APotionFlask* Flask = PotionFlask;
	PotionFlask = nullptr;
	
	UInteractorComponent* Interactor = nullptr;

	if (IsValid(OwnerViewer))
	{
		Interactor = OwnerViewer->GetCurrentInteractor();
	}

	CurrentFlaskPhase = FlaskPhase::Hidden;
	FlaskElapsed = 0.0f;
	FlaskHover = 0.0f;

	ResetCauldron();

	if (!IsValid(Flask))
	{
		if (IsValid(OwnerViewer))
		{
			OwnerViewer->RequestExit();
		}
		return;
	}
	
	if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Flask->GetRootComponent()))
	{
		Prim->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Prim->SetSimulatePhysics(true);
	}

	Flask->SetActorScale3D(FVector::OneVector);

	if (IsValid(Flask->Grabbable))
	{
		Flask->Grabbable->bCanGrab = true;

		if (IsValid(Interactor))
		{
			Interactor->Grab(Flask->Grabbable);
		}
	}

	if (IsValid(OwnerViewer) && CurrentViewState != ViewState::None)
	{
		OwnerViewer->RequestExit();
	}
	
	OnPotionPicked.Broadcast();
}

bool ACauldron::IsBrewComplete() const
{
	return !Ingredients.IsEmpty() && TargetMixingCount > 0 && CurrentMixingCount >= TargetMixingCount;
}

bool ACauldron::IsBoiling() const
{
	const bool bDrained = State == ECauldronState::Bottling && CurrentFlaskPhase != FlaskPhase::Dive;
	return !Ingredients.IsEmpty() && !bDrained;
}

bool ACauldron::IsPotionBase(const AIngredientActor* const Ingredient) const
{
	return UIngredientFunctionLibary::IsBasePotion(GetWorld(), *Ingredient->GetIngredientData());
}

bool ACauldron::IsPotionBase(const FIngredient& Ingredient) const
{
	return UIngredientFunctionLibary::IsBasePotion(GetWorld(), Ingredient);
}

void ACauldron::MoveLadle(const FVector& Location, const FQuat& Rotation, float DeltaTime, float Speed)
{
	LadleMesh->SetRelativeLocationAndRotation(
		FMath::VInterpTo(LadleMesh->GetRelativeLocation(), Location, DeltaTime, Speed),
		FMath::QInterpTo(LadleMesh->GetRelativeRotation().Quaternion(), Rotation, DeltaTime, Speed));
}

void ACauldron::HandlePotionFlaskClick(AActor* TouchedActor, FKey ButtonPressed)
{
	StartBottling();
}

bool ACauldron::GetMouseOnStirPlane(APlayerController* PC, FVector& OutOffset) const
{
	FVector Origin, Dir;
	if (!PC->DeprojectMousePositionToWorld(Origin, Dir)) { return false; }

	const FTransform& T = Root->GetComponentTransform();
	const FVector O = T.InverseTransformPosition(Origin);
	const FVector D = T.InverseTransformVector(Dir);
	if (FMath::IsNearlyZero(D.Z)) { return false; }

	const FVector Center = StirCenter->GetRelativeLocation();
	const float Distance = (Center.Z - O.Z) / D.Z;
	if (Distance < 0.f) { return false; }

	OutOffset = O + D * Distance - Center;
	return true;
}

bool ACauldron::IsMouseOverLadle(APlayerController* PC) const
{
	FVector Origin, Dir;
	if (!PC->DeprojectMousePositionToWorld(Origin, Dir)) { return false; }

	FHitResult Hit;
	return LadleMesh->LineTraceComponent(Hit, Origin, Origin + Dir * 10000.f, FCollisionQueryParams(NAME_None, true));
}

TPair<FLinearColor, FLinearColor> ACauldron::GetCurrentColors() const
{
	FLinearColor First = FMath::Lerp(FirstColorFrom, FirstColorTo, ColorMix);
	FLinearColor Second = FMath::Lerp(SecondColorFrom, SecondColorTo, ColorMix);
	
	return  TPair<FLinearColor, FLinearColor>(First, Second);
}

bool ACauldron::CanInteract_Implementation(const FInteractContext& Context) const
{
	if (Context.Action != EInteractAction::Primary) { return false; }
	
	if (CurrentViewState != ViewState::None) { return false; }
	
	if (State != ECauldronState::Empty && State != ECauldronState::Brewing && State != ECauldronState::Ready) { return false; }
	
	if (Context.HeldItem)
	{
		if (AIngredientActor* Ingredient = Cast<AIngredientActor>(Context.HeldItem->GetOwner()))
		{
			return State != ECauldronState::Empty || IsPotionBase(Ingredient);
		}
	}
	else
	{
		return State != ECauldronState::Empty;
	}
	
	return false;
}

void ACauldron::Interact_Implementation(const FInteractContext& Context)
{
	if (Context.HeldItem)
	{
		if (AIngredientActor* Ingredient = Cast<AIngredientActor>(Context.HeldItem->GetOwner()))
		{
			Context.Interactor->Drop();
			TakeIngredient(Ingredient);
		}
	}
	else
	{
		if (State != ECauldronState::Empty && IsValid(OwnerViewer))
		{
			OwnerViewer->TryEnter(0);
		}
	}
}

#define LOCTEXT_NAMESPACE "Cauldron"
FText ACauldron::GetPrompt_Implementation(const FInteractContext& Context) const
{
	if (Context.HeldItem)
	{
		if (AIngredientActor* Ingredient = Cast<AIngredientActor>(Context.HeldItem->GetOwner()))
		{
			if (IsPotionBase(Ingredient))
			{
				return FText::Format(LOCTEXT("TakeIngredient", "Налить {0}"), Ingredient->GetIngredientData()->DisplayName);	
			}
			else
			{
				return FText::Format(LOCTEXT("TakePotionBase", "Закинуть {0}"), Ingredient->GetIngredientData()->DisplayName);
			}
		}
	}
	else if (State == ECauldronState::Ready)
	{
		return LOCTEXT("FinishPotion", "Набрать");
	}
	else if (State == ECauldronState::Brewing)
	{
		return LOCTEXT("GoToMixing", "Перемешать");
	}
	
	return FText::GetEmpty();
}
#undef LOCTEXT_NAMESPACE