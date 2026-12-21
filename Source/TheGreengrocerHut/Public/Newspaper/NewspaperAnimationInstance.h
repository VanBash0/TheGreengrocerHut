#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "NewspaperAnimationInstance.generated.h"

class ANewspaperRoll;

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API UNewspaperAnimationInstance : public UAnimInstance
{
	GENERATED_BODY()
	
public:
	virtual void NativeInitializeAnimation() override;
	
protected:
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Newspaper", meta = (BlueprintThreadSafe))
	UPoseAsset* SelectPoseAssetByState() const;
	
protected:
	UFUNCTION() void HandleOnOpen();
	UFUNCTION() void HandleOnClose();
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	TObjectPtr<UAnimMontage> OpenMontage;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	TObjectPtr<UAnimMontage> CloseMontage;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	TObjectPtr<UPoseAsset> ClosedPose;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	TObjectPtr<UPoseAsset> OpenedPose;
	
protected:
	UPROPERTY(BlueprintReadOnly, Category = "Runtime")
	TWeakObjectPtr<ANewspaperRoll> Owning;
	
	UPROPERTY(BlueprintReadOnly, Category = "Runtime")
	bool bClosed = true;
};
