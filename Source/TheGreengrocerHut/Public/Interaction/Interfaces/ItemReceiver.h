#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ItemReceiver.generated.h"

class AActor;

UINTERFACE(MinimalAPI, Blueprintable)
class UItemReceiver : public UInterface
{
	GENERATED_BODY()
};

class THEGREENGROCERHUT_API IItemReceiver
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	bool CanAccept(AActor* Item) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void Accept(AActor* Item);
};