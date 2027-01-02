#pragma once

#include "CoreMinimal.h"
#include "Ingredient/Garden/Tools/BaseGardenTool.h"
#include "HoeGardenTool.generated.h"

UCLASS(Blueprintable)
class THEGREENGROCERHUT_API AHoeGardenTool : public ABaseGardenTool
{
	GENERATED_BODY()
	
public:
	virtual bool CanUseTool(const AGardenBed* Bed) override;
	virtual FText GetUseText(const AGardenBed* Bed) override;
	virtual void UseTool(AGardenBed* Bed) override;
};
