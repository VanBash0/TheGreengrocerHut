#include "Interaction/InteractableComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/WidgetComponent.h"

UInteractableComponent::UInteractableComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInteractableComponent::BeginPlay()
{
	Super::BeginPlay();
	
	AActor* owner = GetOwner();
		
	if (!owner) { return; }
	
	if (ComponentsToHighlight.IsEmpty())
	{
		TArray<UPrimitiveComponent*> Result;
		owner->GetComponents(Result);
		
		for (const auto& Comp : Result)
		{
			if (Comp->IsA<UWidgetComponent>()) { continue; }
			
			HighlightArray.Add(Comp);
		}
	}
	else
	{
		for (const auto& Comp : ComponentsToHighlight)
		{
			if (UPrimitiveComponent* Primite = Cast<UPrimitiveComponent>(Comp.GetComponent(owner)))
			{
				HighlightArray.Add(Primite);
			}
		}	
	}
}

void UInteractableComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetHighlighted(false);
	
	Super::EndPlay(EndPlayReason);
}

void UInteractableComponent::NotifyFocused()
{
	if (SetHighlighted(true)) { OnFocusedChanged.Broadcast(true);}
}

void UInteractableComponent::NotifyUnfocused()
{
	if (SetHighlighted(false)) { OnFocusedChanged.Broadcast(false);}
}

void UInteractableComponent::NotifyInteracted(EInteractAction Action)
{
	OnInteracted.Broadcast(Action);
}

bool UInteractableComponent::SetHighlighted(bool bOn)
{
	if (bOn == bHighlighted) { return false; }

	bHighlighted = bOn;
	
	UpdateStencilValue();
	
	return true;
}

void UInteractableComponent::UpdateStencilValue() const
{
	int32 value = bHighlighted ? HighlightedDepthStencilValue : 0;
	for (const auto& c : HighlightArray)
	{
		if (!IsValid(c)) { continue; }
		
		c->SetRenderCustomDepth(bHighlighted);
		c->SetCustomDepthStencilValue(value);
	}
}
