#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ItemSource.generated.h"

class AActor;

UINTERFACE(MinimalAPI, Blueprintable)
class UItemSource : public UInterface
{
	GENERATED_BODY()
};

class THEGREENGROCERHUT_API IItemSource
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	bool CanTake() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	AActor* TakeItem();
};