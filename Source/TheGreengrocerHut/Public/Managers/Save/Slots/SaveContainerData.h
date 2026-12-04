#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Misc/Guid.h"
#include "SaveContainerData.generated.h"

class ABaseContainerActor;

USTRUCT(BlueprintType)
struct THEGREENGROCERHUT_API FContainerSaveData
{
	GENERATED_BODY()
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	FGuid Guid;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	TSubclassOf<ABaseContainerActor> ContainerType;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	int32 VariationIndex = INDEX_NONE;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	FName DataRowName;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	int32 Count = 0;
};

UCLASS(Blueprintable)
class THEGREENGROCERHUT_API USaveContainerData : public USaveGame
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "Containers")
	TArray<FContainerSaveData> Containers;
};
