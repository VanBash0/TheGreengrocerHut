#pragma once

#include "CoreMinimal.h"
#include "Ingredient/Converter/Data/ConverterBaseData.h"
#include "ConverterCuttingBoardData.generated.h"

class UStaticMesh;
class UCurveFloat;
class UCameraShakeBase;

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API UConverterCuttingBoardData : public UConverterBaseData
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Meshes")
    TObjectPtr<UStaticMesh> BoardMesh;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Meshes")
    TObjectPtr<UStaticMesh> KnifeMesh;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Knife")
    float KnifeHeight = 6.0f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Knife")
    float FollowSpeed = 14.0f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Knife")
    float RotationSpeed = 12.0f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Knife")
    float MaxOffset = 4.0f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Knife", meta=(ClampMin="0", ClampMax="1"))
    float OffsetSensitivity = 0.3f;                      

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Knife")
    float YawPerCm = 4.f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Swing")
    float SwingWindow = 0.15f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Swing")
    float SwingMinDrop = 0.08f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Swing")
    float SwingMinSpeed = 0.6f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Swing")
    float SwingCooldown = 0.35f;

    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Strike")
    float StrikeDownTime = 0.07f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Strike")
    float StrikeUpTime = 0.18f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Strike")
    TObjectPtr<UCurveFloat> StrikeCurve;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feel")
    TSubclassOf<UCameraShakeBase> CutShake;
};