#include "Dialog/State/DoorDialogState.h"

#include "GameFramework/Actor.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "DlgContext.h"
#include "DlgManager.h"

#include "Dialog/State/DoorPlayerParticipant.h"
#include "Dialog/GuestEmotionPicker.h"
#include "Dialog/GuestDialogStructs.h"
#include "Managers/Loop/GameLoop.h"
#include "Managers/Dialog&Guest/GuestSubsystem.h"

namespace
{
	void ReleaseStreamHandle(TSharedPtr<FStreamableHandle>& Handle)
	{
		if (!Handle.IsValid()) { return; }

		if (Handle->IsLoadingInProgress())
		{
			Handle->CancelHandle();
		}
		else
		{
			Handle->ReleaseHandle();
		}
		Handle.Reset();
	}
}

void UDoorDialogState::BeginPlay()
{
	PlayerParticipant = GetOwner()->GetComponentByClass<UDoorPlayerParticipant>();
	if (!PlayerParticipant)
	{
		UE_LOG(LogTemp, Error, TEXT("[UDoorDialogState] %s: no UDoorPlayerParticipant component found on actor '%s'. "
			"Add a component UDoorPlayerParticipant."), *GetName(), *GetNameSafe(GetOwner()));
	}

	UDlgManager::GetDialogueHistory();

	Super::BeginPlay();
}

void UDoorDialogState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ReleaseAll();

	Super::EndPlay(EndPlayReason);
}

void UDoorDialogState::Initialize_Implementation(const FClient& InClient)
{
	Super::Initialize_Implementation(InClient);

	PendingGuests = InClient.Guests;
	bPendingIsDemon = InClient.IsDemon;

	if (PendingGuests.IsEmpty())
	{
		UE_LOG(LogTemp, Error, TEXT("[UDoorDialogState] %s: the client has no guests."), *GetName());
		NotifyStateReady();
		return;
	}

	OnGuestsLoaded();
}

void UDoorDialogState::Reset_Implementation()
{
	Super::Reset_Implementation();

	bGuestAccepted = false;

	ReleaseAll();
}

void UDoorDialogState::Enter()
{
	Super::Enter();

	// The window is open: the player sees the guests of the client
	if (UGuestSubsystem* GuestSubsystem = GetWorld()->GetSubsystem<UGuestSubsystem>())
	{
		for (const FGuestEntry& Entry : Guests)
		{
			if (!Entry.bLeft && !Entry.bLeaving && Entry.GuestData) { GuestSubsystem->MarkGuestSeen(Entry.GuestData); }
		}
	}

	if (CurrentGuestIndex != INDEX_NONE)
	{
		OnGuestSelected.Broadcast(CurrentGuestIndex);
		if (UDlgContext* Context = GetCurrentContext())
		{
			OnDialogUpdated.Broadcast(Context->HasDialogueEnded());
		}
		return;
	}

	int32 OnlyGuest = INDEX_NONE;
	int32 Alive = 0;
	for (int32 i = 0; i < Guests.Num(); ++i)
	{
		if (!Guests[i].bLeft && !Guests[i].bLeaving) { OnlyGuest = i; ++Alive; }
	}

	if (Alive == 1) { SelectGuest(OnlyGuest); }
	else { OnBackToGuestsList.Broadcast(); }
}

void UDoorDialogState::AcceptCurrentGuest()
{
	if (!Guests.IsValidIndex(CurrentGuestIndex)) { return; }

	bGuestAccepted = true;

	for (int32 i = 0; i < Guests.Num(); ++i)
	{
		if (i != CurrentGuestIndex) { StartGuestLeave(i); }
	}
}

void UDoorDialogState::RejectCurrentGuest()
{
	if (bRejectPending) { return; }
	if (!CanReject() || !Guests.IsValidIndex(CurrentGuestIndex)) { return; }

	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Warning, TEXT("RejectCurrentGuest: no world."));
		return;
	}

	UGuestSubsystem* GuestSystem = World->GetSubsystem<UGuestSubsystem>();
	UGameLoop* GameLoop    = World->GetSubsystem<UGameLoop>();

	if (!GuestSystem || !GameLoop)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("RejectCurrentGuest: subsystems unavailable (guest=%s, loop=%s)."),
			GuestSystem ? TEXT("ok") : TEXT("null"),
			GameLoop    ? TEXT("ok") : TEXT("null"));
		return;
	}

	UGuestData* GuestData = Guests[CurrentGuestIndex].GuestData;
	if (!GuestData)
	{
		UE_LOG(LogTemp, Warning, TEXT("RejectCurrentGuest: guest data is null."));
		return;
	}

	bRejectPending = true;

	const bool bIsDemon = GameLoop->IsCurrentClientDemon();

	GuestSystem->UpdateGuestOutcome(GuestData, EGuestOutcome::Rejected, Guests[CurrentGuestIndex].Modifiers, bIsDemon);
}

void UDoorDialogState::StartGuestLeave(int32 GuestIndex)
{
	if (!Guests.IsValidIndex(GuestIndex)) { return; }

	FGuestEntry& Entry = Guests[GuestIndex];
	if (Entry.bLeft || Entry.bLeaving) { return; }

	Entry.bLeaving = true;
	OnGuestLeaving.Broadcast(GuestIndex);
}

void UDoorDialogState::FinishGuestLeave(int32 GuestIndex)
{
	if (!Guests.IsValidIndex(GuestIndex)) { return; }
	if (!Guests[GuestIndex].bLeaving) { return; }

	const bool bWasCurrent = (GuestIndex == CurrentGuestIndex);
	if (bWasCurrent) { CurrentGuestIndex = INDEX_NONE; }

	ReleaseGuest(Guests[GuestIndex]);

	if (bWasCurrent) { OnBackToGuestsList.Broadcast(); }
}

UDlgContext* UDoorDialogState::GetCurrentContext() const
{
	return Guests.IsValidIndex(CurrentGuestIndex) ? Guests[CurrentGuestIndex].Context.Get() : nullptr;
}

void UDoorDialogState::AddReputationModifier(const FGuestReputationModifier& ReputationModifier)
{
	if (!Guests.IsValidIndex(CurrentGuestIndex)) { return; }

	Guests[CurrentGuestIndex].Modifiers.Add(ReputationModifier);
}

void UDoorDialogState::SeeName()
{
	if (!Guests.IsValidIndex(CurrentGuestIndex)) { return; }

	FGuestEntry& Entry = Guests[CurrentGuestIndex];
	
	UGuestSubsystem* GuestSubSystem = GetWorld()->GetSubsystem<UGuestSubsystem>();
	if (!Entry.GuestData || !GuestSubSystem) { return; }

	GuestSubSystem->MarkNameKnown(Entry.GuestData);
	Entry.GuestMetrics = GetGuestRealMetrics(Entry.GuestData);
}

void UDoorDialogState::OpenDescription(int32 Index)
{
	if (!Guests.IsValidIndex(CurrentGuestIndex)) { return; }

	FGuestEntry& Entry = Guests[CurrentGuestIndex];
	UGuestSubsystem* Loop = GetWorld()->GetSubsystem<UGuestSubsystem>();
	if (!Entry.GuestData || !Loop) { return; }

	Loop->UnlockDescription(Entry.GuestData, Index);
	Entry.GuestMetrics = GetGuestRealMetrics(Entry.GuestData);
}

void UDoorDialogState::OpenNote(int32 Index)
{
	if (!Guests.IsValidIndex(CurrentGuestIndex)) { return; }

	FGuestEntry& Entry = Guests[CurrentGuestIndex];
	
	UGuestSubsystem* GuestSubSystem = GetWorld()->GetSubsystem<UGuestSubsystem>();
	if (!Entry.GuestData || !GuestSubSystem) { return; }

	GuestSubSystem->UnlockNote(Entry.GuestData, Index);
	Entry.GuestMetrics = GetGuestRealMetrics(Entry.GuestData);
}

bool UDoorDialogState::CanReject() const
{
	int32 Count = 0;
	for (const FGuestEntry& Entry : Guests)
	{
		if (!Entry.bLeft && !Entry.bLeaving) { ++Count; }
	}
	return Count > 1;
}

FName UDoorDialogState::GetParticipantName_Implementation() const
{
	return FName(TEXT("Guest")); 
}

FText UDoorDialogState::GetParticipantDisplayName_Implementation(FName ActiveSpeaker) const
{
	return Guests.IsValidIndex(CurrentGuestIndex) && Guests[CurrentGuestIndex].GuestData
		? Guests[CurrentGuestIndex].GuestData->GuestName : FText::GetEmpty();
}

ETextGender UDoorDialogState::GetParticipantGender_Implementation() const
{
	return Guests.IsValidIndex(CurrentGuestIndex) && Guests[CurrentGuestIndex].GuestData
		? Guests[CurrentGuestIndex].GuestData->GuestGeneder : ETextGender::Neuter;
}

UPaperSprite* UDoorDialogState::GetActiveSpeakerSprite() const
{
	if (!Guests.IsValidIndex(CurrentGuestIndex)) { return nullptr; }

	const FGuestEntry& Guest = Guests[CurrentGuestIndex];
	if (!Guest.EmotionPicker || !Guest.Context) { return nullptr; }

	if (Guest.Context->GetActiveNodeParticipantName() != GetParticipantName_Implementation()) { return nullptr; }

	return Guest.EmotionPicker->GetEmotionSprite(Guest.Context->GetActiveNodeSpeakerState());
}

UPaperSprite* UDoorDialogState::GetGuestEmotionSprite(int32 InGuestIndex, FName EmotionState) const
{
	if (!Guests.IsValidIndex(InGuestIndex)) { return nullptr; }

	const FGuestEntry& Guest = Guests[InGuestIndex];
	if (!Guest.EmotionPicker) { return nullptr; }

	return Guest.EmotionPicker->GetEmotionSprite(EmotionState);
}

void UDoorDialogState::SelectGuest(int32 InGuestIndex)
{
	if (CurrentGuestIndex != INDEX_NONE) { return; }
	if (!Guests.IsValidIndex(InGuestIndex)) { return; }

	FGuestEntry& Entry = Guests[InGuestIndex];
	if (Entry.bLeft || Entry.bLeaving) { return; }

	CurrentGuestIndex = InGuestIndex;

	if (!Entry.Context)
	{
		if (!Entry.Dialogue || !PlayerParticipant)
		{
			UE_LOG(LogTemp, Error, TEXT("[UDoorDialogState] %s: can't start the dialogue for guest %d (Dialogue=%s, PlayerParticipant=%s)."),
				*GetName(), InGuestIndex, *GetNameSafe(Entry.Dialogue), *GetNameSafe(PlayerParticipant));
			CurrentGuestIndex = INDEX_NONE;
			return;
		}

		Entry.Context = Entry.Dialogue->HasParticipant(PlayerParticipant->GetParticipantName_Implementation())
						? UDlgManager::StartDialogue2(Entry.Dialogue, this, PlayerParticipant)
						: UDlgManager::StartMonologue(Entry.Dialogue, this);
		if (!Entry.Context)
		{
			UE_LOG(LogTemp, Error, TEXT("[UDoorDialogState] %s: StartDialogue2 failed for guest %d, check the participant names."),
				*GetName(), InGuestIndex);
			CurrentGuestIndex = INDEX_NONE;
			return;
		}
	}

	OnGuestSelected.Broadcast(CurrentGuestIndex);
	OnDialogUpdated.Broadcast(Entry.Context->HasDialogueEnded());
}

void UDoorDialogState::BackToGuestsList()
{
	if (CurrentGuestIndex == INDEX_NONE) { return; }

	CurrentGuestIndex = INDEX_NONE;
	OnBackToGuestsList.Broadcast();
}

void UDoorDialogState::SelectDialogOption(int32 OptionIndex)
{
	UDlgContext* Context = GetCurrentContext();
	if (!Context) { return; }
	if (!Context->IsValidOptionIndex(OptionIndex)) { return; }

	const bool bContinues = Context->ChooseOption(OptionIndex);

	OnDialogUpdated.Broadcast(!bContinues);

	if (bRejectPending && !bContinues)
	{
		bRejectPending = false;
		StartGuestLeave(CurrentGuestIndex);
	}
}

FGuestMetrics UDoorDialogState::GetGuestRealMetrics(UGuestData* InGuestData) const
{
	UGuestSubsystem* GuestSubsystem = GetWorld()->GetSubsystem<UGuestSubsystem>();
	if (!GuestSubsystem) { return InGuestData->DefaultMetrics; }
	
	return GuestSubsystem->GetGuestMetrics(InGuestData);
}

void UDoorDialogState::OnGuestsLoaded()
{
	UWorld* World = GetWorld();
	UGuestSubsystem* GuestSubsystem = World ? World->GetSubsystem<UGuestSubsystem>() : nullptr;
	if (!GuestSubsystem)
	{
		UE_LOG(LogTemp, Error, TEXT("[UDoorDialogState] %s: no UGuestSubsystem, the dialogues can't be loaded."), *GetName());
		PendingGuests.Reset();
		NotifyStateReady();
		return;
	}

	for (UGuestData* Data : PendingGuests)
	{
		if (!Data)
		{
			UE_LOG(LogTemp, Error, TEXT("[UDoorDialogState] %s: the client has an empty guest slot, skipped."), *GetName());
			continue;
		}

		GuestSubsystem->RegisterGuestVisit(Data);

		FGuestEntry& Entry = Guests.AddDefaulted_GetRef();
		Entry.GuestData = Data;
		Entry.GuestMetrics = GetGuestRealMetrics(Data);
		Entry.bIsDemon = bPendingIsDemon;

		Entry.EmotionPicker = NewObject<UGuestEmotionPicker>(this);

		++PendingLoads;
		if (!Data->GuestDialogue.IsNull()) { ++PendingLoads; }
	}
	PendingGuests.Reset();

	if (Guests.IsEmpty())
	{
		UE_LOG(LogTemp, Error, TEXT("[UDoorDialogState] %s: no guest was added."), *GetName());
		NotifyStateReady();
		return;
	}

	for (int32 Index = 0; Index < Guests.Num(); ++Index)
	{
		FGuestEntry& Entry = Guests[Index];

		Entry.EmotionPicker->Initialize(Entry.GuestData);

		Entry.EmotionsHandle = GuestSubsystem->LoadEmotions(Entry.GuestData, this,
			[this, Generation = LoadGeneration]()
			{
				if (Generation == LoadGeneration)
				{
					FinishLoadStep();
				}
			});

		if (!Entry.GuestData->GuestDialogue.IsNull())
		{
			Entry.DialogueHandle = GuestSubsystem->LoadDialogue(Entry.GuestData, this,
				[this, Index, Generation = LoadGeneration](UDlgDialogue* Dialogue)
				{
					if (Generation == LoadGeneration)
					{
						OnDialogueLoaded(Index, Dialogue);
					}
				});
		}
	}
}

void UDoorDialogState::OnDialogueLoaded(int32 GuestIndex, UDlgDialogue* Dialogue)
{
	if (Guests.IsValidIndex(GuestIndex))
	{
		FGuestEntry& Entry = Guests[GuestIndex];
		if (!Entry.bLeft && Entry.GuestData)
		{
			Entry.Dialogue = Dialogue;
		}
	}

	FinishLoadStep();
}

void UDoorDialogState::FinishLoadStep()
{
	if (IsStateReady() || PendingLoads <= 0) { return; }

	if (--PendingLoads == 0) { NotifyStateReady(); }
}

void UDoorDialogState::ReleaseGuest(FGuestEntry& Entry)
{
	if (Entry.EmotionPicker)
	{
		Entry.EmotionPicker->Release();
		Entry.EmotionPicker = nullptr;
	}

	ReleaseStreamHandle(Entry.EmotionsHandle);
	ReleaseStreamHandle(Entry.DialogueHandle);

	Entry.Context = nullptr;
	Entry.Dialogue = nullptr;
	Entry.GuestData = nullptr;
	Entry.bLeaving = false;
	Entry.bLeft = true;
}

void UDoorDialogState::ReleaseAll()
{
	++LoadGeneration;
	PendingLoads = 0;
	PendingGuests.Reset();
	CurrentGuestIndex = INDEX_NONE;
	bRejectPending = false;

	for (FGuestEntry& Entry : Guests) { ReleaseGuest(Entry); }
	Guests.Empty();
}