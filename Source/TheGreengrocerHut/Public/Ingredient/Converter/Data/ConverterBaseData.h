#pragma once

#include "CoreMinimal.h"
#include "ConverterRecipe.h"
#include "ConverterBaseData.generated.h"

UCLASS(Blueprintable, BlueprintType)
class THEGREENGROCERHUT_API UConverterBaseData : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Station")
    FText DisplayName;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Station")
    FText Description;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Station")
    TObjectPtr<UTexture2D> Icon;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Station")
    TArray<FConverterRecipe> RecipeArray;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
    TObjectPtr<USoundBase> ActionSuccessSound;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
    TObjectPtr<USoundBase> ActionFailSound;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
    TObjectPtr<USoundBase> FinishedSound;

    UFUNCTION(BlueprintPure)
    bool ContainsRecipe(FName IngredientRowName) const;

    UFUNCTION(BlueprintPure)
    const FConverterRecipe& GetRecipe(FName IngredientRowName) const;
};