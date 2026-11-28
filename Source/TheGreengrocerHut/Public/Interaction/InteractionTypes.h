#pragma once

#include "CoreMinimal.h"
#include "InteractionTypes.generated.h"

class AActor;
class UInteractorComponent;

UENUM(BlueprintType)
enum class EInteractAction : uint8
{ 
	None,
	Primary, 
	Secondary
};

USTRUCT(BlueprintType)
struct FInteractContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UInteractorComponent> Interactor = nullptr;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<AActor> HeldItem = nullptr;

	UPROPERTY(BlueprintReadOnly)
	EInteractAction Action = EInteractAction::Primary;
};