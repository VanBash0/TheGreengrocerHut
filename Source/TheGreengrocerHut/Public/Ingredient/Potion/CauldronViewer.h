#pragma once

#include "CoreMinimal.h"
#include "Common/Viewer/ActorViewer.h"
#include "CauldronViewer.generated.h"

class ACauldron;

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API ACauldronViewer : public AActorViewer
{
	GENERATED_BODY()

protected:
	virtual void MakeRuntimeSlots() override;
	virtual float GetParallaxScale() const override;
	
	virtual FTransform GetSlotViewTransform(int32 SlotIndex) const override;
	
private:
	TWeakObjectPtr<ACauldron> CurrentCauldron;
};
