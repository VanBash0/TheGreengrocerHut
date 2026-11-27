#include "Interaction/InteractableComponent.h"
#include "Components/PrimitiveComponent.h"

UInteractableComponent::UInteractableComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInteractableComponent::BeginPlay()
{
	Super::BeginPlay();
	
	if (ComponentsToHighlight.IsEmpty())
	{
		AActor* owner = GetOwner();
		
		if (!owner) { return; }
		
		owner->GetComponents(ComponentsToHighlight);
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
	for (const auto& c : ComponentsToHighlight)
	{
		if (!IsValid(c)) { continue; }
		
		c->SetRenderCustomDepth(bHighlighted);
		c->SetCustomDepthStencilValue(value);
	}
}
