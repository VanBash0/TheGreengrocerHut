#pragma once

#include "CoreMinimal.h"
#include "BaseGardenTool.h"
#include "WaterCanGardenTool.generated.h"

UCLASS(Blueprintable)
class THEGREENGROCERHUT_API AWaterCanGardenTool : public ABaseGardenTool
{
	GENERATED_BODY()

public:
	virtual bool CanUseTool(const AGardenBed* Bed) override;
	virtual FText GetUseText(const AGardenBed* Bed) override;
	virtual void UseTool(AGardenBed* Bed) override;
};
