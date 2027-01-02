#include "Ingredient/Converter/Actor/Base/ConverterBase.h"

#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"

#include "Ingredient/IngredientActor.h"
#include "Ingredient/Converter/ConverterViewer.h"
#include "Ingredient/Converter/Data/ConverterBaseData.h"
#include "Interaction/InteractableComponent.h"
#include "Interaction/GrabbableComponent.h"
#include "Interaction/InteractorComponent.h"

AConverterBase::AConverterBase()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	
	IngredientRoot = CreateDefaultSubobject<USceneComponent>(TEXT("IngredientPivot"));
	IngredientRoot->SetupAttachment(Root);
	
	ViewAreaCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("ViewArea"));
	ViewAreaCollision->SetupAttachment(Root);
	
	Interaction = CreateDefaultSubobject<UInteractableComponent>(TEXT("Interaction"));
}

void AConverterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!AttachTween.IsActive())
	{
		if (!NeedTick()) { SetActorTickEnabled(false); }
		return;
	}

	if (AttachTween.Tick(DeltaTime))
	{
		SetActorTickEnabled(false);

		if (CurrentState == EConverterState::Entering)
		{
			CurrentState = EConverterState::Ready;
			OnIngredientAttached();
		}
	}
}

FName AConverterBase::GetHeldIngredientName() const
{
	if (!HeldIngredient.IsValid()) { return NAME_None; }
	return HeldIngredient->GetIngredientName();
}

float AConverterBase::GetProgress() const
{
	if (CurrentState == EConverterState::Finished) { return 1.0f; }
	return RequiredActions > 0 ? static_cast<float>(CurrentActions) / RequiredActions : 0.0f;
}

bool AConverterBase::CanAccept(const AIngredientActor* Ingredient) const
{
	const UConverterBaseData* Data = GetConverterData();
	return Data && IsValid(Ingredient) && Data->ContainsRecipe(Ingredient->IngredientNameRef.RowName);
}

bool AConverterBase::IsFocusedInViewer() const
{
	return IsValid(OwnerViewer) && OwnerViewer->IsConverterFocused(this);
}

bool AConverterBase::CanExitToAnotherConverter() const
{
	return CurrentState != EConverterState::Process && CurrentState != EConverterState::Entering;	
}

void AConverterBase::EnterByIngredient(AIngredientActor* Ingredient)
{
	HeldIngredient = Ingredient;
	CurrentActions = 0;
	RequiredActions = 0;
	ResultRow = NAME_None;
	
	const UConverterBaseData* Data = GetConverterData();
	if (Data && IsValid(Ingredient) && Data->ContainsRecipe(Ingredient->IngredientNameRef.RowName))
	{
		const FConverterRecipe& Recipe = Data->GetRecipe(Ingredient->IngredientNameRef.RowName);
		ResultRow = Recipe.To.RowName;
		RequiredActions = FMath::Max(Recipe.UseAmount, 1);
	}
}

void AConverterBase::OnEnterConverter_Implementation()
{
	CurrentState = EConverterState::Entering;
	AttachIngredient();
	
	OnEnter.Broadcast();
}

void AConverterBase::OnExitConverter_Implementation()
{
	ResetStation();
}

void AConverterBase::ResetStation()
{
	AttachTween.Cancel();
	SetActorTickEnabled(false);
	
	CurrentState = EConverterState::Inactive;
	HeldIngredient = nullptr;
	CurrentActions = 0;
	RequiredActions = 0;
	ResultRow = NAME_None;
}

void AConverterBase::AttachIngredient()
{
	AIngredientActor* Ing = HeldIngredient.Get();
	if (!Ing) { return; }
	
	AttachTween.Begin(Ing, IngredientRoot, AttachDuration, AttachArcHeight);
	SetActorTickEnabled(true);
}

AIngredientActor* AConverterBase::TakeIngredient()
{
	AIngredientActor* Ing = HeldIngredient.Get();
	
	OnExitConverter();

	return Ing;
}

void AConverterBase::ExitFromConverter()
{
	InvokeViewerOnExit();
}

void AConverterBase::InvokeViewerOnEnter()
{
	if (!IsValid(OwnerViewer)) { return; }
	
	OwnerViewer->OnConverterEnter(this);
}

void AConverterBase::InvokeViewerOnExit()
{
	if (!IsValid(OwnerViewer)) { return; }
	OwnerViewer->RequestExit();
}

void AConverterBase::EnterInAnotherConverter(AIngredientActor* Ingredient)
{
	if (!IsValid(OwnerViewer)) { return; }
	
	OwnerViewer->EnterByIngredient(Ingredient);
}

void AConverterBase::RegisterAction(int32 Amount)
{
	if (CurrentState != EConverterState::Ready && CurrentState != EConverterState::Process) { return; }
	if (RequiredActions <= 0) { return; }
	
	CurrentActions = FMath::Min(CurrentActions + Amount, RequiredActions);
	CurrentState = EConverterState::Process;
	
	if (const UConverterBaseData* Data = GetConverterData())
	{
		UGameplayStatics::SpawnSoundAtLocation(this, Data->ActionSuccessSound, IngredientRoot->GetComponentLocation());
	}
	
	OnProgress.Broadcast(GetProgress());
	
	if (CurrentActions >= RequiredActions) { FinishRecipe(); }
}

void AConverterBase::RegisterMiss()
{
	if (const UConverterBaseData* Data = GetConverterData())
	{
		UGameplayStatics::SpawnSoundAtLocation(this, Data->ActionFailSound, IngredientRoot->GetComponentLocation());
	}
}

void AConverterBase::FinishRecipe()
{
	CurrentState = EConverterState::Finished;

	if (AIngredientActor* Ing = HeldIngredient.Get())
	{
		ConvertIngredient(Ing, ResultRow);
	}

	OnFinished.Broadcast(ResultRow);
}

void AConverterBase::ConvertIngredient(AIngredientActor* Old, FName ResultRowName)
{
	Old->InitializeByRowName(ResultRowName);
}

bool AConverterBase::CanInteract_Implementation(const FInteractContext& Context) const
{
	if (!IsValid(Context.HeldItem)) { return false; }
	if (Context.Action != EInteractAction::Primary) { return false; }
	if (!IsValid(OwnerViewer) || !OwnerViewer->CanEnter()) { return false; }
	
	const AIngredientActor* Ingredient = Cast<AIngredientActor>(Context.HeldItem->GetOwner());
	if (!Ingredient) { return false; }
	
	return CanAccept(Ingredient) || OwnerViewer->CanHandleIngredient(const_cast<AIngredientActor*>(Ingredient));
}

void AConverterBase::Interact_Implementation(const FInteractContext& Context)
{
	if (!IInteractable::Execute_CanInteract(this, Context)) { return; }

	AIngredientActor* Ingredient = Cast<AIngredientActor>(Context.HeldItem->GetOwner());
	if (!Ingredient) { return; }
	
	if (Context.Interactor) { Context.Interactor->Drop(); }
	
	if (CanAccept(Ingredient))
	{
		EnterByIngredient(Ingredient);
		InvokeViewerOnEnter();
	}
	else
	{
		EnterInAnotherConverter(Ingredient);
	}
}

FText AConverterBase::GetPrompt_Implementation(const FInteractContext& Context) const
{
	const UConverterBaseData* Data = GetConverterData();
	return Data ? Data->DisplayName : FText::GetEmpty();
}