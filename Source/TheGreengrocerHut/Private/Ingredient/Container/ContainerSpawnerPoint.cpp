#include "Ingredient/Container/ContainerSpawnerPoint.h"

#include "IngredientFunctionLibary.h"
#include "SaveGameData.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Ingredient/IngredientActor.h"
#include "Ingredient/Container/BaseContainerActor.h"
#include "Ingredient/Container/IngredientContainerActor.h"
#include "Ingredient/Container/SeedContainerActor.h"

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
	
	if (Id.IsValid()) { return; }
	
	Id = FGuid::NewGuid();
}

ABaseContainerActor* AContainerSpawnerPoint::SpawnContainerBySavedData(const FContainerSaveData& SaveData)
{
	if (!IsEmpty() || SaveData.Guid != Id || SaveData.ContainerType != SpawnedActorType) { return nullptr; }
	
	CurrentContainer = GetWorld()->SpawnActor<ABaseContainerActor>(SaveData.ContainerType, GetActorLocation(), GetActorRotation());
	if (!IsValid(CurrentContainer)) { return nullptr; }
	
	if (bOverrideInfinityField) { CurrentContainer->bInfinityCount = true; }
	
	CurrentContainer->InitializeBySavedData(SaveData);
	
	bUsed = true;
	
	return CurrentContainer.Get();
}

ABaseContainerActor* AContainerSpawnerPoint::SpawnContainerToNewContent(const FName& ContentDataName)
{
	if (!IsEmpty()) { return nullptr; }
	
	CurrentContainer = GetWorld()->SpawnActor<ABaseContainerActor>(SpawnedActorType, GetActorLocation(), GetActorRotation());
	if (!IsValid(CurrentContainer)) { return nullptr; }
	
	if (bOverrideInfinityField) { CurrentContainer->bInfinityCount = true; }
	
	CurrentContainer->InitializeByNewData(ContentDataName);
	
	bUsed = true;
	
	return CurrentContainer.Get();
}

bool AContainerSpawnerPoint::CanHandleData(const TSubclassOf<ABaseContainerActor>& ActorType, const FName& DataRowName) const
{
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
