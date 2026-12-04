#include "Managers/Dialog&Guest/GuestSubsystem.h"

#include "DlgManager.h"
#include "PaperSprite.h"
#include "Engine/World.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"

#include "ClientStruct.h"

#include "Managers/Save/SaveSubSystem.h"
#include "Managers/Save/Slots/SaveGuestData.h"
#include "GameProjectSettings.h"
#include "Dialog/GuestLibrary.h"

DEFINE_LOG_CATEGORY(LogGuestSubsystem);

namespace
{
	const FName GuestDataType = TEXT("GuestData");
	const FName IdleEmotionTag = TEXT("DialogEmotion.Idel");
}

void UGuestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	EnsureLoaded();
	
	if (USaveSubSystem* SaveSys = GetSaveSubsystem())
	{
		SaveSys->OnNeedSave.AddDynamic(this, &UGuestSubsystem::HandleNeedSaveBeforeStart);
		UE_LOG(LogGuestSubsystem, Log, TEXT("Initialize: subscribed to OnNeedSaveBeforeStart."));
	}
	else
	{
		UE_LOG(LogGuestSubsystem, Warning, TEXT("Initialize: USaveSubSystem unavailable — dialog history will not be persisted."));
	}
	
	if (const USaveGuestData* Save = GetSave())
	{
		UDlgManager::SetDialogueHistory(Save->DialogHistory);
		UE_LOG(LogGuestSubsystem, Log, TEXT("Initialize: dialog history restored (%d entries)."), Save->DialogHistory.Num());
	}
}

void UGuestSubsystem::Deinitialize()
{
	if (USaveSubSystem* SaveSys = GetSaveSubsystem())
	{
		SaveSys->OnNeedSave.RemoveDynamic(this, &UGuestSubsystem::HandleNeedSaveBeforeStart);
	}

	UE_LOG(LogGuestSubsystem, Log, TEXT("Deinitialize: done."));
	
	Super::Deinitialize();
}

USaveSubSystem* UGuestSubsystem::GetSaveSubsystem() const
{
	UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<USaveSubSystem>() : nullptr;
}

USaveGuestData* UGuestSubsystem::GetSave() const
{
	USaveSubSystem* SaveSys = GetSaveSubsystem();
	if (!SaveSys)
	{
		UE_LOG(LogGuestSubsystem, Warning, TEXT("GetSave: USaveSubSystem unavailable."));
		return nullptr;
	}
	return SaveSys->GetSave<USaveGuestData>();
}

UGameSettings* UGuestSubsystem::GetGameSettings() const
{
	if (CachedGameSettings) { return CachedGameSettings; }

	const UGameProjectSettings* ProjectSettings = GetDefault<UGameProjectSettings>();
	if (!ProjectSettings)
	{
		UE_LOG(LogGuestSubsystem, Error, TEXT("GetGameSettings: UGameProjectSettings unavailable."));
		return nullptr;
	}

	UGuestSubsystem* MutableThis = const_cast<UGuestSubsystem*>(this);
	MutableThis->CachedGameSettings = ProjectSettings->GameSettingsAsset.LoadSynchronous();
	return MutableThis->CachedGameSettings;
}

void UGuestSubsystem::HandleNeedSaveBeforeStart()
{
	USaveGuestData* Save = GetSave();
	if (!Save)
	{
		UE_LOG(LogGuestSubsystem, Warning, TEXT("HandleNeedSaveBeforeStart: USaveGuestData unavailable — dialog history NOT committed."));
		return;
	}

	Save->DialogHistory = UDlgManager::GetDialogueHistory();
	UE_LOG(LogGuestSubsystem, Verbose, TEXT("HandleNeedSaveBeforeStart: dialog history committed (%d entries)."), Save->DialogHistory.Num());
}

void UGuestSubsystem::EnsureLoaded()
{
	UAssetManager* AssetManager = UAssetManager::GetIfInitialized();
	if (!AssetManager)
	{
		UE_LOG(LogGuestSubsystem, Error, TEXT("EnsureLoaded: AssetManager not ready, guests will not be loaded."));
		return;
	}

	TArray<FPrimaryAssetId> Ids;
	AssetManager->GetPrimaryAssetIdList(FPrimaryAssetType(GuestDataType), Ids);

	GuestIds.Reset();
	for (const FPrimaryAssetId& Id : Ids)
	{
		GuestIds.Add(Id.PrimaryAssetName);
	}
	GuestIds.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });

	for (const FPrimaryAssetId& Id : Ids)
	{
		if (GuestsById.Contains(Id.PrimaryAssetName)) { continue; }

		UGuestData* Guest = Cast<UGuestData>(AssetManager->GetPrimaryAssetPath(Id).TryLoad());
		if (!Guest)
		{
			UE_LOG(LogGuestSubsystem, Warning, TEXT("EnsureLoaded: guest '%s' failed to load, skipped."), *Id.ToString());
			continue;
		}

		Guests.Add(Guest);
		GuestsById.Add(Guest->GetFName(), Guest);
	}

	UE_LOG(LogGuestSubsystem, Log, TEXT("EnsureLoaded: %d of %d guest(s) in memory."), Guests.Num(), GuestIds.Num());
}

const UGuestData* UGuestSubsystem::FindGuest(FName Id) const
{
	const TWeakObjectPtr<UGuestData>* Found = GuestsById.Find(Id);
	return Found ? Found->Get() : nullptr;
}

void UGuestSubsystem::Trim(const TArray<FClient>& DayClients)
{
	EnsureLoaded();

	USaveGuestData* Save = GetSave();
	if (!Save)
	{
		UE_LOG(LogGuestSubsystem, Warning, TEXT("Trim: save unavailable, nothing trimmed."));
		return;
	}

	TSet<FName> Today;
	for (const FClient& Client : DayClients)
	{
		for (const TObjectPtr<UGuestData>& Guest : Client.Guests)
		{
			if (Guest) { Today.Add(Guest->GetFName()); }
		}
	}

	TArray<const UGuestData*> Needed;
	for (int32 i = Guests.Num() - 1; i >= 0; --i)
	{
		const UGuestData* Guest = Guests[i];
		if (!Guest) { Guests.RemoveAtSwap(i); continue; }

		const FGuestMetrics* Metrics = Save->GuestMetrics.Find(Guest->GetFName());
		const bool bSeen = Metrics && Metrics->bSeen;

		if (bSeen || Today.Contains(Guest->GetFName()))
		{
			Needed.Add(Guest);
		}
		else
		{
			GuestsById.Remove(Guest->GetFName());
			Guests.RemoveAtSwap(i);
		}
	}
	
	LoadIdleSprites(Needed);

	UE_LOG(LogGuestSubsystem, Log, TEXT("Trim: %d guest(s) stay in memory (%d today, %d seen)."), Guests.Num(), Today.Num(), Needed.Num() - Today.Num());
}

TSharedPtr<FStreamableHandle> UGuestSubsystem::LoadDialogue(const UGuestData* Guest, UObject* Owner, TFunction<void(UDlgDialogue*)> OnLoaded)
{
	if (!Guest || Guest->GuestDialogue.IsNull() || !Owner)
	{
		if (OnLoaded) { OnLoaded(nullptr); }
		return nullptr;
	}

	const TSoftObjectPtr<UDlgDialogue> Dialogue = Guest->GuestDialogue;

	return UAssetManager::GetStreamableManager().RequestAsyncLoad(Dialogue.ToSoftObjectPath(),
		FStreamableDelegate::CreateWeakLambda(Owner, [Dialogue, OnLoaded]()
		{
			if (OnLoaded) { OnLoaded(Dialogue.Get()); }
		}));
}

TSharedPtr<FStreamableHandle> UGuestSubsystem::LoadEmotions(const UGuestData* Guest, UObject* Owner, TFunction<void()> OnLoaded)
{
	TArray<FSoftObjectPath> Paths;

	if (Guest)
	{
		for (const TPair<FGameplayTag, TInstancedStruct<FGuestSpriteBase>>& Pair : Guest->Emotions)
		{
			if (const FGuestSingleSprite* Single = Pair.Value.GetPtr<FGuestSingleSprite>())
			{
				if (!Single->Sprite.IsNull()) { Paths.AddUnique(Single->Sprite.ToSoftObjectPath()); }
			}
			else if (const FGuestVariationSprite* Variation = Pair.Value.GetPtr<FGuestVariationSprite>())
			{
				for (const TSoftObjectPtr<UPaperSprite>& Sprite : Variation->Sprites)
				{
					if (!Sprite.IsNull()) { Paths.AddUnique(Sprite.ToSoftObjectPath()); }
				}
			}
		}
	}

	if (Paths.IsEmpty() || !Owner)
	{
		if (OnLoaded) { OnLoaded(); }
		return nullptr;
	}

	return UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths,
		FStreamableDelegate::CreateWeakLambda(Owner, [OnLoaded]()
		{
			if (OnLoaded) { OnLoaded(); }
		}));
}

TSoftObjectPtr<UPaperSprite> UGuestSubsystem::FindIdleSprite(const UGuestData* Guest)
{
	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(IdleEmotionTag, false);
	if (!Guest || !Tag.IsValid()) { return nullptr; }

	const TInstancedStruct<FGuestSpriteBase>* Emotion = Guest->Emotions.Find(Tag);
	if (!Emotion) { return nullptr; }

	if (const FGuestSingleSprite* Single = Emotion->GetPtr<FGuestSingleSprite>())
	{
		return Single->Sprite;
	}

	if (const FGuestVariationSprite* Variation = Emotion->GetPtr<FGuestVariationSprite>())
	{
		if (!Variation->Sprites.IsEmpty()) { return Variation->Sprites[0]; }
	}

	return nullptr;
}

void UGuestSubsystem::LoadIdleSprites(const TArray<const UGuestData*>& ForGuests)
{
	SpriteHandles.RemoveAll([](const TSharedPtr<FStreamableHandle>& Handle) { return !Handle.IsValid() || Handle->HasLoadCompleted(); });

	TMap<FName, FSoftObjectPath> Missing;
	for (const UGuestData* Guest : ForGuests)
	{
		if (!Guest || IdleSprites.Contains(Guest->GetFName())) { continue; }

		const FSoftObjectPath Path = FindIdleSprite(Guest).ToSoftObjectPath();
		if (!Path.IsNull())
		{
			Missing.Add(Guest->GetFName(), Path);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[UGuestSubsystem] Guest '%s' has no idle sprite: no '%s' in Emotions (or the tag does not exist)."),
				*Guest->GetName(), *IdleEmotionTag.ToString());
		}
	}

	if (Missing.IsEmpty()) { return; }

	TArray<FSoftObjectPath> Paths;
	Missing.GenerateValueArray(Paths);

	TSharedPtr<FStreamableHandle> Handle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths,
		FStreamableDelegate::CreateWeakLambda(this, [this, Missing]()
		{
			for (const TPair<FName, FSoftObjectPath>& Pair : Missing)
			{
				if (UPaperSprite* Sprite = Cast<UPaperSprite>(Pair.Value.ResolveObject()))
				{
					IdleSprites.Add(Pair.Key, Sprite);
				}
				else
				{
					UE_LOG(LogTemp, Warning, TEXT("[UGuestSubsystem] Idle sprite '%s' of guest '%s' did not load."), *Pair.Value.ToString(), *Pair.Key.ToString());
				}
			}
		}));

	if (Handle.IsValid() && !Handle->HasLoadCompleted())
	{
		SpriteHandles.Add(Handle);
	}
}

TArray<FName> UGuestSubsystem::GetSeenIds(const USaveGuestData* Save) const
{
	TArray<FName> Seen;
	if (!Save) { return Seen; }
	
	if (GuestIds.IsEmpty())
	{
		const_cast<UGuestSubsystem*>(this)->EnsureLoaded();
	}

	for (const FName& Id : GuestIds)
	{
		const FGuestMetrics* Metrics = Save->GuestMetrics.Find(Id);
		if (Metrics && Metrics->bSeen) { Seen.Add(Id); }
	}

	return Seen;
}

FName UGuestSubsystem::GetGuestIdByIndex(int32 Index) const
{
	const TArray<FName> Seen = GetSeenIds(GetSave());
	return Seen.IsValidIndex(Index) ? Seen[Index] : NAME_None;
}

bool UGuestSubsystem::GetGuestByIndex(int32 Index, FGuestInfo& OutInfo)
{
	OutInfo = FGuestInfo();

	const USaveGuestData* Save = GetSave();
	if (!Save) { return false; }

	const TArray<FName> Met = GetSeenIds(Save);
	if (!Met.IsValidIndex(Index)) { return false; }

	FGuestInfo Info;
	Info.Id = Met[Index];

	const FGuestMetrics* Saved = Save->GuestMetrics.Find(Info.Id);
	if (!Saved)
	{
		UE_LOG(LogGuestSubsystem, Warning, TEXT("GetGuestByIndex: metrics missing for seen guest '%s'."), *Info.Id.ToString());
		return false;
	}
	
	const UGuestData* Guest = FindGuest(Info.Id);
	if (!Guest)
	{
		UAssetManager* AssetManager = UAssetManager::GetIfInitialized();
		UGuestData* Loaded = AssetManager ? Cast<UGuestData>(AssetManager->GetPrimaryAssetPath(FPrimaryAssetId(GuestDataType, Info.Id)).TryLoad()) : nullptr;
		if (!Loaded) { return false; }

		Guests.Add(Loaded);
		GuestsById.Add(Loaded->GetFName(), Loaded);
		Guest = Loaded;
	}
	
	Info.Name = Saved->bNameKnown ? Guest->GuestName : FText::GetEmpty();
	Info.Metrics = *Saved;
	Info.DescriptionParts = Guest->DescriptionParts;
	Info.NotesParts = Guest->NotesParts;

	if (const TObjectPtr<UPaperSprite>* Sprite = IdleSprites.Find(Info.Id))
	{
		Info.IdleSprite = *Sprite;
	}
	else if (UPaperSprite* Loaded = FindIdleSprite(Guest).LoadSynchronous())
	{
		IdleSprites.Add(Info.Id, Loaded);
		Info.IdleSprite = Loaded;
	}

	OutInfo = Info;
	return true;
}

bool UGuestSubsystem::TryGetGuestMetrics(FName Key, FGuestMetrics& Out) const
{
	Out = FGuestMetrics();

	const USaveGuestData* Save = GetSave();
	if (!Save) { return false; }

	if (const FGuestMetrics* Found = Save->GuestMetrics.Find(Key))
	{
		Out = *Found;
		return true;
	}
	
	return false;
}

FGuestMetrics UGuestSubsystem::GetGuestMetrics(const UGuestData* Data) const
{
    FGuestMetrics Result = {};
    if (!Data) { return Result; }

    if (TryGetGuestMetrics(Data->GetFName(), Result)) { return Result; }

    return Data->DefaultMetrics;
}

void UGuestSubsystem::SetGuestMetrics(const UGuestData* Data, const FGuestMetrics& Metrics)
{
    if (!Data) { return; }

    USaveGuestData* Save = GetSave();
    if (!Save)
    {
        UE_LOG(LogGuestSubsystem, Warning, TEXT("SetGuestMetrics('%s'): save unavailable, change NOT persisted."), *Data->GetName());
        return;
    }

    Save->GuestMetrics.Add(Data->GetFName(), Metrics);
    OnGuestDataChanged.Broadcast(Data->GetFName());

    UE_LOG(LogGuestSubsystem, Verbose,
        TEXT("SetGuestMetrics('%s'): visits=%d seen=%s nameKnown=%s descriptions=%d notes=%d."),
        *Data->GetName(),
        Metrics.VisitCount,
        Metrics.bSeen      ? TEXT("y") : TEXT("n"),
        Metrics.bNameKnown ? TEXT("y") : TEXT("n"),
        Metrics.UnlockedDescription.Num(),
        Metrics.UnlockedNotes.Num());
}

void UGuestSubsystem::RegisterGuestVisit(const UGuestData* Guest)
{
    if (!Guest) { return; }

    FGuestMetrics Metrics = GetGuestMetrics(Guest);
    ++Metrics.VisitCount;
    SetGuestMetrics(Guest, Metrics);

    UE_LOG(LogGuestSubsystem, Verbose, TEXT("RegisterGuestVisit('%s'): now %d visit(s)."), *Guest->GetName(), Metrics.VisitCount);
}

void UGuestSubsystem::UnlockDescription(const UGuestData* Guest, int32 Index)
{
    if (!Guest || Index < 0) { return; }

    FGuestMetrics Metrics = GetGuestMetrics(Guest);
    if (Metrics.UnlockedDescription.Contains(Index)) { return; }

    Metrics.UnlockedDescription.Add(Index);
    SetGuestMetrics(Guest, Metrics);

    UE_LOG(LogGuestSubsystem, Verbose, TEXT("UnlockDescription('%s', %d): total %d."), *Guest->GetName(), Index, Metrics.UnlockedDescription.Num());
}

void UGuestSubsystem::UnlockNote(const UGuestData* Guest, int32 Index)
{
    if (!Guest || Index < 0) { return; }

    FGuestMetrics Metrics = GetGuestMetrics(Guest);
    if (Metrics.UnlockedNotes.Contains(Index)) { return; }

    Metrics.UnlockedNotes.Add(Index);
    SetGuestMetrics(Guest, Metrics);

    UE_LOG(LogGuestSubsystem, Verbose, TEXT("UnlockNote('%s', %d): total %d."), *Guest->GetName(), Index, Metrics.UnlockedNotes.Num());
}

void UGuestSubsystem::MarkGuestSeen(const UGuestData* Guest)
{
    if (!Guest) { return; }

    FGuestMetrics Metrics = GetGuestMetrics(Guest);
    if (Metrics.bSeen) { return; }

    Metrics.bSeen = true;
    SetGuestMetrics(Guest, Metrics);

    UE_LOG(LogGuestSubsystem, Log, TEXT("MarkGuestSeen('%s')."), *Guest->GetName());
}

void UGuestSubsystem::MarkNameKnown(const UGuestData* Guest)
{
    if (!Guest) { return; }

    FGuestMetrics Metrics = GetGuestMetrics(Guest);
    if (Metrics.bNameKnown) { return; }

    Metrics.bNameKnown = true;
    SetGuestMetrics(Guest, Metrics);

    UE_LOG(LogGuestSubsystem, Log, TEXT("MarkNameKnown('%s')."), *Guest->GetName());
}

int32 UGuestSubsystem::GetReputation(EGuestFraction Fraction) const
{
    const USaveGuestData* Save = GetSave();
    if (!Save) { return 0; }

    const int32* Found = Save->Reputation.Find(Fraction);
    return Found ? *Found : 0;
}

FGuestOutcomeResult UGuestSubsystem::UpdateGuestOutcome(
    const UGuestData* Guest,
    EGuestOutcome Outcome,
    const TArray<FGuestReputationModifier>& Modifiers,
    bool bIsDemon)
{
    if (!Guest) { return FGuestOutcomeResult(); }

    USaveGuestData* Save = GetSave();
    if (!Save)
    {
        UE_LOG(LogGuestSubsystem, Warning, TEXT("UpdateGuestOutcome('%s'): save unavailable, no changes applied."), *Guest->GetName());
        return FGuestOutcomeResult();
    }

    UGameSettings* GameSettings = GetGameSettings();
    if (!GameSettings)
    {
        UE_LOG(LogGuestSubsystem, Warning, TEXT("UpdateGuestOutcome('%s'): GameSettings unavailable, no changes applied."), *Guest->GetName());
        return FGuestOutcomeResult();
    }

    FGuestMetrics Metrics = GetGuestMetrics(Guest);
    const FGuestOutcomeResult Result = UGuestLibrary::ApplyOutcome(GameSettings, Guest, bIsDemon, Outcome, Modifiers, Metrics, Save->Reputation);

    SetGuestMetrics(Guest, Metrics);

    for (const FReputationChange& Change : Result.ReputationChanges)
    {
        OnReputationChanged.Broadcast(Change.Fraction, Change.Delta, Change.NewValue);
    }

    UE_LOG(LogGuestSubsystem, Log,
        TEXT("UpdateGuestOutcome('%s'): outcome=%d demon=%s, %d reputation change(s)."),
        *Guest->GetName(),
        static_cast<int32>(Outcome),
        bIsDemon ? TEXT("y") : TEXT("n"),
        Result.ReputationChanges.Num());

    return Result;
}