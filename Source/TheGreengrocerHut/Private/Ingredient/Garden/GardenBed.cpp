#include "Ingredient/Garden/GardenBed.h"

#include "IngredientFunctionLibary.h"
#include "Ingredient/IngredientActor.h"
#include "Ingredient/Garden/FertilizerPlant.h"
#include "Ingredient/Garden/IngredientSeedActor.h"
#include "Ingredient/Garden/Tools/BaseGardenTool.h"
#include "Interaction/GrabbableComponent.h"
#include "Interaction/InteractableComponent.h"
#include "Interaction/InteractorComponent.h"
#include "Managers/Save/Slots/SaveGardenData.h"

AGardenBed::AGardenBed()
{
	PrimaryActorTick.bCanEverTick = false;
	
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("ROOT"));
	SetRootComponent(Root);
	
	Bed = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bed"));
	Bed->SetupAttachment(Root);
	
	Plant = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plant"));
	Plant->SetupAttachment(Bed);
	
	Interactable = CreateDefaultSubobject<UInteractableComponent>(TEXT("Interactable"));
}

void AGardenBed::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

#if WITH_EDITOR
	const UWorld* World = GetWorld();
	if (!Id.IsValid() && IsValid(World) && !World->IsGameWorld())
	{
		Modify();
		
		Id = FGuid::NewGuid();
	}
#endif
}

#if WITH_EDITOR
void AGardenBed::PostEditImport()
{
	Super::PostEditImport();
	Id.Invalidate();
}
#endif

void AGardenBed::InitializeBySavedData(const FGardenSaveData& Save)
{
	if (Save.Id != Id) { SetEmpty(); return; }	
	
	bool bFound;
	CurrentSeedData = &UIngredientFunctionLibary::GetIngredientSeedByRowName(GetWorld(), Save.SeedRowName, bFound);
	if (!bFound) { SetEmpty(); return; }
	
	CurrentState = Save;
	
	UpdateVisual();
}

void AGardenBed::PlantSeed(AIngredientSeedActor* Seed)
{
	CurrentState.SeedRowName = Seed->SeedRowName;
	CurrentState.GrowDay = 0;
	CurrentSeedData = Seed->GetIngredientData();
	
	UpdateVisual();
}

void AGardenBed::GrowPlant()
{
	int32 SpawnCount = FMath::RandRange(CurrentSeedData->HarvestAmountRange.Min, CurrentSeedData->HarvestAmountRange.Max);
	
	for (int32 i = 0; i < SpawnCount; i++)
	{
		FVector Location = FMath::VRandCone(FVector::UpVector, SpawnConeAngle) + FVector::UpVector * SpawnOffsetZ * i + GetActorTransform().TransformPosition(IngredientSpawnPoint.GetLocation());
		
		if (IsRotted())
		{
			AFertilizerPlant* Fertilizer = GetWorld()->SpawnActor<AFertilizerPlant>(FertilizerClass, Location, FRotator::ZeroRotator);
			if (!IsValid(Fertilizer)) { return; }
			
			Fertilizer->GetStaticMeshComponent()->SetStaticMesh(CurrentSeedData->RottedMesh);
		}
		else
		{
			AIngredientActor* Ingredient = GetWorld()->SpawnActor<AIngredientActor>(IngredientClass, Location, FRotator::ZeroRotator);
			Ingredient->InitializeByRowName(CurrentSeedData->GrowedIngredientRowName.RowName);
		}
	}
	
	if (CurrentSeedData->HarvestType == EPlantHarvestType::SingleHarvest)
	{
		SetEmpty();
	}
	else if (CurrentSeedData->HarvestType == EPlantHarvestType::MultipleHarvest)
	{
		CurrentState.HarvestAmount++;
		if (CurrentState.HarvestAmount >= CurrentSeedData->MaxHarvestAmount)
		{
			SetEmpty();
		}
		else
		{
			CurrentState.GrowDay = CurrentSeedData->GrowthPhases[CurrentSeedData->RegrowVisualPhaseIndex].GrowDayNumber;
			UpdateVisual();
		}
	}
}

void AGardenBed::MakeGrowStep()
{
	if (IsEmpty())
	{
		CurrentState.bWeeded &= CurrentState.bWatered;
	}
	else if (!IsRotted())
	{
		int32 MaxGrowDay = CurrentSeedData->GrowthPhases.Last().GrowDayNumber;
		
		CurrentState.GrowDay = (CurrentState.bWatered ? CurrentState.GrowDay : MaxGrowDay) + 1; 
	}
	CurrentState.bWatered = false;
	
	UpdateVisual();
}

void AGardenBed::SetEmpty()
{
	CurrentState = FGardenSaveData();
	CurrentSeedData = nullptr;
	
	UpdateVisual();
}

void AGardenBed::UpdateVisual_Implementation()
{
	UStaticMesh* PlantMesh = nullptr;
	if (IsRotted())
	{
		Plant->SetStaticMesh(CurrentSeedData->RottedMesh);
	}
	else if (!IsEmpty()) 
	{
		for (const auto& GP : CurrentSeedData->GrowthPhases)
		{
			if (GP.GrowDayNumber >= CurrentState.GrowDay)
			{
				Plant->SetStaticMesh(GP.Mesh);
				break;
			}
		}
	}
	
	Plant->SetVisibility(!IsEmpty());
	
	if (!GroundMID) { GroundMID = Bed->CreateDynamicMaterialInstance(1); }

	GroundMID->SetScalarParameterValue(TEXT("WateredProgress"), CurrentState.bWatered ? 1.0f : 0.0f);
	GroundMID->SetScalarParameterValue(TEXT("WeededProgress"), CurrentState.bWeeded ? 1.0f : 0.0f);
}

bool AGardenBed::IsEmpty() const {return CurrentSeedData == nullptr; }

bool AGardenBed::IsGrown() const
{
	if (IsEmpty()) { return false; }
	
	return CurrentState.GrowDay == CurrentSeedData->GrowthPhases.Last().GrowDayNumber;
}

bool AGardenBed::IsRotted() const
{
	if (IsEmpty()) { return false; }
	
	return CurrentState.GrowDay > CurrentSeedData->GrowthPhases.Last().GrowDayNumber;
}

bool AGardenBed::CanInteract_Implementation(const FInteractContext& Context) const
{
	if (Context.Action != EInteractAction::Primary) { return false; }
	
	if (Context.HeldItem)
	{
		if (ABaseGardenTool* Tool = Cast<ABaseGardenTool>(Context.HeldItem->GetOwner()))
		{
			return Tool->CanUseTool(this);
		}
		
		if (IsEmpty())
		{
			if (AIngredientSeedActor* Seed = Cast<AIngredientSeedActor>(Context.HeldItem->GetOwner()))
			{
				return CurrentState.bWeeded && CurrentState.bWatered;
			}
		}
	}
	else
	{
		if (IsEmpty()) { return false; }
		else if (IsGrown() || IsRotted()) { return true; }
	}
	
	return false;
}

void AGardenBed::Interact_Implementation(const FInteractContext& Context)
{
	if (Context.HeldItem)
	{
		if (ABaseGardenTool* Tool = Cast<ABaseGardenTool>(Context.HeldItem->GetOwner()))
		{
			return Tool->UseTool(this);
		}
		
		if (IsEmpty())
		{
			if (AIngredientSeedActor* Seed = Cast<AIngredientSeedActor>(Context.HeldItem->GetOwner()))
			{
				PlantSeed(Seed);
				
				Context.Interactor->Drop();
				GetWorld()->DestroyActor(Seed);
			}
		}
	}
	else
	{
		if (IsGrown() || IsRotted())
		{
			GrowPlant();
		}
	}
}

#define LOCTEXT_NAMESPACE "GardenBed"
FText AGardenBed::GetPrompt_Implementation(const FInteractContext& Context) const
{
	if (Context.HeldItem)
	{
		if (ABaseGardenTool* Tool = Cast<ABaseGardenTool>(Context.HeldItem->GetOwner()))
		{
			return Tool->GetUseText(this);
		}
		
		if (IsEmpty())
		{
			if (AIngredientSeedActor* Seed = Cast<AIngredientSeedActor>(Context.HeldItem->GetOwner()))
			{
				return FText::Format(LOCTEXT("Plant", "Посадить {0}"), Seed->GetIngredientData()->Info.Name);	
			}
		}
	}
	else
	{
		if (IsGrown())
		{
			bool bFound = false;
			const FIngredient& Ingredient = UIngredientFunctionLibary::GetIngredientByRowName(GetWorld(), CurrentSeedData->GrowedIngredientRowName.RowName, bFound);
			if (!bFound) { return FText::GetEmpty(); }
			
			return FText::Format(LOCTEXT("GrowIngredient", "Собрать {0}"), Ingredient.DisplayName);	
		}
		else if (IsRotted())
		{
			return LOCTEXT("GrowRotted", "Собрать гниль");	
		}
	}
	
	return FText::GetEmpty();
}
#undef LOCTEXT_NAMESPACE