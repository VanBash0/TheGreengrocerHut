#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ClientStruct.h"
#include "DlgMemory.h"
#include "Misc/Guid.h"
#include "Symptom/SymptomStructures.h"
#include "SaveGameData.generated.h"

class ABaseContainerActor;

USTRUCT(BlueprintType)
struct FDaySnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	TArray<FName> DaySymptoms;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	TArray<FName> DemonSymptoms;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	TArray<FClient> DayClients;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	float VillageInfectionRate;
};

USTRUCT(BlueprintType)
struct FSymptomWithWeightsData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	EBodyPart BodyPart = EBodyPart::None;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float Weight = 1.0f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float DemonWeight = 1.0f;
};

USTRUCT(BlueprintType)
struct FGuestWeightData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float Weight = 1.0f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float DemonWeight = 1.0f;
};

USTRUCT(BlueprintType)
struct FGameMetrics
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	TMap<FName, FSymptomWithWeightsData> SymptomMetrics;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	TMap<FName, FGuestWeightData> GuestWeights;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	int MaxClientSymptomCount;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	bool HasDemonPrevious;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	int DayNumber;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	float HealingFactor;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	float KillingFactor;
};

USTRUCT(BlueprintType)
struct FContainerSaveData
{
	GENERATED_BODY()
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	FGuid Guid;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	TSubclassOf<ABaseContainerActor> ContainerType;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	FName DataRowName;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	int32 Count;
};

UCLASS(BlueprintType)
class USaveGameData : public USaveGame
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GameData")
	TArray<FDaySnapshot> DaySnapshots;

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GameData")
	FGameMetrics LastDayMetrics;

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "DialogData")
	TMap<FName, FGuestMetrics> GuestMetrics;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "Containers")
	TArray<FContainerSaveData> Containers;

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "DialogData")
	TMap<FGuid, FDlgHistory> DialogHistory;

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "Reputation")
	TMap<EGuestFraction, int32> Reputation;
};
