#pragma once

#include "CoreMinimal.h"
#include "PageBookmark.h"
#include "ExitBookmark.generated.h"

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API AExitBookmark : public APageBookmark
{
	GENERATED_BODY()
	
protected:
	virtual void OnBookmarkClicked_Implementation() override;
};