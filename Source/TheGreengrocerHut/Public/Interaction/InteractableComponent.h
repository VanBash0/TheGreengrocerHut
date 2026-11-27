#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Interaction/InteractionTypes.h"
#include "Engine/EngineTypes.h"
#include "InteractableComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFocusInteractionSignature, bool, bFocused);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractedInteractionSignature, EInteractAction, Action);

class UPrimitiveComponent;

UCLASS(ClassGroup = (Interaction), meta = (BlueprintSpawnableComponent))
class THEGREENGROCERHUT_API UInteractableComponent : public UActorComponent
{
	GENERATED_BODY()
	
	static constexpr int32 HighlightedDepthStencilValue = 100;
	
public:
	UInteractableComponent();
	
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UFUNCTION(BlueprintPure)
	bool IsHighlighted() const { return bHighlighted; }

public:
	void NotifyFocused();

	void NotifyUnfocused();

	void NotifyInteracted(EInteractAction Action);

public:
	UPROPERTY(BlueprintAssignable)
	FOnFocusInteractionSignature OnFocusedChanged;

	UPROPERTY(BlueprintAssignable)
	FOnInteractedInteractionSignature OnInteracted;

public:	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	bool bEnabled = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FText DefaultPrompt = NSLOCTEXT("Interaction", "DefaultPrompt", "No prompt");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction", meta = (UseComponentPicker, AllowedClasses = "/Script/Engine.PrimitiveComponent"))
	TArray<FComponentReference> ComponentsToHighlight;

private:
	bool SetHighlighted(bool bOn);
	void UpdateStencilValue() const;

	UPROPERTY()
	TArray<TObjectPtr<UPrimitiveComponent>> HighlightArray; 
	
	bool bHighlighted = false;
};
