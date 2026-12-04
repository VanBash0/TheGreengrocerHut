#include "Ingredient/Container/ContainerSpawnerPoint.h"

#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"

#include "Managers/Save/Slots/SaveContainerData.h"
#include "IngredientFunctionLibary.h"
#include "Ingredient/IngredientActor.h"
#include "Ingredient/Container/BaseContainerActor.h"
#include "Ingredient/Container/IngredientContainerActor.h"
#include "Ingredient/Container/SeedContainerActor.h"

static int32 PickVariationIndex(int32 WorldSeed, const FGuid& PointGuid, FName Salt, int32 Num)
{
	if (Num <= 0) { return INDEX_NONE; }

	uint32 H = HashCombineFast(GetTypeHash(PointGuid), (uint32)WorldSeed);
	H = HashCombineFast(H, GetTypeHash(Salt.ToString()));

	H ^= H >> 16; H *= 0x85ebca6b;
	H ^= H >> 13; H *= 0xc2b2ae35;
	H ^= H >> 16;

	return (int32)(H % (uint32)Num);
}

AContainerSpawnerPoint::AContainerSpawnerPoint()
{
	PrimaryActorTick.bCanEverTick = false;
	
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	
	BoxComp = CreateDefaultSubobject<UBoxComponent>(TEXT("BOX"));
	BoxComp->SetupAttachment(Root);
	
	BoxComp->SetBoxExtent(FVector(5.0f));
	BoxComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoxComp->SetRelativeLocation(FVector(2.5f));
	BoxComp->SetHiddenInGame(true);
	
	ArrowComp = CreateDefaultSubobject<UArrowComponent>(TEXT("ARROW"));
	ArrowComp->SetupAttachment(BoxComp);
	
	ArrowComp->SetRelativeLocation(FVector::ZeroVector);
	ArrowComp->SetRelativeRotation(FRotator::MakeFromEuler(FVector(0.0, 0.0, 90.0)));
	ArrowComp->ArrowLength = 50.0f;
	ArrowComp->ArrowSize = 0.5f;
}

void AContainerSpawnerPoint::OnConstruction(const FTransform& Transform)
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
void AContainerSpawnerPoint::PostEditImport()
{
	Super::PostEditImport();
	Id.Invalidate();
}
#endif

ABaseContainerActor* AContainerSpawnerPoint::SpawnContainerBySavedData(const FContainerSaveData& SaveData)
{
	if (!IsEmpty() || !SpawnedActorType) { return nullptr; }
	if (SaveData.Guid != Id || SaveData.ContainerType != SpawnedActorType) { return nullptr; }

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	
	CurrentContainer = GetWorld()->SpawnActor<ABaseContainerActor>(SaveData.ContainerType, GetActorLocation(), GetActorRotation(), Params);
	if (!IsValid(CurrentContainer)) { return nullptr; }
	
	if (bOverrideInfinityField) { CurrentContainer->bInfinityCount = true; }
	
	CurrentContainer->InitializeBySavedData(SaveData);

	bUsed = true;
	return CurrentContainer.Get();
}

ABaseContainerActor* AContainerSpawnerPoint::SpawnContainerToNewContent(const FName& ContentDataName, int32 WorldSeed)
{
	if (!IsEmpty() || !SpawnedActorType) { return nullptr; }

	const ABaseContainerActor* CDO = SpawnedActorType->GetDefaultObject<ABaseContainerActor>();
	const int32 VariationCount = CDO->GetContainerVariationCountBeforeInitialize(GetWorld(), ContentDataName);
	const int32 VariationIndex = PickVariationIndex(WorldSeed, Id, ContentDataName, VariationCount);

	FContainerSaveData NewData;
	NewData.Guid = Id;
	NewData.ContainerType = SpawnedActorType;
	NewData.VariationIndex = VariationIndex;
	NewData.DataRowName = ContentDataName;
	NewData.Count = ABaseContainerActor::DEFAULT_ITEM_COUNT;

	return SpawnContainerBySavedData(NewData);
}

bool AContainerSpawnerPoint::CanHandleData(const TSubclassOf<ABaseContainerActor>& ActorType, const FName& DataRowName) const
{
	if (!SpawnedActorType) { return false; }
	if (!IsEmpty()) { return false; }
	if (!SpawnedActorType->IsChildOf(ActorType)) { return false; }
	
	if (bHasSpecialContainerType)
	{
		TSoftObjectPtr<UIngredientContainer> Container = nullptr;
		
		if (ActorType == AIngredientContainerActor::StaticClass())
		{
			bool bFound = false;
			const FIngredient& Ingredient = UIngredientFunctionLibary::GetIngredientByRowName(GetWorld(), DataRowName, bFound);
			if (!bFound) { return false; }
			
			Container = Ingredient.Container;
		}
		else if (ActorType == ASeedContainerActor::StaticClass())
		{
			bool bFound = false;
			const FIngredientSeed& Seed = UIngredientFunctionLibary::GetIngredientSeedByRowName(GetWorld(), DataRowName, bFound);
			if (!bFound) { return false; }
			
			Container = Seed.Info.SeedContainer;
		}
		
		return Container.IsNull() || Container.ToSoftObjectPath() == SpawnedContainerType.ToSoftObjectPath();
	}
	
	return true;
}
