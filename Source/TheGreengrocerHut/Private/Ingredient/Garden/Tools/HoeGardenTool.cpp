#include "Ingredient/Garden/Tools/HoeGardenTool.h"

#include "Ingredient/Garden/GardenBed.h"

bool AHoeGardenTool::CanUseTool(const AGardenBed* Bed)
{
	return Bed->IsEmpty() && !Bed->GetCurrentState().bWeeded; 
}

FText AHoeGardenTool::GetUseText(const AGardenBed* Bed)
{
	return NSLOCTEXT("GardenTool", "Hoe", "Всполоть");
}

void AHoeGardenTool::UseTool(AGardenBed* Bed)
{
	Super::UseTool(Bed);
	
	Bed->GetCurrentState().bWeeded = true;
	Bed->UpdateVisual();
}
