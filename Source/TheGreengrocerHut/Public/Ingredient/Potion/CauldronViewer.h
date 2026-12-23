// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Common/Viewer/ActorViewer.h"
#include "CauldronViewer.generated.h"

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API ACauldronViewer : public AActorViewer
{
	GENERATED_BODY()

protected:
	virtual void MakeRuntimeSlots() override {};
};
