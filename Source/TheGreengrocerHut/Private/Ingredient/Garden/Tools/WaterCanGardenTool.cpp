#include "Ingredient/Garden/Tools/WaterCanGardenTool.h"

#include "Ingredient/Garden/GardenBed.h"

bool AWaterCanGardenTool::CanUseTool(const AGardenBed* Bed)
{
	return Bed->GetCurrentState().bWeeded && !Bed->GetCurrentState().bWatered;
}

FText AWaterCanGardenTool::GetUseText(const AGardenBed* Bed)
{
	return NSLOCTEXT("GardenTool", "WaterCan", "Полить");
}

void AWaterCanGardenTool::UseTool(AGardenBed* Bed)
{
	Super::UseTool(Bed);
	
	Bed->GetCurrentState().bWatered = true;
	Bed->UpdateVisual();
}
