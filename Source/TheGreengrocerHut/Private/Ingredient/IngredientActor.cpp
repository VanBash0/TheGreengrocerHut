#include "Ingredient/IngredientActor.h"
#include "Interaction/GrabbableComponent.h"
#include "GameProjectSettings.h"
#include "IngredientFunctionLibary.h"

AIngredientActor::AIngredientActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	MeshComp = GetStaticMeshComponent();
	MeshComp->SetMobility(EComponentMobility::Movable);
	
	GrabbableComponent = CreateDefaultSubobject<UGrabbableComponent>(TEXT("Grabbable"));
}

void AIngredientActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
	const UWorld* World = GetWorld();
	if (!IsValid(World) || World->IsGameWorld()) { return; }
	
	if (IngredientNameRef.RowName.IsNone()) { return; }
	
	const UGameProjectSettings* ProjectSettings = GetDefault<UGameProjectSettings>();
	if (!IsValid(ProjectSettings)) { return; }
	
	const UDataTable* IngredientTable = ProjectSettings->IngredientTable.LoadSynchronous();
	if (!IsValid(IngredientTable)) { return; }
	
	static const FString Context(TEXT("IngredientActor::Construct"));
	FIngredient* IngredientData = IngredientTable->FindRow<FIngredient>(IngredientNameRef.RowName, Context);
	
	if (IngredientData)
	{
		MeshComp->SetStaticMesh(IngredientData->Mesh);
	}
}

void AIngredientActor::BeginPlay()
{
	Super::BeginPlay();

	if (IngredientNameRef.RowName.IsNone()) { return; }
	InitializeByRowName(IngredientNameRef.RowName);
}

bool AIngredientActor::InitializeByRowName(FName RowName)
{
	bool bFound = false;
	const FIngredient& Data = UIngredientFunctionLibary::GetIngredientByRowName(GetWorld(), RowName, bFound);
	if (!bFound) { return false; }

	IngredientNameRef.RowName = RowName;
	Initialize(Data);
	return true;
}

void AIngredientActor::Initialize(const FIngredient& Data)
{
	CurrentData = &Data;

	MeshComp->SetStaticMesh(Data.Mesh);

	GrabbableComponent->HitSound = Data.SFX;
	GrabbableComponent->DefaultPrompt = Data.DisplayName;
}
