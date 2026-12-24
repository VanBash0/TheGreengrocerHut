#include "Ingredient/Potion/CauldronViewer.h"

#include "Ingredient/Potion/Cauldron.h"

void ACauldronViewer::MakeRuntimeSlots()
{
	for (const auto& Slot : BindSlots)
	{
		if (IsValid(Slot.SlotActor))
		{
			if (ACauldron* Cauldron = Cast<ACauldron>(Slot.SlotActor))
			{
				CurrentCauldron = Cauldron;
				return;
			}
		}
	}
}

float ACauldronViewer::GetParallaxScale() const
{
	return CurrentCauldron.IsValid() ? CurrentCauldron->GetParallaxScale() : 1.0f;
}
