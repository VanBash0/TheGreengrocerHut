#include "Ingredient/Container/SeedContainerActor.h"

#include "GameProjectSettings.h"
#include "Ingredient/Garden/IngredientSeedActor.h"
#include "Interaction/GrabbableComponent.h"
#include "Ingredient/Garden/GardenStructures.h"
#include "IngredientFunctionLibary.h"
#include "Kismet/GameplayStatics.h"

ASeedContainerActor::ASeedContainerActor()
{
	IngredientSeedActorClass = AIngredientSeedActor::StaticClass();
}

void ASeedContainerActor::OnConstruction(const FTransform& Transform)
{
	const UWorld* World = GetWorld();
	if (IsValid(World) && !World->IsGameWorld()) { ResolveData(); }
	
	Super::OnConstruction(Transform);
}

void ASeedContainerActor::BeginPlay()
{
	Super::BeginPlay();
	
	if (DataRowName.IsNone()) { return; }
	if (!ResolveData()) { return; }
	
	CurrentCount = DEFAULT_ITEM_COUNT;
	Initialize();
}

void ASeedContainerActor::InitializeByHeldObject(UGrabbableComponent* HeldItem)
{
	if (!IsValid(HeldItem)) { return; }
	
	const AIngredientSeedActor* Seed = Cast<AIngredientSeedActor>(HeldItem->GetOwner());
	if (!IsValid(Seed)) { return; }
	
	DataRowName = Seed->SeedRowName;
	if (!ResolveData()) { return; }
	
	if (!bInfinityCount) { CurrentCount = 1; }
	
	CurrentSavedData.DataRowName = DataRowName;
	CurrentSavedData.ContainerType = GetClass();
	
	Initialize();
}

int32 ASeedContainerActor::GetContainerVariationCountBeforeInitialize(UWorld* World, FName TargetDataRowName) const
{
	if (!IsValid(World)) { return 0; }

	bool bFound = false;
	const FIngredientSeed& Data = UIngredientFunctionLibary::GetIngredientSeedByRowName(World, TargetDataRowName, bFound);
	if (!bFound || !IsValid(Data.Info.SeedContainer)) { return 0; }

	return Data.Info.SeedContainer->Variations.Num();
}

void ASeedContainerActor::InitializeBySavedData(const FContainerSaveData& SavedData)
{
	if (GetClass() != SavedData.ContainerType) { return; }
	
	DataRowName = SavedData.DataRowName;
	if (!ResolveData()) { return; }
	
	CurrentSavedData = SavedData;
	
	CurrentCount = SavedData.Count;
	Initialize();
}

UGrabbableComponent* ASeedContainerActor::SpawnHeldItem(const FVector& SpawnPoint)
{
	UWorld* World = GetWorld();
	if (!IsValid(World) || DataRowName.IsNone() || !IngredientSeedActorClass) { return nullptr; }
	
	const FTransform SpawnTransform(FRotator::ZeroRotator, SpawnPoint);

	AIngredientSeedActor* SeedActor = World->SpawnActorDeferred<AIngredientSeedActor>(IngredientSeedActorClass, SpawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!IsValid(SeedActor)) { return nullptr; }

	SeedActor->SeedRowName = DataRowName;
	SeedActor->FinishSpawning(SpawnTransform);

	return SeedActor->GrabbableComponent;
}

void ASeedContainerActor::UseSound(bool bTaken)
{
	if (ContainerType == nullptr) { return; }
	
	UGameplayStatics::PlaySoundAtLocation(GetWorld(), ContainerType->SFX, GetActorLocation());
}

bool ASeedContainerActor::ExtractContainerVariation(FIngredientContainerVariation& OutVariation, UTexture2D*& OutIcon)
{
	OutVariation = FIngredientContainerVariation();
	OutIcon = nullptr;

	if (!CurrentData || !IsValid(CurrentData->Info.SeedContainer)) { return false; }
	
	const TArray<FIngredientContainerVariation>& Vars = CurrentData->Info.SeedContainer->Variations;
	const int32 Idx = ResolveVariationIndex(CurrentSavedData.VariationIndex, Vars.Num());
	if (Idx == INDEX_NONE) { return false; }
	
	OutVariation = CurrentData->Info.SeedContainer->Variations[Idx];
	OutIcon = CurrentData->Info.Icon;
	
	OutVariation = Vars[Idx];
	OutIcon = CurrentData->Info.Icon;
	ContainerType = &Vars[Idx];
	
	return true;
}

bool ASeedContainerActor::CanHandleItem(UGrabbableComponent* HeldItem) const
{
	if (!IsValid(HeldItem)) { return false; }
	
	const AIngredientSeedActor* Seed = Cast<AIngredientSeedActor>(HeldItem->GetOwner());
	if (!IsValid(Seed)) { return false; }
	
	if (!HasItemToTake()) { return true; }
	
	return Seed->SeedRowName == DataRowName;
}

FText ASeedContainerActor::GetContentNameToShow() const
{
	if (!CurrentData) { return FText::GetEmpty(); }

	return CurrentData->Info.Name;
}

bool ASeedContainerActor::ResolveData()
{
	CurrentData = nullptr;

	UWorld* World = GetWorld();
	if (!IsValid(World) || DataRowName.IsNone()) { return false; }

	if (World->IsGameWorld())
	{
		bool bFound = false;
		const FIngredientSeed& Data = UIngredientFunctionLibary::GetIngredientSeedByRowName(World, DataRowName, bFound);
		if (!bFound) { return false; }

		CurrentData = &Data;
		return true;
	}
	
#if WITH_EDITOR
	const UGameProjectSettings* Settings = GetDefault<UGameProjectSettings>();
	if (!Settings) { return false; }

	const UDataTable* Table = Settings->IngredientSeedTable.LoadSynchronous();
	if (!IsValid(Table)) { return false; }

	CurrentData = Table->FindRow<FIngredientSeed>(DataRowName, TEXT("ASeedContainerActor::ResolveData"));
	return CurrentData != nullptr;
#else
	return false;
#endif
}

#if WITH_EDITOR
TArray<FName> ASeedContainerActor::GetEditorContainerDataNames() const
{	
	const UGameProjectSettings* ProjectSettings = GetDefault<UGameProjectSettings>();
	if (!IsValid(ProjectSettings)) { return {}; }

	const UDataTable* SeedTable = ProjectSettings->IngredientSeedTable.LoadSynchronous();
	if (!IsValid(SeedTable)) { return {}; }

	return SeedTable->GetRowNames();
}
#endif