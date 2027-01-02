#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GardenSaveSystem.generated.h"

class USaveSubSystem;
class AGardenBed;
struct FGardenSaveData;

UCLASS(BlueprintType, Blueprintable)
class THEGREENGROCERHUT_API UGardenSaveSystem : public UWorldSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	
private:
	void SetupGardenBeds(const TArray<FGardenSaveData>& SavedData);
	
	USaveSubSystem* GetSaveSubSystem() const;
	UFUNCTION() void HandleNeedSave();

private:
	UPROPERTY() TArray<TObjectPtr<AGardenBed>> Beds;
};
