#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ClientStruct.h"
#include "Symptom/SymptomStructures.h"
#include "SaveGameData.generated.h"

USTRUCT(BlueprintType)
struct THEGREENGROCERHUT_API FDaySnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	TArray<FName> DaySymptoms;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	TArray<FName> DemonSymptoms;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	TArray<FClient> DayClients;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	float VillageInfectionRate = 0.0f;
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
struct THEGREENGROCERHUT_API FGuestWeightData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float Weight = 1.0f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float DemonWeight = 1.0f;
};

USTRUCT(BlueprintType)
struct THEGREENGROCERHUT_API FGameMetrics
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	TMap<FName, FSymptomWithWeightsData> SymptomMetrics;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	TMap<FName, FGuestWeightData> GuestWeights;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	int32 MaxClientSymptomCount = 0;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	bool HasDemonPrevious = false;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	int32 DayNumber = 0;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	float HealingFactor = 1.0f;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	float KillingFactor = 1.0f;
};

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API USaveGameData : public USaveGame
{
	GENERATED_BODY()
	
public:
	virtual void PostInitProperties() override
	{
		Super::PostInitProperties();
		
		if (HasAnyFlags(RF_ClassDefaultObject)) { return; }

		WorldSeed = FMath::Rand();
	}
	
public:
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GameData")
	int32 WorldSeed = MAX_int32;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GameData")
	TArray<FDaySnapshot> DaySnapshots;

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "GameData")
	FGameMetrics LastDayMetrics;
};
