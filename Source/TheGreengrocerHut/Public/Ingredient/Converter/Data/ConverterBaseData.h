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
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
    TObjectPtr<USoundBase> ActionSuccessSound;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
    TObjectPtr<USoundBase> ActionFailSound;
    
public:
    UFUNCTION(BlueprintPure)
    bool ContainsRecipe(FName FromRow) const { return FindRecipe(FromRow) != nullptr; }
    
    UFUNCTION(BlueprintPure)
    const FConverterRecipe& GetRecipe(FName FromRow) const;

    void ForEachRecipe(TFunctionRef<void(const FConverterRecipe&)> Fn) const;
    
protected:
    virtual const FConverterRecipe* FindRecipe(FName FromRow) const PURE_VIRTUAL(UConverterBaseData::FindRecipe, return nullptr;);
    
    virtual void GetAllRecipes(TArray<const FConverterRecipe*>& Out) const PURE_VIRTUAL(UConverterBaseData::GetAllRecipes, );
};