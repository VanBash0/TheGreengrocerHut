#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Interaction/Interfaces/Interactable.h"
#include "BaseContainerActor.generated.h"

struct FContainerSaveData;
class UInteractableComponent;
class UGrabbableComponent;
class UDecalComponent;
class UMaterialInstanceDynamic;
class UTexture2D;
struct FIngredientContainerVariation;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnItemTaken, UGrabbableComponent*, Grabbable);

constexpr int32 DEFAULT_ITEM_COUNT = 5;

UCLASS(BlueprintType, Abstract)
class THEGREENGROCERHUT_API ABaseContainerActor : public AStaticMeshActor, public IInteractable
{
	GENERATED_BODY()
	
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
	virtual void InitializeByHeldObject(UGrabbableComponent* HeldItem) PURE_VIRTUAL(ABaseContainerActor::InitializeByHeldObject, ); 
	
	virtual void InitializeBySavedData(const FContainerSaveData& SavedData) PURE_VIRTUAL(ABaseContainerActor::InitializeBySavedData, );
	
	virtual void InitializeByNewData(FName DataName) PURE_VIRTUAL(ABaseContainerActor::InitializeByNewData, );
	
	virtual UGrabbableComponent* SpawnHeldItem(const FVector& SpawnPoint) PURE_VIRTUAL(ABaseContainerActor::SpawnHeldItem, return nullptr;);

protected:
	virtual bool HasItemToTake() const { return CurrentCount > 0 || bInfinityCount; }
	
	virtual bool CanHandleItem(UGrabbableComponent* HeldItem) const PURE_VIRTUAL(ABaseContainerActor::CanHandleItem, return false;);
	
	virtual FText GetContentNameToShow() const PURE_VIRTUAL(ABaseContainerActor::GetContentNameToShow, return FText::GetEmpty(););


public:
	UPROPERTY(BlueprintAssignable, Category = "Event")
	FOnItemTaken OnTaken;
	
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
};
