#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Misc/Guid.h"
#include "SaveGardenData.generated.h"

USTRUCT(Blueprintable)
struct FGardenSaveData
{
	GENERATED_BODY()
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	FGuid Id;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	FName SeedRowName;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	int32 GrowDay = 0;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	int32 HarvestAmount = 0;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	bool bWatered = false;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	bool bWeeded = false;
};

UCLASS(Blueprintable)
class THEGREENGROCERHUT_API USaveGardenData : public USaveGame
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "Containers")
	TArray<FGardenSaveData> GardenBedsSave;
};
