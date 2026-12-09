#pragma once

#include "CoreMinimal.h"
#include "Ingredient/Converter/Actor/Base/ConverterBase.h"
#include "Ingredient/Converter/Data/ConverterCuttingBoardData.h"
#include "CuttingBoardConverter.generated.h"

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API ACuttingBoardConverter : public AConverterBase
{
	GENERATED_BODY()

public:
	ACuttingBoardConverter();
	
	virtual void OnConstruction(const FTransform& Transform) override;

public:
	virtual const UConverterBaseData* GetConverterData() const override { return BoardData.Get(); }
	
public:
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UStaticMeshComponent> BoardMesh;
	
public:
	UPROPERTY(EditDefaultsOnly, Category = "Settings|Data")
	TObjectPtr<UConverterCuttingBoardData> BoardData;
};
