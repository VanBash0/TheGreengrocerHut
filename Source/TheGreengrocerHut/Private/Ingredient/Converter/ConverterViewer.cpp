#include "Ingredient/Converter/ConverterViewer.h"

#include "Ingredient/Converter/Actor/Base/ConverterBase.h"
#include "Ingredient/IngredientActor.h"
#include "Interaction/InteractorComponent.h"
#include "Interaction/GrabbableComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"

#include "Engine/EngineTypes.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Misc/DataValidation.h"

AConverterViewer::AConverterViewer()
{
	CarryAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("CarryAnchor"));
	CarryAnchor->SetupAttachment(Camera);
	CarryAnchor->SetRelativeLocation(FVector(70.0, 0.0, -25.0));	
}

bool AConverterViewer::NeedStopTick() const
{
	return Super::NeedStopTick() && !CarryTween.IsActive();
}

float AConverterViewer::GetParallaxScale() const
{
	const AConverterBase* C = GetFocusedConverter();
	return C ? C->GetParallaxScale() : 1.f;
}

void AConverterViewer::Tick(float DeltaTime)
{
	if (CarryTween.IsActive()) { CarryTween.Tick(DeltaTime); }	
	
	Super::Tick(DeltaTime);
}

void AConverterViewer::SetFocusedIndex(int32 NewIndex)
{
	if (!BindSlots.IsValidIndex(NewIndex) || NewIndex == FocusedIndex) { return; }
	
	if (CurrentState == EViewerState::Active)
	{
		AConverterBase* Prev = GetFocusedConverter();
		if (Prev && Prev->HasIngredient() && !CarriedIngredient.IsValid())
		{
			CarryIngredient(Prev->TakeIngredient());
		}	
	}
	
	Super::SetFocusedIndex(NewIndex);
	
	TryAutoInsertCarried(); 
}

void AConverterViewer::OnConverterEnter(AConverterBase* StartConverter)
{
	if (!IsValid(StartConverter)) { return; }
	if (CurrentState != EViewerState::Inactive || ConverterBySlot.IsEmpty()) { return; }

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PC) { return; }

	const int32 StartIndex = FindConverterSlotIndexByConverterActor(StartConverter);
	if (StartIndex == INDEX_NONE) { return; }
	
	TryEnter(StartIndex);
}

void AConverterViewer::EnterByIngredient(AIngredientActor* IngredientActor)
{
	if (!IsValid(IngredientActor) || CurrentState != EViewerState::Inactive) { return; }

	const TArray<int32> Indices = FindConverterForIngredient(IngredientActor);
	if (Indices.IsEmpty()) { return; }

	AConverterBase* Target = ConverterBySlot[Indices[0]];
	if (!IsValid(Target)) { return; }

	Target->EnterByIngredient(IngredientActor);
	OnConverterEnter(Target); 
}

bool AConverterViewer::CanExit() const
{
	const AConverterBase* Focused = GetFocusedConverter();
	return Super::CanExit() && (!Focused || Focused->CanExitToAnotherConverter());
}

void AConverterViewer::BeginExit()
{
	ReturnIngredientToPlayer();
	
	Super::BeginExit();
}

void AConverterViewer::LockIngredient(AIngredientActor* Ing, bool bLock)
{
	if (!IsValid(Ing) || !Ing->GrabbableComponent) { return; }
	Ing->GrabbableComponent->bCanGrab = !bLock;
}

void AConverterViewer::ReturnIngredientToPlayer()
{
	AIngredientActor* Ing = CarriedIngredient.Get();
	CarriedIngredient.Reset();
	CarryTween.Cancel();

	if (!Ing)
	{
		for (const auto& Converter : ConverterBySlot)
		{
			if (Converter && Converter->HasIngredient())
			{
				Ing = Converter->TakeIngredient();
				break;
			}
		}
	}

	if (!IsValid(Ing)) { return; }

	FAttachTween::Detach(Ing);
	LockIngredient(Ing, false);
	
	TWeakObjectPtr<AIngredientActor> WeakIng = Ing;
	TWeakObjectPtr<UInteractorComponent> WeakInt = ActiveInteractor;
	GetWorldTimerManager().SetTimerForNextTick([WeakIng, WeakInt]()
	{
		if (!WeakIng.IsValid() || !WeakInt.IsValid() || !WeakIng->GrabbableComponent) { return; }
		WeakInt->Grab(WeakIng->GrabbableComponent);
	});
}

void AConverterViewer::TryAutoInsertCarried()
{
	if (CurrentState != EViewerState::Active) { return; }

	AIngredientActor* Ing = CarriedIngredient.Get();
	AConverterBase* Target = GetFocusedConverter();
	if (!Ing || !IsValid(Target) || Target->HasIngredient() || !Target->CanAccept(Ing)) { return; }

	CarriedIngredient.Reset();
	CarryTween.Cancel();

	Target->EnterByIngredient(Ing);
	Target->OnEnterConverter();
}

void AConverterViewer::CarryIngredient(AIngredientActor* Ingredient)
{
	if (!IsValid(Ingredient)) { return; }

	LockIngredient(Ingredient, true);
	
	CarriedIngredient = Ingredient;
	CarryTween.Begin(Ingredient, CarryAnchor, CarryDuration, CarryArcHeight, FQuat::Identity);
	SetActorTickEnabled(true);
}

TArray<int32> AConverterViewer::FindConverterForIngredient(const AIngredientActor* IngredientActor) const
{
	TArray<int32> Result;
	if (!IsValid(IngredientActor)) { return Result; }

	for (int32 i = 0; i < ConverterBySlot.Num(); i++)
	{
		const AConverterBase* C = ConverterBySlot[i];
		if (IsValid(C) && C->CanAccept(IngredientActor)) { Result.Add(i); }
	}
	return Result;
}

int32 AConverterViewer::FindConverterSlotIndexByConverterActor(const AConverterBase* Converter) const
{
	if (!Converter) { return INDEX_NONE; }

	return ConverterBySlot.IndexOfByPredicate([Converter](const AConverterBase* C) { return C == Converter; });
}

bool AConverterViewer::NeedSwitchFocus(APlayerController* PC, FBox2D& FocusedRect, int32& OutIndex)
{
	const AConverterBase* Current = GetFocusedConverter();
	const bool bCanLeave = !Current || Current->CanExitToAnotherConverter();
	
	return Super::NeedSwitchFocus(PC, FocusedRect, OutIndex) && bCanLeave;
}

void AConverterViewer::MakeRuntimeSlots()
{
	ConverterBySlot.Reserve(BindSlots.Num());
	
	for (const auto& S : BindSlots)
	{
		ConverterBySlot.Add(Cast<AConverterBase>(S.SlotActor));
	}
}

#if WITH_EDITOR
EDataValidationResult AConverterViewer::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	
	for (int32 i = 0; i < BindSlots.Num(); ++i)
	{
		if (!IsValid(BindSlots[i].SlotActor)) { continue; }
		
		AConverterBase* Converter = Cast<AConverterBase>(BindSlots[i].SlotActor);
		if (!IsValid(Converter))
		{
			Context.AddError(FText::Format(NSLOCTEXT("ConverterViewer", "InvalidBindSlot", "Bind slot {0} has no ConverterActor"), FText::AsNumber(i)));
			
			Result = EDataValidationResult::Invalid;
			
			continue;
		}
	}
	
	return Result;
}
#endif
