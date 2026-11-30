#include "Ingredient/Container/ContainerSpawnerSystem.h"
#include "Kismet/GameplayStatics.h"
#include "GameLoop.h"
#include "SaveGameData.h"
#include "IngredientFunctionLibary.h"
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

	UGameLoop* GameLoop = InWorld.GetSubsystem<UGameLoop>();
	if (!IsValid(GameLoop)) { return; }
	
	USaveGameData* SaveData = GameLoop->GetSavedData();
	if (!IsValid(SaveData)) { return; }
	
	FDaySnapshot CurrentSnapshot;
	GameLoop->GetDaySnapshot(CurrentSnapshot);
	
	TArray<FName> NewSymptoms = UIngredientFunctionLibary::SelectNewSymptoms(&InWorld, SaveData->DaySnapshots, CurrentSnapshot);
	
	Points.Reset();
	PointsByGuid.Reset();
	Containers.Reset();
	
	CollectSpawnPoints();
	RestoreContainers(SaveData->Containers);
	SpawnNewContainers(NewSymptoms);
}

void UContainerSpawnerSystem::Deinitialize()
{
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
			Containers.Add(Point->SpawnContainerBySavedData(Data));
		}
	}
}

void UContainerSpawnerSystem::SpawnNewContainers(const TArray<FName>& NewSymptoms)
{
	UWorld* World = GetWorld();
	if (!IsValid(World)) { return; }
	
	UGameLoop* GameLoop = World->GetSubsystem<UGameLoop>();
	if (!IsValid(GameLoop)) { return; }
		
	FGameMetrics Metrics;
	GameLoop->GetGameMetrics(Metrics);
	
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
		
		Containers.Add(Container->SpawnContainerToNewContent(IngredientName));
	}
	
	for (const auto& SeedName : SeedIngredients)
	{
		AContainerSpawnerPoint* Container = GetSpawnPointByType(ASeedContainerActor::StaticClass(), SeedName);
		if (!IsValid(Container)) { continue; }
		
		Containers.Add(Container->SpawnContainerToNewContent(SeedName));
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
