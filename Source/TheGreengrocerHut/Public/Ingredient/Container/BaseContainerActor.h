#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Interaction/Interfaces/Interactable.h"
#include "Managers/Save/Slots/SaveContainerData.h"
#include "BaseContainerActor.generated.h"

class UInteractableComponent;
class UGrabbableComponent;

class UDecalComponent;
class UMaterialInstanceDynamic;
class UTexture2D;

struct FIngredientContainerVariation;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnItemTaken, UGrabbableComponent*, Grabbable);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnItemGiven, UGrabbableComponent*, Grabbable);

UCLASS(BlueprintType, Abstract)
class THEGREENGROCERHUT_API ABaseContainerActor : public AStaticMeshActor, public IInteractable
{
	GENERATED_BODY()
	
public:
	static constexpr int32 DEFAULT_ITEM_COUNT = 5;
	
public:
	ABaseContainerActor();
	
	virtual void OnConstruction(const FTransform& Transform) override;
	
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	UFUNCTION(BlueprintCallable, Category = "Setters")
	void SetLock(bool bLock) { bLocked = bLock; }
	
public:
	virtual void Interact_Implementation(const FInteractContext& Context) override;
	virtual bool CanInteract_Implementation(const FInteractContext& Context) const override;
	virtual FText GetPrompt_Implementation(const FInteractContext& Context) const override;
	
protected:
	virtual void Initialize();
	virtual void RefreshVisuals();
	virtual void ResetToDefault();
	
	virtual bool ExtractContainerVariation(FIngredientContainerVariation& OutVariation, UTexture2D*& OutIcon) PURE_VIRTUAL(ABaseContainerActor::ExtractContainerVariation, return false;); 
	
public:
	virtual void InitializeBySavedData(const FContainerSaveData& SavedData) PURE_VIRTUAL(ABaseContainerActor::InitializeBySavedData, );
	
	virtual void InitializeByHeldObject(UGrabbableComponent* HeldItem) PURE_VIRTUAL(ABaseContainerActor::InitializeByHeldObject, ); 
	
	virtual int32 GetContainerVariationCountBeforeInitialize(UWorld* World, FName TargetDataRowName) const PURE_VIRTUAL(ABaseContainerActor::GetContainerVariationCountBeforeInitialize, return 0;);
	
public:
	FContainerSaveData ExtractSaveData() const
	{
		FContainerSaveData Temp = CurrentSavedData;
		Temp.Count = CurrentCount;
		return Temp;
	}
	
protected:
	virtual UGrabbableComponent* SpawnHeldItem(const FVector& SpawnPoint) PURE_VIRTUAL(ABaseContainerActor::SpawnHeldItem, return nullptr;);
	
	virtual void UseSound(bool bTaken) PURE_VIRTUAL(ABaseContainerActor::UseSound, );
	
protected:
	virtual bool HasItemToTake() const { return CurrentCount > 0 || bInfinityCount; }
	
	virtual bool CanHandleItem(UGrabbableComponent* HeldItem) const PURE_VIRTUAL(ABaseContainerActor::CanHandleItem, return false;);
	
	virtual FText GetContentNameToShow() const PURE_VIRTUAL(ABaseContainerActor::GetContentNameToShow, return FText::GetEmpty(););
	
protected:
	static int32 ResolveVariationIndex(int32 SavedIndex, int32 Num)
	{
		if (Num <= 0) { return INDEX_NONE; }
		return SavedIndex >= 0 ? SavedIndex % Num : 0;
	}
	
public:
	UPROPERTY(BlueprintAssignable, Category = "Event")
	FOnItemTaken OnTaken;
	
	UPROPERTY(BlueprintAssignable, Category = "Event")
	FOnItemGiven OnGiven;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	bool bInfinityCount = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	bool bLocked = false;
	
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Component")
	TObjectPtr<UStaticMeshComponent> MeshComp;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Component")
	TObjectPtr<UDecalComponent> DecalComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Component")
	TObjectPtr<UInteractableComponent> Interactable;

protected:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DecalDynamicMaterial;
	
protected:
	int32 CurrentCount = 0;
	FContainerSaveData CurrentSavedData;
};
