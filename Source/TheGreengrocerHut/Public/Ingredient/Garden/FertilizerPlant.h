#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "FertilizerPlant.generated.h"

class UGrabbableComponent;

UCLASS(Blueprintable)
class THEGREENGROCERHUT_API AFertilizerPlant : public AStaticMeshActor
{
	GENERATED_BODY()

public:
	AFertilizerPlant();
	
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Component") TObjectPtr<UGrabbableComponent> Grabbable;
};
