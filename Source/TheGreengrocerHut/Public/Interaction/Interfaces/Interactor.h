#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Interaction/InteractionTypes.h"
#include "Interaction/InteractorComponent.h"
#include "Interactor.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UInteractor : public UInterface
{
	GENERATED_BODY()
};

class THEGREENGROCERHUT_API IInteractor
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	UInteractorComponent* GetInteractor() const;
};