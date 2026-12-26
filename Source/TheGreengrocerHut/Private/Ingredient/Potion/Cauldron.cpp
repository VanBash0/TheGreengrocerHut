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
	
	FirstColorDefault = WaterMID->K2_GetVectorParameterValue(TEXT("FirstColor"));
	SecondColorDefault = WaterMID->K2_GetVectorParameterValue(TEXT("SecondColor"));
	
	LadleHomeLocation = LadleMesh->GetRelativeLocation();
	LadleHomeRotation = LadleMesh->GetRelativeRotation().Quaternion();
	
	ResetCauldron();
}

void ACauldron::OnViewerEnter_Implementation()
{
	CurrentViewState = CurrentMixingCount >= TargetMixingCount ? ViewState::FinishPotion : ViewState::Idle;
	
	UInteractorComponent* Interactor = OwnerViewer->GetCurrentInteractor();
	if (Interactor)
	{
		Interactor->OnAction.AddUniqueDynamic(this, &ACauldron::HandlePlayerAction);	
	}
	
	SetActorTickEnabled(true);
}

void ACauldron::OnViewerExit_Implementation()
{
	CurrentViewState = ViewState::None;
	
	if (IsValid(PotionFlask))
	{
		PotionFlask->OnClicked.RemoveDynamic(this, &ACauldron::HandlePotionFlaskClick);

		FlaskElapsed = 0.f;
		CurrentFlaskPhase = FlaskPhase::Exit;
	}
	else
	{
		CurrentFlaskPhase = FlaskPhase::Hidden;
	}
	
	IdealLineMesh->SetVisibility(false);
	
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

	switch (CurrentInteractionState)
	{
		case InteractionState::TakeIngredient: TakingTick(DeltaTime); break;
		case InteractionState::TakeWater: WaterTick(DeltaTime); break;
		default: break;
	}

	LadleTick(DeltaTime);
	FloatingTick(DeltaTime);
	
	FlaskTick(DeltaTime);
	
	const bool bLadleAway = !LadleMesh->GetRelativeLocation().Equals(LadleHomeLocation, 0.05f) || !LadleMesh->GetRelativeRotation().Quaternion().Equals(LadleHomeRotation, 0.001f);

	SetActorTickEnabled(bLadleAway || CurrentViewState != ViewState::None || CurrentInteractionState != InteractionState::None || !Ingredients.IsEmpty());
}

void ACauldron::TakingTick(float DeltaTime)
{
	if (CurrentInteractionState != InteractionState::TakeIngredient) { return; }
	
	AIngredientActor* Ing = TakingIngredient.Get();
	if (!IsValid(Ing)) { CurrentInteractionState = InteractionState::None; return; }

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
		OnIngredientAdded(Ing);
	}
}

void ACauldron::WaterTick(float DeltaTime)
{
	if (CurrentInteractionState != InteractionState::TakeWater) { return; }
	
	InteractionProgress = FMath::Clamp(InteractionProgress + FullnessSpeed * DeltaTime, 0.f, 1.f);

	const FRichCurve* Curve = FullnessCurve.GetRichCurveConst();
	const float Fullness = Curve ? Curve->Eval(InteractionProgress) : InteractionProgress;
	const float Emissive = FMath::Lerp(0.0f, MaxEmissive, InteractionProgress);
	
	WaterMID->SetScalarParameterValue(TEXT("Fullness"), Fullness);
	WaterMID->SetScalarParameterValue(TEXT("Emissive"), Emissive);
	
	if (InteractionProgress >= 1.0f)
	{
		CurrentInteractionState = InteractionState::None;
		
		UGameplayStatics::SpawnSoundAtLocation(GetWorld(), TakePotionBaseSound, GetActorLocation());
	}
}

void ACauldron::FloatingTick(float DeltaTime)
{
	if (!FloatingComp) { return; }
	
	Boil = FMath::FInterpTo(Boil, bBoiling ? 1.0f : 0.0f, DeltaTime, 1.0f);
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

	switch (CurrentViewState)
	{
	case ViewState::None: MoveLadle(LadleHomeLocation, LadleHomeRotation, DeltaTime, 8.0f); break;
	case ViewState::Idle:
		{
			const bool bHover = bAddWater && IsMouseOverLadle(PC);
			
			FVector Location = LadleHomeLocation + FVector(0.0f, 0.0f, bHover ? HoverLadleLift : 0.0f);
			FQuat Rotation = bHover ? HoverLadleRotation.Quaternion() * LadleHomeRotation : LadleHomeRotation;
			
			MoveLadle(Location, Rotation, DeltaTime, 10.0f);

			if (bHover && bClick) { StartStir(); }
			break;
		}
	case ViewState::FollowMouse:
		if (bClick)
		{
			CurrentViewState = ViewState::Idle;
			IdealLineMesh->SetVisibility(false);
			break;
		}
		Step = StirTick(DeltaTime, PC);
		break;
	case ViewState::FinishPotion:
		MoveLadle(LadleHomeLocation, LadleHomeRotation, DeltaTime, 8.f);
		break;
	default:
		break;
	}
	
	const float Speed = Step / FMath::Max(DeltaTime, KINDA_SMALL_NUMBER);
	
	StirSpeed = FMath::FInterpTo(StirSpeed, Speed, DeltaTime, 2.f);
	if (FMath::Abs(StirSpeed) > 0.3f) { LastStirDir = FMath::Sign(StirSpeed); }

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
	
	for (int32 i = 0; i < Scales.Num(); ++i)
	{
		UE_LOG(LogTemp, Warning, TEXT("Scale[%d] = %.3f"), i, Scales[i]);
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

	MoveLadle(Location, MouseTilt * Wobble * Drag * Lean * StirRotation.Quaternion(), DeltaTime, 20.f);

	const float Accuracy = 1.0f - FMath::Clamp(FMath::Abs(CurrentStirRadius - IdealRadius) / FMath::Max(StirTolerance, 0.1f), 0.f, 1.f);

	if (bDrawStirDebug)
	{
		const FTransform& T = Root->GetComponentTransform();
		DrawDebugCircle(GetWorld(), T.TransformPosition(Center), IdealRadius, 48, Accuracy > 0.5f ? FColor::Green : FColor::Red, false, -1.f, 0, 0.3f, T.GetUnitAxis(EAxis::X), T.GetUnitAxis(EAxis::Y), false);
	}
	
	if (!bBoiling || CurrentMixingCount >= TargetMixingCount)
	{
		ResetTurn();
		return Step;
	}
	
	ColorMix = FMath::Min(1.0f, ColorMix + FMath::Abs(Step) / (UE_TWO_PI * FMath::Max(TargetMixingCount, 0.1f)));
	WaterMID->SetVectorParameterValue(TEXT("FirstColor"), FMath::Lerp(FirstColorFrom, FirstColorTo, ColorMix));
	WaterMID->SetVectorParameterValue(TEXT("SecondColor"), FMath::Lerp(SecondColorFrom, SecondColorTo, ColorMix));
	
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
		UE_LOG(LogTemp, Warning, TEXT("CurrentMixinCount = %i"), CurrentMixingCount); ++(bClockwise ? ClockwiseCount : CounterClockwiseCount);
		
		OnStirTurn.Broadcast(bClockwise, Result);
		ResetTurn();
	}
	
	if (CurrentMixingCount >= TargetMixingCount)
	{
		CurrentViewState = ViewState::FinishPotion;
		StartFlask();
		
		IdealLineMesh->SetVisibility(false);

		ResetTurn();
	}

	return Step;
}

void ACauldron::FlaskTick(float DeltaTime)
{
	if (CurrentFlaskPhase == FlaskPhase::Hidden)
	{
		const bool bInViewer =
	CurrentViewState != ViewState::None &&
	CurrentViewState != ViewState::GrabPotion;
		if (bInViewer && IsPotionReady()) { StartFlask(); }
		return;
	}

	if (!IsValid(PotionFlask))
	{
		PotionFlask = nullptr;
		
		FlaskHover = 0.0f;
		FlaskElapsed = 0.0f;
		CurrentFlaskPhase = FlaskPhase::Hidden;
		
		CurrentViewState = ViewState::Idle;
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
				CurrentViewState = ViewState::GrabPotion;
				FlaskElapsed = 0.0f;
				CurrentFlaskPhase = FlaskPhase::Dive;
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
				UGameplayStatics::SpawnSoundAtLocation(GetWorld(), FlaskDipSound, Bottom);
				PotionFlask->Initialize(Ingredients);

				bBoiling = false;
				WorkSound->FadeOut(FlaskFillTime, 0.f);
				FloatingComp->Deactivate();
				
				OnPotionFill();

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
	
	const bool IsPotion = IsPotionBase(Ingredient);
	if (!bAddWater && !IsPotion) { return; }
	
	TakingIngredient = Ingredient;

	if (Ingredient->GrabbableComponent) { Ingredient->GrabbableComponent->bCanGrab = false; }

	if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Ingredient->GetRootComponent()))
	{
		Prim->SetSimulatePhysics(false);
		Prim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	
	TakeStart = Ingredient->GetActorLocation();
	
	InteractionProgress = 0.0f;
	CurrentInteractionState = InteractionState::TakeIngredient;
	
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
	CurrentViewState = ViewState::FollowMouse;
	IdealLineMesh->SetVisibility(true);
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
	PotionFlask->SetActorScale3D(IdleFlaskTransform.GetScale3D());
	
	if (!PotionFlask) { return; }

	PotionFlask->Grabbable->bCanGrab = false;
	if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(PotionFlask->GetRootComponent()))
	{
		Prim->SetSimulatePhysics(false);
		Prim->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	
	PotionFlask->OnClicked.AddUniqueDynamic(this, &ACauldron::HandlePotionFlaskClick);
	
	CurrentViewState = ViewState::FinishPotion;
	IdealLineMesh->SetVisibility(false);
	
	CurrentFlaskPhase = FlaskPhase::Appear;
	FlaskElapsed = 0.0f;
}

void ACauldron::OnIngredientAdded_Implementation(AIngredientActor* Ingredient)
{
	if (IsPotionBase(Ingredient) && !bAddWater)
	{
		InteractionProgress = 0.0f;
		CurrentInteractionState = InteractionState::TakeWater;
		
		bAddWater = true;
		
		WaterMID->SetVectorParameterValue(TEXT("FirstColor"), Ingredient->GetIngredientData()->MainColor);
		WaterMID->SetVectorParameterValue(TEXT("SecondColor"), Ingredient->GetIngredientData()->MainColor);
	}
	else
	{
		CurrentInteractionState = InteractionState::None;
		
		UGameplayStatics::SpawnSoundAtLocation(GetWorld(), TakeIngredientSound, GetActorLocation());	
	}
	
	Ingredients.Add(*Ingredient->GetIngredientData());
	GetWorld()->DestroyActor(Ingredient);
	
	UpdateAfterReceiveIngredient();
}

void ACauldron::ResetCauldron()
{
	Ingredients.Empty();
	bAddWater = false;
	bBoiling = false;
	TargetMixingCount = 0;
	CurrentMixingCount = 0;
	
	CurrentInteractionState = InteractionState::None;
	InteractionProgress = 0.0f;
	
	CurrentViewState = ViewState::None;
	
	ResetTurn();
	ClockwiseCount = CounterClockwiseCount = 0;
	FirstColorFrom = FirstColorTo = FirstColorDefault;
	SecondColorFrom = SecondColorTo = SecondColorDefault;
	ColorMix = 1.f;
	
	WaterMID->SetScalarParameterValue(TEXT("Fullness"), FullnessCurve.GetRichCurve() ? FullnessCurve.GetRichCurve()->Eval(0.0f) : 0.0f);
	WaterMID->SetScalarParameterValue(TEXT("Emissive"), 0.0f);
	WaterMID->SetVectorParameterValue(TEXT("FirstColor"), FirstColorDefault);
	WaterMID->SetVectorParameterValue(TEXT("SecondColor"), SecondColorDefault);
	
	FloatingComp->SetVariableFloat(TEXT("Seed"), FMath::FRandRange(0.f, 100.f));
	UNiagaraDataInterfaceArrayMesh::SetNiagaraArrayMeshSM(FloatingComp, TEXT("IngredientsMesh"), TArray<UStaticMesh*>());
	UNiagaraDataInterfaceArrayFunctionLibrary::SetNiagaraArrayFloat(FloatingComp, TEXT("IngredientsMixingScale"), TArray<float>());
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
	
	UpdateTargetColors();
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

	if (IsValid(OwnerViewer))
	{
		OwnerViewer->RequestExit();
	}
}

bool ACauldron::IsPotionReady() const
{
	return bAddWater && TargetMixingCount > 0 && CurrentMixingCount >= TargetMixingCount;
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
	if (CurrentViewState != ViewState::FinishPotion || CurrentFlaskPhase != FlaskPhase::Wait) { return; }
	
	CurrentFlaskPhase = FlaskPhase::Dive;
	
	PotionFlask->OnClicked.RemoveDynamic(this, &ACauldron::HandlePotionFlaskClick);
}

void ACauldron::UpdateTargetColors()
{
	FirstColorFrom = WaterMID->K2_GetVectorParameterValue(TEXT("FirstColor"));
	SecondColorFrom = WaterMID->K2_GetVectorParameterValue(TEXT("SecondColor"));
	UIngredientFunctionLibary::GetTwoStrongestColors(Ingredients, FirstColorTo, SecondColorTo);
	ColorMix = 0.f;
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

bool ACauldron::CanInteract_Implementation(const FInteractContext& Context) const
{
	if (Context.Action != EInteractAction::Primary) { return false; }
	
	if (CurrentInteractionState != InteractionState::None || CurrentViewState != ViewState::None) { return false; }
	
	if (Context.HeldItem)
	{
		if (AIngredientActor* Ingredient = Cast<AIngredientActor>(Context.HeldItem->GetOwner()))
		{
			if (bAddWater) { return true; }
			
			return IsPotionBase(Ingredient);
		}
	}
	else
	{
		if (bBoiling) { return true; }
		
		return bAddWater;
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
		if (!bBoiling)
		{
			bBoiling = true;
			OnBoilingOn();
			
		}
		else
		{
			if (!IsValid(OwnerViewer)) { return; }
	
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
	else
	{
		if (!bBoiling)
		{
			return LOCTEXT("Boiling", "Зажечь");
		}
		else
		{
			if (CurrentMixingCount >= TargetMixingCount)
			{
				return LOCTEXT("FinishPotion", "Набрать");
			}
			else
			{
				return LOCTEXT("GoToMixing", "Перемешать");	
			}	
		}
	}
	
	return FText::GetEmpty();
}
#undef LOCTEXT_NAMESPACE
