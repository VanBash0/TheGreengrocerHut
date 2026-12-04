#include "Ingredient/Container/ContainerSpawnerSystem.h"

#include "Kismet/GameplayStatics.h"

#include "Managers/Save/SaveSubSystem.h"
#include "Managers/Loop/GameLoop.h"
#include "Managers/Save/Slots/SaveContainerData.h"
#include "Managers/Save/Slots/SaveGameData.h"

#include "IngredientFunctionLibary.h"
#include "LocalizationDescriptor.h"
#include "Ingredient/Container/ContainerSpawnerPoint.h"
#include "Ingredient/Container/BaseContainerActor.h"
#include "Ingredient/Container/IngredientContainerActor.h"
#include "Ingredient/Container/SeedContainerActor.h"

void UContainerSpawnerSystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	Collection.InitializeDependency<UGameLoop>();
}

void UContainerSpawnerSystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	
	if (!InWorld.GetMapName().Contains(TEXT("GAME_LEVEL"))) { return; }
	
	USaveSubSystem* SaveSubSystem = GetSaveSubSystem();
	if (!SaveSubSystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("ContainerSpawnerSystem: USaveSubSystem unavailable."));
		return; 
	}
	
	UGameLoop* GameLoop = InWorld.GetSubsystem<UGameLoop>();
	if (!IsValid(GameLoop)) { return; }
	
	USaveContainerData* ContainerData = SaveSubSystem->GetSave<USaveContainerData>();
	if (!IsValid(ContainerData)) { return; }
	
	USaveGameData* SaveData = SaveSubSystem->GetSave<USaveGameData>();
	if (!IsValid(SaveData)) { return; }
	
	FDaySnapshot CurrentSnapshot;
	GameLoop->GetDaySnapshot(CurrentSnapshot);
	
	TArray<FName> NewSymptoms = UIngredientFunctionLibary::SelectNewSymptoms(&InWorld,  SaveData->DaySnapshots, CurrentSnapshot);
	
	SaveSubSystem->OnNeedSave.AddUniqueDynamic(this, &UContainerSpawnerSystem::HandleNeedSave);
	
	Points.Reset();
	PointsByGuid.Reset();
	Containers.Reset();
	
	CollectSpawnPoints();
	RestoreContainers(ContainerData->Containers);
	SpawnNewContainers(NewSymptoms);
	
	OnContainerSpawned.Broadcast();
}

void UContainerSpawnerSystem::Deinitialize()
{
	if (USaveSubSystem* Save = GetSaveSubSystem())
	{
		Save->OnNeedSave.RemoveDynamic(this, &UContainerSpawnerSystem::HandleNeedSave);
	}
	
	Super::Deinitialize();
}

bool UContainerSpawnerSystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer)) { return false; }
	UWorld* World = Cast<UWorld>(Outer);
	if (!World) { return false; }
	EWorldType::Type WorldType = World->WorldType;
	return WorldType == EWorldType::PIE || WorldType == EWorldType::Game;
}

void UContainerSpawnerSystem::GetLevelContainers(TArray<ABaseContainerActor*>& OutContainers) const
{
	OutContainers.Reset(Containers.Num());
	for (const TObjectPtr<ABaseContainerActor>& C : Containers)
	{
		if (IsValid(C)) { OutContainers.Add(C.Get()); }
	}
}

void UContainerSpawnerSystem::CollectSpawnPoints()
{
	UWorld* World = GetWorld();
	if (!IsValid(World)) { return; }
	
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(World, AContainerSpawnerPoint::StaticClass(), FoundActors);

	Points.Reserve(FoundActors.Num());
	for (AActor* Actor : FoundActors)
	{
		if (AContainerSpawnerPoint* Point = Cast<AContainerSpawnerPoint>(Actor))
		{
			Points.Add(Point);
			
			const FGuid Guid = Point->GetGuid();
			if (Guid.IsValid())
			{
				PointsByGuid.Add(Guid, Point);
			}
		}
	}
	
	Points.Sort([](const AContainerSpawnerPoint& A, const AContainerSpawnerPoint& B)
	{
		return A.GetGuid() < B.GetGuid();
	});
}

void UContainerSpawnerSystem::RestoreContainers(const TArray<FContainerSaveData>& SavedData)
{
	Containers.Reserve(SavedData.Num());
	
	for (const FContainerSaveData& Data : SavedData)
	{
		TObjectPtr<AContainerSpawnerPoint>* FoundPoint = PointsByGuid.Find(Data.Guid);

		if (!FoundPoint || !IsValid(FoundPoint->Get())) { continue; }

		
		AContainerSpawnerPoint* Point = FoundPoint->Get();
		if (Point->IsEmpty())
		{
			if (ABaseContainerActor* C = Point->SpawnContainerBySavedData(Data)) { Containers.Add(C); }
		}
	}
}

void UContainerSpawnerSystem::SpawnNewContainers(const TArray<FName>& NewSymptoms)
{
	UWorld* World = GetWorld();
	if (!IsValid(World)) { return; }
	
	UGameLoop* GameLoop = World->GetSubsystem<UGameLoop>();
	if (!IsValid(GameLoop)) { return; }
	
	USaveSubSystem* Save = GetSaveSubSystem();
	if (!Save) { return; }
	
	FGameMetrics Metrics;
	GameLoop->GetGameMetrics(Metrics);
	
	USaveGameData* SaveGameData = Save->GetSave<USaveGameData>();
	if (!IsValid(SaveGameData)) { return; }
	const int32 WorldSeed = SaveGameData->WorldSeed;
	
	TArray<FName> NewIngredientNames;
	UIngredientFunctionLibary::GetIngredientsBySymptoms(World, NewSymptoms, NewIngredientNames);
	
	TArray<FName> RawIngredients;
	UIngredientFunctionLibary::GetIngredientRawVariants(World, NewIngredientNames, RawIngredients);
	
	TArray<FName> SeedIngredients;
	UIngredientFunctionLibary::GetIngredientSeedByIngredient(World, RawIngredients, SeedIngredients);
	
	TArray<FName> BasePotion;
	UIngredientFunctionLibary::GetBasePotions(World, Metrics.MaxClientSymptomCount, Metrics.HasDemonPrevious, BasePotion);
	RawIngredients.Append(BasePotion);
	
	for (const auto& IngredientName : RawIngredients)
	{
		AContainerSpawnerPoint* Container = GetSpawnPointByType(AIngredientContainerActor::StaticClass(), IngredientName);
		if (!IsValid(Container)) { continue; }
		
		if (ABaseContainerActor* C = Container->SpawnContainerToNewContent(IngredientName, WorldSeed)) { Containers.Add(C); }
	}
	
	for (const auto& SeedName : SeedIngredients)
	{
		AContainerSpawnerPoint* Container = GetSpawnPointByType(ASeedContainerActor::StaticClass(), SeedName);
		if (!IsValid(Container)) { continue; }
		
		if (ABaseContainerActor* C = Container->SpawnContainerToNewContent(SeedName, WorldSeed)) { Containers.Add(C); }
	}
}

AContainerSpawnerPoint* UContainerSpawnerSystem::GetSpawnPointByType(TSubclassOf<ABaseContainerActor> Type, const FName& DataRowName)
{
	for (const auto& P : Points)
	{
		if (P->CanHandleData(Type, DataRowName))
		{
			return P.Get();
		}
	}
	
	return nullptr;
}

USaveSubSystem* UContainerSpawnerSystem::GetSaveSubSystem() const
{
	UWorld* World = GetWorld();
	if (!World) {return nullptr; }
	
	UGameInstance* GameInstance = World->GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<USaveSubSystem>() : nullptr;
}

void UContainerSpawnerSystem::HandleNeedSave()
{
	USaveSubSystem* SaveSystem = GetSaveSubSystem();
	if (!IsValid(SaveSystem)) { return; }
	
	USaveContainerData* Data = SaveSystem->GetSave<USaveContainerData>();
	if (!IsValid(Data)) { return; }
	
	TArray<FContainerSaveData> ToSave;
	ToSave.Reserve(Containers.Num());
	
	for (const auto& C : Containers)
	{
		if (!IsValid(C)) { continue; }
		
		ToSave.Add(C->ExtractSaveData());
	}
	
	Data->Containers = ToSave;
}
