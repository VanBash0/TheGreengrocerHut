#pragma once

#include "CoreMinimal.h"
#include "Ingredient/Container/BaseContainerActor.h"
#include "IngredientContainerActor.generated.h"

struct FIngredient;
class AIngredientActor;

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API AIngredientContainerActor : public ABaseContainerActor
{
	GENERATED_BODY()

public:
	AIngredientContainerActor();
	
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	
public:
	UFUNCTION(BlueprintCallable, Category = "Getter")
	void GetIngredientName(FName& OutName) const { OutName = DataRowName; }
	
public:
	virtual void InitializeByHeldObject(UGrabbableComponent* HeldItem) override;
	virtual void InitializeBySavedData(const FContainerSaveData& SavedData) override;
	virtual void InitializeByNewData(FName DataName) override;
	
	virtual UGrabbableComponent* SpawnHeldItem(const FVector& SpawnPoint) override;

protected:
	virtual void RefreshVisuals() override;
	
	virtual bool ExtractContainerVariation(FIngredientContainerVariation& OutVariation, UTexture2D*& OutIcon) override;
	virtual bool CanHandleItem(UGrabbableComponent* HeldItem) const override;
	virtual FText GetContentNameToShow() const override;

#if WITH_EDITOR
	UFUNCTION()
	TArray<FName> GetEditorContainerDataNames() const;
#endif

private:
	bool ResolveData();
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings", meta = (AllowAbstract = false))
	TSubclassOf<AIngredientActor> IngredientActorClass;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings", meta = (GetOptions = "GetEditorContainerDataNames"))
	FName DataRowName = NAME_None;
	
private:
	const FIngredient* CurrentData = nullptr;
};