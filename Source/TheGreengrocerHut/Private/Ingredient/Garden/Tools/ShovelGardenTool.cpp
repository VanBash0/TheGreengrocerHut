#include "Ingredient/Garden/Tools/ShovelGardenTool.h"

#include "Ingredient/Garden/GardenBed.h"

bool AShovelGardenTool::CanUseTool(const AGardenBed* Bed)
{
	return !Bed->IsEmpty();
}

FText AShovelGardenTool::GetUseText(const AGardenBed* Bed)
{
	return NSLOCTEXT("GardenTool", "Shovel", "Выкопать");
}

void AShovelGardenTool::UseTool(AGardenBed* Bed)
{
	Super::UseTool(Bed);
	
	Bed->SetEmpty();
}
