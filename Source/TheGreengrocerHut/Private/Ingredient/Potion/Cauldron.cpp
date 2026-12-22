#include "Ingredient/Potion/Cauldron.h"

#include "Components/AudioComponent.h"
#include "Ingredient/IngredientActor.h"
#include "Interaction/InteractableComponent.h"

ACauldron::ACauldron()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	
	CauldronMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cauldron"));
	CauldronMesh->SetupAttachment(GetRootComponent());
	
	LadleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ladle"));
	LadleMesh->SetupAttachment(GetRootComponent());
	
	WorkSound = CreateDefaultSubobject<UAudioComponent>(TEXT("WorkSound"));
	WorkSound->SetupAttachment(GetRootComponent());
	
	Interactable = CreateDefaultSubobject<UInteractableComponent>(TEXT("Interactable"));
}

void ACauldron::BeginPlay()
{
	Super::BeginPlay();
	
	WaterMID = CauldronMesh->CreateDynamicMaterialInstance(1);
	WaterMID->K2_GetVectorParameterValue("FirstColor");
}

bool ACauldron::CanInteract_Implementation(const FInteractContext& Context) const
{
	return true;
	// if (Context.HeldItem)
	// {
	// 	if (AIngredientActor* Ingredient = Cast<AIngredientActor>(Context.HeldItem))
	// 	{
	// 		if (Ingredient->IngredientNameRef == PotionIngredientName)
	// 		{
	// 			//POTION
	// 		}
	// 		else
	// 		{
	// 			//TAKE
	// 		}
	// 	}
	// }
	// else
	// {
	// 	//Can Go To Interaction -> GO
	// }
}

void ACauldron::Interact_Implementation(const FInteractContext& Context)
{
	IInteractable::Interact_Implementation(Context);
}

#define LOCTEXT_NAMESPACE "Cauldron"
FText ACauldron::GetPrompt_Implementation(const FInteractContext& Context) const
{
	return FText::GetEmpty();
	// if (Context.HeldItem)
	// {
	// 	if (AIngredientActor* Ingredient = Cast<AIngredientActor>(Context.HeldItem))
	// 	{
	// 		return FText::Format(LOCTEXT("TakeIngredient", "Закинуть {0}"), Ingredient->GetIngredientData()->DisplayName);
	// 	}
	// }
	// else
	// {
	// 	return LOCTEXT("", "")
	// }
}
#undef LOCTEXT_NAMESPACE

void ACauldron::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

