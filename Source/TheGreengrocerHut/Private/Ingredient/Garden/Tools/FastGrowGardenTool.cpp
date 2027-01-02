#include "Ingredient/Garden/Tools/FastGrowGardenTool.h"

#include "Ingredient/Garden/GardenBed.h"

bool AFastGrowGardenTool::CanUseTool(const AGardenBed* Bed)
{
	return !Bed->IsEmpty();
}

FText AFastGrowGardenTool::GetUseText(const AGardenBed* Bed)
{
	return NSLOCTEXT("GardenTool", "FastGrow", "+1 день");
}

void AFastGrowGardenTool::UseTool(AGardenBed* Bed)
{
	Super::UseTool(Bed);
	
	Bed->MakeGrowStep();
}

