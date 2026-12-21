#pragma once

#include "CoreMinimal.h"
#include "ConverterRecipe.h"
#include "Ingredient/Converter/Data/ConverterBaseData.h"
#include "ConverterCuttingBoardData.generated.h"

class UStaticMesh;
class UCurveFloat;
class UCameraShakeBase;

USTRUCT(BlueprintType)
struct FCutRecipe : public FConverterRecipe
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, EditAnywhere)
    TObjectPtr<USkeletalMesh> Mesh;
    
    UPROPERTY(BlueprintReadWrite, EditAnywhere)
    TObjectPtr<UAnimMontage> Montage;
};

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API UConverterCuttingBoardData : public UConverterBaseData
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Data")
    TArray<FCutRecipe> Recipes;

    const FCutRecipe* FindCutRecipe(FName FromRow) const;

    FName MakeCutName(int32 Index) const { return FName(*FString::Printf(TEXT("%s%02d"), *SectionPrefix, Index)); }
    
protected:
    virtual const FConverterRecipe* FindRecipe(FName FromRow) const override { return FindCutRecipe(FromRow); }
    
    virtual void GetAllRecipes(TArray<const FConverterRecipe*>& Out) const override { for (const FCutRecipe& R : Recipes) { Out.Add(&R); } }
    
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Meshes")
    TObjectPtr<UStaticMesh> BoardMesh;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Meshes")
    TObjectPtr<UStaticMesh> KnifeMesh;
    
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Line")
    TObjectPtr<UStaticMesh> CutLineMesh;
    
    UPROPERTY(EditAnywhere, Category="Line")
    FString SectionPrefix = TEXT("Cut_");

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
    TObjectPtr<USoundBase> HoverSound;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
    TObjectPtr<USoundBase> UnhoverSound;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
    TObjectPtr<USoundBase> GrabSound;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Audio")
    TObjectPtr<USoundBase> ReturnSound;
    
public:
    UPROPERTY(EditAnywhere, Category="Idle") float HoverLift = 2.0f;
    UPROPERTY(EditAnywhere, Category="Idle") float HoverPitch = -10.0f;
    
    UPROPERTY(EditAnywhere, Category="Idle") float MoveToStartTime = 0.35f;
    UPROPERTY(EditAnywhere, Category="Idle") float ReturnTime = 0.4f;
    UPROPERTY(EditAnywhere, Category="Idle") float KnifeArcHeight = 3.0f;
    
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Held") float KnifeHeight = 6.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Held", meta=(ClampMin="0", ClampMax="1")) float HeldParallaxScale = 0.15f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Held") FVector MoveAxis = FVector(0.0, 1.0, 0.0); 
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Held") FVector TiltAxis = FVector(0.0, 1.0, 0.0);
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Held") float FollowSpeed = 14.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Held") float RotationSpeed = 12.0f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Held") float HorizontalSensitivity = 0.3f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Held") float VerticalSensitivity = 6.0f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Held") float MaxOffsetHorizontal = 4.0f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Held") FFloatInterval MaxOffsetVertical = FFloatInterval(-4.0f, 10.0f);
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Held") float MaxRotationOffset = 8.0f;

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Swing", meta=(ClampMin="0", ClampMax="1")) float CutTolerance = 0.3f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Swing") float SwingWindow = 0.15f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Swing") float SwingMinDrop = 0.08f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Swing") float SwingMinSpeed = 0.6f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Swing") float SwingCooldown = 0.35f;

public:    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Strike") float StrikeDownTime = 0.07f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Strike") float StrikeUpTime = 0.18f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Strike") TObjectPtr<UCurveFloat> StrikeCurve;
    
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feel")
    TSubclassOf<UCameraShakeBase> CutShake;
    
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stain") 
    TObjectPtr<UMaterialInterface> SpotMaterial;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stain")
    FVector2D SpotSizeMin = FVector2D(4.f, 4.f);
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stain")
    FVector2D SpotSizeMax = FVector2D(8.f, 8.f);
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stain")
    float SpotLifeDelay = 6.f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stain")
    float SpotFadeTime = 2.f;

public:
#if WITH_EDITOR
    virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};