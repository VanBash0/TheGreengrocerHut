#include "Newspaper/NewspaperAnimationInstance.h"

#include "Newspaper/NewspaperRoll.h"

void UNewspaperAnimationInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	
	AActor* Actor = GetOwningActor();
	if (!IsValid(Actor)) { return; }
	
	if (ANewspaperRoll* Roll = Cast<ANewspaperRoll>(Actor))
	{
		Owning = Roll;
		
		Owning->OnNewspaperOpen.AddUniqueDynamic(this, &UNewspaperAnimationInstance::HandleOnOpen);
		Owning->OnNewspaperClose.AddUniqueDynamic(this, &UNewspaperAnimationInstance::HandleOnClose);
	}
}

UPoseAsset* UNewspaperAnimationInstance::SelectPoseAssetByState() const
{
	return bClosed ? ClosedPose : OpenedPose;
}

void UNewspaperAnimationInstance::HandleOnOpen()
{
	if (!Owning.IsValid()) { return; }
	
	Montage_Play(OpenMontage);
	
	FTimerHandle TimerHandle;
	GetWorld()->GetTimerManager().SetTimer(
		TimerHandle,
		FTimerDelegate::CreateLambda([this]()
		{
			bClosed = false;
		}),
		0.5f,
		false
	);
}

void UNewspaperAnimationInstance::HandleOnClose()
{
	if (!Owning.IsValid()) { return; }
	
	Montage_Play(CloseMontage);
}
