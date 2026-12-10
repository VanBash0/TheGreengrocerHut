#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ViewerSlotActor.generated.h"

class UBoxComponent;
class AActorViewer;

UINTERFACE(BlueprintType)
class UViewerSlotActor : public UInterface
{
	GENERATED_BODY()
};

class THEGREENGROCERHUT_API IViewerSlotActor
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Slot|Getter")
	AActor* GetActor();
	
	UFUNCTION(BlueprintNativeEvent, Category = "Slot|Getter")
	const UBoxComponent* ViewZone() const;

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Slot|Behaviour")
	void SetViewer(AActorViewer* Viewer);
	
	UFUNCTION(BlueprintNativeEvent, Category = "Slot|Behaviour")
	void OnViewerEnter();
	
	UFUNCTION(BlueprintNativeEvent, Category = "Slot|Behaviour")
	void OnViewerExit();
};
