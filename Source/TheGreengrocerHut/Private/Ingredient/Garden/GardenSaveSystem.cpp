#include "Ingredient/Garden/GardenSaveSystem.h"
#include "Ingredient/Garden/GardenBed.h"

#include "Kismet/GameplayStatics.h"

#include "Managers/Save/SaveSubSystem.h"
#include "Managers/Save/Slots/SaveGardenData.h"

void UGardenSaveSystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	
	if (!InWorld.GetMapName().Contains(TEXT("GAME_LEVEL"))) { return; }
	
	USaveSubSystem* SaveSubSystem = GetSaveSubSystem();
	if (!SaveSubSystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("ContainerSpawnerSystem: USaveSubSystem unavailable."));
		return; 
	}
	
	USaveGardenData* Data = SaveSubSystem->GetSave<USaveGardenData>();
	if (!IsValid(Data)) { return; }
	
	SaveSubSystem->OnNeedSave.AddUniqueDynamic(this, &UGardenSaveSystem::HandleNeedSave);
	
	Beds.Reset();
	
	SetupGardenBeds(Data->GardenBedsSave);
}

void UGardenSaveSystem::Deinitialize()
{
	if (USaveSubSystem* Save = GetSaveSubSystem())
	{
		Save->OnNeedSave.RemoveDynamic(this, &UGardenSaveSystem::HandleNeedSave);
	}
	
	Super::Deinitialize();
}

bool UGardenSaveSystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer)) { return false; }
	UWorld* World = Cast<UWorld>(Outer);
	if (!World) { return false; }
	EWorldType::Type WorldType = World->WorldType;
	return WorldType == EWorldType::PIE || WorldType == EWorldType::Game;
}

void UGardenSaveSystem::SetupGardenBeds(const TArray<FGardenSaveData>& SavedData)
{
	UWorld* World = GetWorld();
	if (!IsValid(World)) { return; }
	
	{
		TArray<AActor*> FoundActors;
		UGameplayStatics::GetAllActorsOfClass(World, AGardenBed::StaticClass(), FoundActors);
		
		Beds.Reserve(FoundActors.Num());
		for (AActor* Actor : FoundActors)
		{
			if (AGardenBed* Bed = Cast<AGardenBed>(Actor))
			{
				Beds.Add(Bed);
			}
		}
	}
	
	{
		TMap<FGuid, FGardenSaveData> Bind;
		for (const auto& S : SavedData) { Bind.Add(S.Id, S); }
		
		for (const auto& Bed : Beds)
		{
			FGuid ID = Bed->GetGuid();
			
			if (ID.IsValid() && Bind.Contains(ID))
			{
				Bed->InitializeBySavedData(*Bind.Find(ID));
			}
			else
			{
				Bed->SetEmpty();
			}
			
			Bed->MakeGrowStep();
		}
	}
}

void UGardenSaveSystem::HandleNeedSave()
{
	USaveSubSystem* SaveSystem = GetSaveSubSystem();
	if (!IsValid(SaveSystem)) { return; }
	
	USaveGardenData* Data = SaveSystem->GetSave<USaveGardenData>();
	if (!IsValid(Data)) { return; }
	
	TArray<FGardenSaveData> ToSave;
	ToSave.Reserve(Beds.Num());
	
	for (const auto& B : Beds)
	{
		if (!IsValid(B)) { continue; }
		
		ToSave.Add(B->ExtractSaveData());
	}
	
	Data->GardenBedsSave = ToSave;
}

USaveSubSystem* UGardenSaveSystem::GetSaveSubSystem() const
{
	UWorld* World = GetWorld();
	if (!World) {return nullptr; }
	
	UGameInstance* GameInstance = World->GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<USaveSubSystem>() : nullptr;
}