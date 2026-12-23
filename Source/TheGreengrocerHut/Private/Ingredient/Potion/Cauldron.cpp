#include "Ingredient/Potion/Cauldron.h"

#include "NiagaraComponent.h"
#include "Niagara/Internal/DataInterface/NiagaraDataInterfaceArrayMesh.h"

#include "GameSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Managers/Loop/GameLoop.h"

#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"

#include "IngredientFunctionLibary.h"
#include "Ingredient/IngredientActor.h"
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
	
	DropPoint = CreateDefaultSubobject<USceneComponent>(TEXT("DropPoint"));
	DropPoint->SetupAttachment(Root);
	
	FloatingComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("Floating"));
	FloatingComp->SetupAttachment(Root);
	FloatingComp->bAutoActivate = false;
	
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
	
	ResetCauldron();
}

void ACauldron::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	if (bTakingAnimation) { TakingTick(DeltaTime); }
	
	if (bWaterAnimation) { WaterTick(DeltaTime); }
	
	FloatingTick(DeltaTime);
	
	const bool bShouldTick = bTakingAnimation || bWaterAnimation || !Ingredients.IsEmpty();
	SetActorTickEnabled(bShouldTick);
}

void ACauldron::TakingTick(float DeltaTime)
{
	AIngredientActor* Ing = TakingIngredient.Get();
	if (!IsValid(Ing))
	{
		bTakingAnimation = false;
		return;
	}

	TakingProgress += DeltaTime;

	const FVector End = DropPoint->GetComponentLocation();
	const FVector PointA = End + FVector(0.f, 0.f, HoverHeight);

	FVector Location;

	if (TakingProgress < FlyTime)
	{
		const float T = TakingProgress / FlyTime;
		const float A = 1.f - FMath::Pow(1.f - T, 3.f);

		const FVector Control(TakeStart.X, TakeStart.Y, FMath::Max(TakeStart.Z, PointA.Z) + 40.f);

		Location = FMath::Lerp(FMath::Lerp(TakeStart, Control, A), FMath::Lerp(Control, PointA, A), A);
	}
	else
	{
		const float T = FMath::Clamp((TakingProgress - FlyTime - HoverTime) / FMath::Max(DiveTime, 0.01f), 0.f, 1.f);
		
		const float A = T * T * ((Overshoot + 1.f) * T - Overshoot);

		Location = FMath::Lerp(PointA, End, A);
	}

	Ing->SetActorLocation(Location);

	if (TakingProgress >= FlyTime + HoverTime + DiveTime)
	{
		bTakingAnimation = false;
		OnAdded.Broadcast(Ing->IngredientNameRef.RowName);
		OnIngredientAdded(Ing);
	}
}

void ACauldron::WaterTick(float DeltaTime)
{
	WaterProgress = FMath::Clamp(WaterProgress + FullnessSpeed * DeltaTime, 0.f, 1.f);

	const FRichCurve* Curve = FullnessCurve.GetRichCurveConst();
	const float Fullness = Curve ? Curve->Eval(WaterProgress) : WaterProgress;
	const float Emissive = FMath::Lerp(0.0f, MaxEmissive, WaterProgress);
	
	WaterMID->SetScalarParameterValue(TEXT("Fullness"), Fullness);
	WaterMID->SetScalarParameterValue(TEXT("Emissive"), Emissive);
	
	UE_LOG(LogTemp, Warning, TEXT("t=%.3f Fullness=%.3f"), WaterProgress, Fullness);
	
	if (WaterProgress >= 1.0f)
	{
		bWaterAnimation = false;
		
		UGameplayStatics::SpawnSoundAtLocation(GetWorld(), TakePotionBaseSound, GetActorLocation());
	}
}

void ACauldron::OnIngredientAdded_Implementation(AIngredientActor* Ingredient)
{
	if (IsPotionBase(Ingredient) && !bAddWater)
	{
		bAddWater = true;
		
		bWaterAnimation = true;
		WaterProgress = 0.0f;
	}
	else
	{
		UGameplayStatics::SpawnSoundAtLocation(GetWorld(), TakeIngredientSound, GetActorLocation());	
	}
	
	Ingredients.Add(*Ingredient->GetIngredientData());
	AddFloating();
	
	GetWorld()->DestroyActor(Ingredient);
	
	UpdateAfterReceiveIngredient();
}

bool ACauldron::CanInteract_Implementation(const FInteractContext& Context) const
{
	if (bTakingAnimation) { return false; }
	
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
		return true;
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
		if (!IsValid(OwnerViewer)) { return; }
	
		OwnerViewer->TryEnter(0);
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
		return LOCTEXT("GoToMixing", "Перемешать");
	}
	
	return FText::GetEmpty();
}
#undef LOCTEXT_NAMESPACE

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
	
	TakingProgress = 0.0f;
	bTakingAnimation = true;
	
	SetActorTickEnabled(true);
}

void ACauldron::ResetCauldron()
{
	Ingredients.Empty();
	
	bAddWater = false;
	bTakingAnimation = false;
	TakingProgress = 0.0f;
	bWaterAnimation = false;
	WaterProgress = 0.0f;
	
	TargetMixingCount = 0;
	CurrentMixingCount = 0;
	
	WaterMID->SetScalarParameterValue(TEXT("Fullness"), 0.0f);
	WaterMID->SetScalarParameterValue(TEXT("Emissive"), 0.0f);
	WaterMID->SetVectorParameterValue(TEXT("FirstColor"), FirstColorDefault);
	WaterMID->SetVectorParameterValue(TEXT("SecondColor"), SecondColorDefault);
	
	FloatingComp->SetVariableFloat(TEXT("Seed"), FMath::FRandRange(0.f, 100.f));
	UNiagaraDataInterfaceArrayMesh::SetNiagaraArrayMeshSM(FloatingComp, TEXT("IngredientsMesh"), {});
}

void ACauldron::UpdateAfterReceiveIngredient()
{
	int32 NewTarget = 0;
	for (const auto& Ing : Ingredients) { NewTarget += Ing.TermsOfUse.Mixing; }
	TargetMixingCount = NewTarget / Ingredients.Num();	
	
	FLinearColor FirstColor;
	FLinearColor SecondColor;
	UIngredientFunctionLibary::GetTwoStrongestColors(Ingredients, FirstColor, SecondColor);
	
	WaterMID->SetVectorParameterValue(TEXT("FirstColor"), FirstColor);
	WaterMID->SetVectorParameterValue(TEXT("SecondColor"), SecondColor);
}

bool ACauldron::IsPotionBase(const AIngredientActor* const Ingredient) const
{
	return UIngredientFunctionLibary::IsBasePotion(GetWorld(), *Ingredient->GetIngredientData());
}

bool ACauldron::IsPotionBase(const FIngredient& Ingredient) const
{
	return UIngredientFunctionLibary::IsBasePotion(GetWorld(), Ingredient);
}

void ACauldron::AddFloating()
{
	TArray<UStaticMesh*> ToAdd;
	for (const auto& Ing : Ingredients) { if (!IsPotionBase(Ing)) { ToAdd.Add(Ing.Mesh); } }

	UE_LOG(LogTemp, Warning, TEXT("Ingredients: %d, ToAdd: %d"), Ingredients.Num(), ToAdd.Num());

	for (const auto& Ing : Ingredients)
	{
		UE_LOG(LogTemp, Warning, TEXT("base=%d mesh=%s"), IsPotionBase(Ing), *GetNameSafe(Ing.Mesh));
	}
	
	UNiagaraDataInterfaceArrayMesh::SetNiagaraArrayMeshSM(FloatingComp, TEXT("IngredientsMesh"), ToAdd);
	
	FloatingTick(0.0f);
	if (FloatingComp->IsActive())
	{
		FloatingComp->ReinitializeSystem();
	}
	else
	{
		FloatingComp->Activate(true);
	}
	SetActorTickEnabled(true);
}

void ACauldron::FloatingTick(float DeltaTime)
{
	Boil = FMath::FInterpTo(Boil, bBoiling ? 1.0f : 0.0f, DeltaTime, 1.0f);
	BobPhase += FMath::Lerp(1.5f, 7.f, Boil) * DeltaTime;

	if (!FloatingComp) { return; }

	FloatingComp->SetVariableFloat(TEXT("BobPhase"), BobPhase);
	FloatingComp->SetVariableFloat(TEXT("BobHeight"), FMath::Lerp(IdleBob, BoilBob, Boil));
	FloatingComp->SetVariableFloat(TEXT("WaterRadius"), WaterRadius);
}
