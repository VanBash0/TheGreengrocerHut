#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Interaction/Interfaces/Interactable.h"
#include "BaseGardenTool.generated.h"

class AGardenBed;
class UGrabbableComponent;

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API ABaseGardenTool : public AStaticMeshActor
{
	GENERATED_BODY()

public:
	ABaseGardenTool();
	
	virtual bool CanUseTool(const AGardenBed* Bed) PURE_VIRTUAL(ABaseGardenTool::CanUseTool, return false;);
	virtual FText GetUseText(const AGardenBed* Bed) PURE_VIRTUAL(ABaseGardenTool::GetUseText, return FText::GetEmpty(););
	virtual void UseTool(AGardenBed* Bed);
	
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Settings") TObjectPtr<USoundBase> UseSound;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component") TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Component") TObjectPtr<UGrabbableComponent> Grabbable;
};
