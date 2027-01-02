#include "Ingredient/Garden/IngredientSeedActor.h"

#include "GameProjectSettings.h"
#include "Ingredient/Garden/GardenStructures.h"
#include "IngredientFunctionLibary.h"
#include "Interaction/GrabbableComponent.h"

AIngredientSeedActor::AIngredientSeedActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	MeshComp = GetStaticMeshComponent();
	MeshComp->SetMobility(EComponentMobility::Movable);
	
	GrabbableComponent = CreateDefaultSubobject<UGrabbableComponent>(TEXT("Grabbable"));
}

void AIngredientSeedActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
	const UWorld* World = GetWorld();
	if (!IsValid(World) || World->IsGameWorld()) { return; }
	
	if (SeedRowName.IsNone()) { return; }
	
	const UGameProjectSettings* ProjectSettings = GetDefault<UGameProjectSettings>();
	if (!IsValid(ProjectSettings)) { return; }
	
	const UDataTable* SeedTable = ProjectSettings->IngredientSeedTable.LoadSynchronous();
	if (!IsValid(SeedTable)) { return; }
	
	static const FString Context(TEXT("IngredientActor::Construct"));
	FIngredientSeed* SeedData = SeedTable->FindRow<FIngredientSeed>(SeedRowName, Context);
	
	if (SeedData)
	{
		MeshComp->SetStaticMesh(SeedData->Info.Mesh);
	}
}

void AIngredientSeedActor::BeginPlay()
{
	Super::BeginPlay();
	
	if (SeedRowName.IsNone()) { return; }
	InitializeByRowName(SeedRowName);
}

void AIngredientSeedActor::Initialize(const FIngredientSeed& Data)
{
	CurrentData = &Data;

	MeshComp->SetStaticMesh(Data.Info.Mesh);

	GrabbableComponent->HitSound = Data.Info.SFX;
	GrabbableComponent->DefaultPrompt = Data.Info.Name;
}

bool AIngredientSeedActor::InitializeByRowName(FName RowName)
{
	bool bFound = false;
	const FIngredientSeed& Data = UIngredientFunctionLibary::GetIngredientSeedByRowName(GetWorld(), RowName, bFound);
	if (!bFound) { return false; }

	SeedRowName = RowName;
	Initialize(Data);
	return true;
}

#if WITH_EDITOR
TArray<FName> AIngredientSeedActor::GetEditorRowDataNames() const
{
	const UGameProjectSettings* ProjectSettings = GetDefault<UGameProjectSettings>();
	if (!IsValid(ProjectSettings)) { return {}; }
	
	const UDataTable* SeedTable = ProjectSettings->IngredientSeedTable.LoadSynchronous();
	if (!IsValid(SeedTable)) { return {}; }
	
	return SeedTable->GetRowNames();
}
#endif
