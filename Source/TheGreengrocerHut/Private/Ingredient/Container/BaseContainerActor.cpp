#include "Ingredient/Container/BaseContainerActor.h"
#include "IngredientStructures.h"
#include "Components/DecalComponent.h"
#include "Interaction/InteractorComponent.h"
#include "Interaction/GrabbableComponent.h"
#include "Interaction/InteractableComponent.h"

ABaseContainerActor::ABaseContainerActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	MeshComp = GetStaticMeshComponent();
	MeshComp->SetMobility(EComponentMobility::Movable);
	
	Interactable = CreateDefaultSubobject<UInteractableComponent>(TEXT("Interactable"));
	
	DecalComponent = CreateDefaultSubobject<UDecalComponent>(TEXT("Label"));
	DecalComponent->SetupAttachment(RootComponent);
}

void ABaseContainerActor::BeginPlay()
{
	Super::BeginPlay();
}

void ABaseContainerActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ABaseContainerActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
	RefreshVisuals();
}

void ABaseContainerActor::Initialize()
{	
	if (!HasItemToTake()) { ResetToDefault(); return; }
	
	RefreshVisuals();
}

void ABaseContainerActor::RefreshVisuals()
{
	FIngredientContainerVariation Variation;
	UTexture2D* Icon = nullptr;
	if (!ExtractContainerVariation(Variation, Icon))
	{
		DecalComponent->SetVisibility(false);
		return;
	}

	MeshComp->SetStaticMesh(Variation.Mesh);
	DecalComponent->SetRelativeTransform(Variation.DecalTransform);

	if (!IsValid(DecalDynamicMaterial))
	{
		if (!IsValid(DecalComponent->GetDecalMaterial())) { return; }
		DecalDynamicMaterial = DecalComponent->CreateDynamicMaterialInstance();
	}

	DecalDynamicMaterial->SetTextureParameterValue(TEXT("Icon"), Icon);
	DecalComponent->SetVisibility(true);
}

void ABaseContainerActor::ResetToDefault()
{
	CurrentCount = 0;
	DecalComponent->SetVisibility(false);
}

bool ABaseContainerActor::CanInteract_Implementation(const FInteractContext& Context) const
{
	if (bLocked) { return false; }
	if (Context.Action != EInteractAction::Primary) { return false; }
	
	return IsValid(Context.HeldItem) ? CanHandleItem(Context.HeldItem) : HasItemToTake();
}

void ABaseContainerActor::Interact_Implementation(const FInteractContext& Context)
{
	if (IsValid(Context.HeldItem))
	{
		if (HasItemToTake())
		{
			if (!bInfinityCount) { CurrentCount++; }
		}
		else
		{
			InitializeByHeldObject(Context.HeldItem);
		}
		
		UseSound(true);
		OnGiven.Broadcast(Context.HeldItem);
		
		if (UGrabbableComponent* Dropped = Context.Interactor->Drop())
		{
			Dropped->GetOwner()->Destroy();
		}
	}
	else
	{
		UGrabbableComponent* Spawned = SpawnHeldItem(Context.Interactor->GetPointToSpawn());
		if (!IsValid(Spawned)) { return; }
		
		Context.Interactor->Grab(Spawned);
		
		if (!bInfinityCount)
		{
			CurrentCount--;
			if (CurrentCount <= 0) { ResetToDefault(); }
		}
		
		UseSound(false);
		
		OnTaken.Broadcast(Spawned);
	}
}

#define LOCTEXT_NAMESPACE "Container"

FText ABaseContainerActor::GetPrompt_Implementation(const FInteractContext& Context) const
{
	const FText ContentName = GetContentNameToShow();

	if (bInfinityCount)
	{
		return ContentName;
	}

	if (CurrentCount <= 0)
	{
		return LOCTEXT("Empty", "Пусто");
	}

	return FText::Format(LOCTEXT("CountFmt", "{0}: x{1}"), ContentName, FText::AsNumber(CurrentCount));
}

#undef LOCTEXT_NAMESPACE