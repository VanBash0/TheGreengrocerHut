#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Dialog/GuestDialogStructs.h"
#include "DlgMemory.h"
#include "SaveGuestData.generated.h"

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API USaveGuestData : public USaveGame
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "DialogData")
	TMap<FName, FGuestMetrics> GuestMetrics;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "DialogData")
	TMap<FGuid, FDlgHistory> DialogHistory;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "DialogData")
	TMap<EGuestFraction, int32> Reputation;
};
