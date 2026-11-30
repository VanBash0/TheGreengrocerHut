#include "Ingredient/Container/IngredientContainerActor.h"
#include "GameProjectSettings.h"
#include "Ingredient/IngredientActor.h"
#include "Interaction/GrabbableComponent.h"
#include "GameLoop.h"
#include "IngredientFunctionLibary.h"

AIngredientContainerActor::AIngredientContainerActor()
{
	IngredientActorClass = AIngredientActor::StaticClass();
}

void AIngredientContainerActor::OnConstruction(const FTransform& Transform)
{
	const UWorld* World = GetWorld();
	if (IsValid(World) && !World->IsGameWorld()) { ResolveData(); }
	
	Super::OnConstruction(Transform);
}

void AIngredientContainerActor::BeginPlay()
{
	Super::BeginPlay();
	
	if (DataRowName.IsNone()) { return; }
	if (!ResolveData()) { return; }
	
	CurrentCount = DEFAULT_ITEM_COUNT;
	Initialize();
}

bool AIngredientContainerActor::ResolveData()
{
	CurrentData = nullptr;

	UWorld* World = GetWorld();
	if (!IsValid(World) || DataRowName.IsNone()) { return false; }

	if (World->IsGameWorld())
	{
		bool bFound = false;
		const FIngredient& Data = UIngredientFunctionLibary::GetIngredientByRowName(World, DataRowName, bFound);
		if (!bFound) { return false; }

		CurrentData = &Data;
		return true;
	}
	
#if WITH_EDITOR
	const UGameProjectSettings* Settings = GetDefault<UGameProjectSettings>();
	if (!Settings) { return false; }

	const UDataTable* Table = Settings->IngredientTable.LoadSynchronous();
	if (!IsValid(Table)) { return false; }

	CurrentData = Table->FindRow<FIngredient>(DataRowName, TEXT("AIngredientContainerActor::ResolveData"));
	return CurrentData != nullptr;
#else
	return false;
#endif
}

void AIngredientContainerActor::InitializeByHeldObject(UGrabbableComponent* HeldItem)
{
	if (!IsValid(HeldItem)) { return; }
	
	const AIngredientActor* Ingredient = Cast<AIngredientActor>(HeldItem->GetOwner());
	if (!IsValid(Ingredient)) { return; }
	
	DataRowName = Ingredient->IngredientNameRef.RowName;
	if (!ResolveData()) { return; }
	
	if (!bInfinityCount) { CurrentCount = 1; }
	
	Initialize();
}

void AIngredientContainerActor::InitializeBySavedData(const FContainerSaveData& SavedData)
{
	if (GetClass() != SavedData.ContainerType) { return; }
	
	DataRowName = SavedData.DataRowName;
	if (!ResolveData()) { return; }
	
	CurrentCount = SavedData.Count;
	Initialize();
}

void AIngredientContainerActor::InitializeByNewData(FName DataName)
{
	if (DataName.IsNone()) { return; }
	
	DataRowName = DataName;
	if (!ResolveData()) { return; }
	
	CurrentCount = DEFAULT_ITEM_COUNT;
	Initialize();
}

void AIngredientContainerActor::RefreshVisuals()
{
	Super::RefreshVisuals();

	if (!CurrentData) { return; }
	if (!IsValid(DecalDynamicMaterial)) { return; }

	UWorld* World = GetWorld();
	if (!IsValid(World)) { return; }

	if (World->IsGameWorld())
	{
		UGameLoop* GameLoop = World->GetSubsystem<UGameLoop>();
		if (!IsValid(GameLoop)) { return; }

		UGameSettings* Settings = GameLoop->GameSettings;
		if (!IsValid(Settings)) { return; }
		
		if (FPriorityData* Data = Settings->IngredientPriorityData.Find(CurrentData->TermsOfUse.AddPriority))
		{
			DecalDynamicMaterial->SetTextureParameterValue(TEXT("Background"), Data->LabelTexture);
		}
		
		return;
	}
	
#if WITH_EDITOR
	const UGameProjectSettings* PSettings = GetDefault<UGameProjectSettings>();
	if (!PSettings) { return; }

	UGameSettings* Settings = PSettings->GameSettingsAsset.LoadSynchronous();
	if (!IsValid(Settings)) { return; }
	
	if (FPriorityData* Data = Settings->IngredientPriorityData.Find(CurrentData->TermsOfUse.AddPriority))
	{
		DecalDynamicMaterial->SetTextureParameterValue(TEXT("Background"), Data->LabelTexture);
	}
#else
	return;
#endif
}

UGrabbableComponent* AIngredientContainerActor::SpawnHeldItem(const FVector& SpawnPoint)
{
	UWorld* World = GetWorld();
	if (!IsValid(World) || DataRowName.IsNone() || !IngredientActorClass) { return nullptr; }
	
	const FTransform SpawnTransform(FRotator::ZeroRotator, SpawnPoint);

	AIngredientActor* IngredientActor = World->SpawnActorDeferred<AIngredientActor>(IngredientActorClass, SpawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	
	if (!IsValid(IngredientActor)) { return nullptr; }

	IngredientActor->IngredientNameRef.RowName = DataRowName;

	IngredientActor->FinishSpawning(SpawnTransform);

	return IngredientActor->GrabbableComponent;
}

bool AIngredientContainerActor::ExtractContainerVariation(FIngredientContainerVariation& OutVariation, UTexture2D*& OutIcon)
{
	OutVariation = FIngredientContainerVariation();
	OutIcon = nullptr;

	if (!CurrentData) { return false; }
	if (!IsValid(CurrentData->Container)) { return false; }

	// TODO: выбор вариации (NEED GUID, GUID CONTAINS SPAWN POINT)
	
	OutVariation = CurrentData->Container->Variations[0];
	OutIcon = CurrentData->Icon;
	return true;
}

bool AIngredientContainerActor::CanHandleItem(UGrabbableComponent* HeldItem) const
{
	if (!IsValid(HeldItem)) { return false; }
	
	const AIngredientActor* Ingredient = Cast<AIngredientActor>(HeldItem->GetOwner());
	if (!IsValid(Ingredient)) { return false; }
	
	if (!HasItemToTake()) { return true; }
	
	return Ingredient->IngredientNameRef.RowName == DataRowName;
}

FText AIngredientContainerActor::GetContentNameToShow() const
{
	if (!CurrentData) { return FText::GetEmpty(); }

	return CurrentData->DisplayName;
}

#if WITH_EDITOR
TArray<FName> AIngredientContainerActor::GetEditorContainerDataNames() const
{
	const UGameProjectSettings* ProjectSettings = GetDefault<UGameProjectSettings>();
	if (!IsValid(ProjectSettings)) { return {}; }

	const UDataTable* IngredientTable = ProjectSettings->IngredientTable.LoadSynchronous();
	if (!IsValid(IngredientTable)) { return {}; }

	return IngredientTable->GetRowNames();
}
#endif
