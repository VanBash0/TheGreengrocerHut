#include "Ingredient/Converter/Actor/Base/ConverterBase.h"

#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"

#include "Ingredient/Converter/Data/ConverterBaseData.h"
#include "Ingredient/IngredientActor.h"
#include "Interaction/InteractableComponent.h"
#include "Interaction/GrabbableComponent.h"

AConverterBase::AConverterBase()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	IngredientSlot = CreateDefaultSubobject<USceneComponent>(TEXT("IngredientSlot"));
	IngredientSlot->SetupAttachment(Root);

	InteractableComponent = CreateDefaultSubobject<UInteractableComponent>(TEXT("InteractableComponent"));
}

bool AConverterBase::CanAccept(FName IngredientRowName) const
{
	if (HasIngredient()) { return false; }
	
	UConverterBaseData* Data = GetData();
	return Data && Data->ContainsRecipe(IngredientRowName);
}

bool AConverterBase::InsertIngredient(AIngredientActor* Ingredient, FName IngredientRowName)
{
	if (!IsValid(Ingredient) || !CanAccept(IngredientRowName)) { return false; }

	CurrentReciep = &GetData()->GetRecipe(IngredientRowName);
	
	ActionsDone = 0;
	Progress = 0.f;

	IngredientActor = Ingredient;
	Ingredient->AttachToComponent(IngredientSlot, FAttachmentTransformRules::SnapToTargetNotIncludingScale);

	OnIngredientInserted();
	
	return true;
}

void AConverterBase::Activate()
{
	bActive = true;
	SetActorTickEnabled(true);
	
	OnActivated();
}

void AConverterBase::Deactivate()
{
	OnDeactivated();
	
	bActive = false;
	SetActorTickEnabled(false);
}

bool AConverterBase::CanInteract_Implementation(const FInteractContext& Context) const
{
	if (!IsValid(Context.HeldItem)) { return false; }
	
	if (AIngredientActor* Ingredient = Cast<AIngredientActor>(Context.HeldItem->GetOwner()))
	{
		return  CanAccept(Ingredient->IngredientNameRef.RowName);
	}
	
	return false;
}

void AConverterBase::Interact_Implementation(const FInteractContext& Context)
{
	if (!CanInteract(Context)) { return; }
	
	IngredientActor = Cast<AIngredientActor>(Context.HeldItem->GetOwner());
	if (!IsValid(IngredientActor)) { return; }
}

FText AConverterBase::GetPrompt_Implementation(const FInteractContext& Context) const
{
	return IInteractable::GetPrompt_Implementation(Context);
}


void AConverterBase::RegisterAction()
{
	if (!HasIngredient()) { return; }

	++ActionsDone;
	Progress = FMath::Clamp(static_cast<float>(ActionsDone) / CurrentReciep->UseAmount, 0.f, 1.f);
	OnProgress.Broadcast(Progress);

	if (ActionsDone >= CurrentReciep->UseAmount)
	{
		Finish();
	}
}

void AConverterBase::Finish()
{
	OnConverterFinished();
	OnFinished.Broadcast(CurrentReciep->To.RowName);

	IngredientActor = nullptr;
	ActionsDone = 0;
	Progress = 0.f;
}