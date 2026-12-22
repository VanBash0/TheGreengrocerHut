#include "Ingredient/Potion/PotionFlask.h"

#include "IngredientFunctionLibary.h"
#include "Engine/AssetManager.h"
#include "Interaction/GrabbableComponent.h"

APotionFlask::APotionFlask()
{
	PrimaryActorTick.bCanEverTick = false;
	
	GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	Grabbable = CreateDefaultSubobject<UGrabbableComponent>(TEXT("Grabbable"));
}

void APotionFlask::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
	const UWorld* World = GetWorld();
	if (World && !World->IsGameWorld() && !PotionMeshes.IsEmpty())
	{
		if (UStaticMesh* Preview = PotionMeshes[0].LoadSynchronous())
		{
			GetStaticMeshComponent()->SetStaticMesh(Preview);
		}
	}
}

void APotionFlask::BeginPlay()
{
	Super::BeginPlay();
	
	SetRandomPotionMesh();
}

void APotionFlask::SetRandomPotionMesh()
{
	TSoftObjectPtr<UStaticMesh> SoftMesh;
	if (!PotionMeshes.IsEmpty())
	{
		SoftMesh = PotionMeshes[FMath::RandRange(0, PotionMeshes.Num() - 1)];
	}

	if (SoftMesh.IsNull())
	{
		OnPotionMeshLoaded(SoftMesh);
		return;
	}

	SetActorHiddenInGame(true);

	PotionMeshLoadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(
		SoftMesh.ToSoftObjectPath(),
		FStreamableDelegate::CreateUObject(this, &APotionFlask::OnPotionMeshLoaded, SoftMesh));
}

void APotionFlask::OnPotionMeshLoaded(TSoftObjectPtr<UStaticMesh> SoftMesh)
{
	UStaticMeshComponent* MeshComp = GetStaticMeshComponent();

	if (UStaticMesh* MeshAsset = SoftMesh.Get())
	{
		MeshComp->EmptyOverrideMaterials();
		MeshComp->SetStaticMesh(MeshAsset);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: меш не загружен (%s)"), *GetName(), *SoftMesh.ToString());
	}

	WaterMID  = MeshComp->CreateDynamicMaterialInstance(WaterSlotIndex);

	ApplyVisuals();
	SetActorHiddenInGame(false);
	PotionMeshLoadHandle.Reset();
}

void APotionFlask::Initialize(const TArray<FIngredient>& Ingredients)
{
	if (Ingredients.IsEmpty()) { return; }

	CurrentIngredients = Ingredients;
	UIngredientFunctionLibary::GetTwoStrongestColors(Ingredients, FirstColor, SecondColor);

	const float A = FullnessRange.GetLowerBoundValue();
	const float B = FullnessRange.GetUpperBoundValue();
	const float FullValue  = FMath::Min(A, B);
	const float EmptyValue = FMath::Max(A, B);

	const float T = MaxIngredientForFullness > 0 ? FMath::Clamp(static_cast<float>(Ingredients.Num()) / MaxIngredientForFullness, 0.f, 1.f) : 0.f;

	Fullness = FMath::RandRange(FullValue, FMath::Lerp(EmptyValue, FullValue, T));

	ValidFraction = 0.f;
	if (UGameLoop* GameLoop = GetWorld()->GetSubsystem<UGameLoop>())
	{
		FPotionCompareResult Result;
		UIngredientFunctionLibary::ComparePotionToRecipe(GetWorld(), Ingredients, GameLoop, Result);
		ValidFraction = Result.ValidFraction;
	}

	ApplyVisuals();
}

void APotionFlask::ApplyVisuals()
{
	if (CurrentIngredients.IsEmpty()) { return; }

	if (WaterMID)
	{
		WaterMID->SetVectorParameterValue(TEXT("FirstColor"), FirstColor);
		WaterMID->SetVectorParameterValue(TEXT("SecondColor"), SecondColor);
		WaterMID->SetScalarParameterValue(TEXT("Fullness"), Fullness);
	}
}