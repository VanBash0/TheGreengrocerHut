#pragma once

#include "CoreMinimal.h"
#include "Common/Viewer/ActorViewer.h"
#include "Common/AttachTween.h"
#include "ConverterViewer.generated.h"

class AIngredientActor;
class AConverterBase;

UCLASS(BlueprintType)
class THEGREENGROCERHUT_API AConverterViewer : public AActorViewer
{
	GENERATED_BODY()

public:
	AConverterViewer();

	virtual void Tick(float DeltaSeconds) override;
	virtual bool NeedStopTick() const override;
	virtual float GetParallaxScale() const override;
	virtual bool CanExit() const override;
	
protected:
	virtual void SetFocusedIndex(int32 NewIndex) override;
	virtual bool NeedSwitchFocus(APlayerController* PC, FBox2D& FocusedRect, int32& OutIndex) override;
	
	virtual void BeginExit() override;
	
public:
	void OnConverterEnter(AConverterBase* StartConverter);
	void EnterByIngredient(AIngredientActor* IngredientActor);
	
public:
	bool CanHandleIngredient(const AIngredientActor* Ingredient) const { return !FindConverterForIngredient(Ingredient).IsEmpty(); }

	void LockIngredient(AIngredientActor* Ing, bool bLock);
	
	bool HasCarriedIngredient() const { return CarriedIngredient.IsValid(); }
	bool IsConverterFocused(const AConverterBase* Converter) const { return Converter && GetFocusedConverter() == Converter; }
	AConverterBase* GetFocusedConverter() const { return ConverterBySlot.IsValidIndex(FocusedIndex) ? ConverterBySlot[FocusedIndex].Get() : nullptr; }
	
private:
	TArray<int32> FindConverterForIngredient(const AIngredientActor* IngredientActor) const;
	int32 FindConverterSlotIndexByConverterActor(const AConverterBase* Converter) const;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<USceneComponent> CarryAnchor;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Carry", meta = (ClampMin = "0.0"))
	float CarryDuration = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Carry")
	float CarryArcHeight = 8.0f;
	
protected:
	UPROPERTY()
	TArray<TObjectPtr<AConverterBase>> ConverterBySlot;
	
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
	
	virtual void MakeRuntimeSlots() override;

private:
	void CarryIngredient(AIngredientActor* Ingredient);
	void ReturnIngredientToPlayer();
	void TryAutoInsertCarried();

	TWeakObjectPtr<AIngredientActor> CarriedIngredient;
	FAttachTween CarryTween;
};