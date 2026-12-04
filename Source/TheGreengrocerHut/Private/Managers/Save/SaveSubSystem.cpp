#include "Managers/Save/SaveSubSystem.h"
#include "Kismet/GameplayStatics.h"
#include "Managers/Save/Slots/SaveGameData.h"
#include "Managers/Save/Slots/SaveGuestData.h"
#include "Managers/Save/Slots/SaveContainerData.h"
#include "Managers/Save/Slots/SaveGardenData.h"

DEFINE_LOG_CATEGORY(LogSaveSubSystem);

void USaveSubSystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    
    UE_LOG(LogSaveSubSystem, Log, TEXT("Initialize: registering %d save slot(s)"), SlotNamesByClass.Num());
    
    RegisterSaveTypes();
    LoadAll(true);
}

void USaveSubSystem::Deinitialize()
{
    UE_LOG(LogSaveSubSystem, Log, TEXT("Deinitialize: final synchronous save"));
    
    SaveAll(false);

    LoadedSaves.Empty();
    SlotStates.Empty();
    PendingSaves = 0;

    Super::Deinitialize();
}

void USaveSubSystem::RegisterSaveTypes()
{
    SlotNamesByClass.Add(USaveGameData::StaticClass(),      TEXT("GAME_DATA_SLOT"));
    SlotNamesByClass.Add(USaveGuestData::StaticClass(),     TEXT("GUEST_DATA_SLOT"));
    SlotNamesByClass.Add(USaveContainerData::StaticClass(), TEXT("CONTAINER_DATA_SLOT"));
    SlotNamesByClass.Add(USaveGardenData::StaticClass(),    TEXT("GARDEN_DATA_SLOT"));

    for (const auto& Pair : SlotNamesByClass)
    {
        SlotStates.Add(Pair.Key, ESlotState::Unloaded);
        
        UE_LOG(LogSaveSubSystem, Log, TEXT("  Registered slot '%s' for %s"), *Pair.Value, *Pair.Key->GetName());
    }
}

USaveGame* USaveSubSystem::GetSaveByClass(TSubclassOf<USaveGame> SaveClass) const
{
    if (!SaveClass)
    {
        UE_LOG(LogSaveSubSystem, Warning, TEXT("GetSaveByClass called with null class"));
        
        return nullptr;
    }
    
    USaveSubSystem* MutableThis = const_cast<USaveSubSystem*>(this);
    MutableThis->EnsureLoadedSync(SaveClass.Get());

    return LoadedSaves.FindRef(SaveClass.Get());
}

bool USaveSubSystem::IsSlotLoaded(TSubclassOf<USaveGame> SaveClass) const
{
    if (!SaveClass) { return false; }

    const ESlotState* State = SlotStates.Find(SaveClass.Get());
    return State && *State == ESlotState::Loaded;
}

USaveGame* USaveSubSystem::LoadSaveSync(UClass* SaveClass)
{
    if (!SaveClass) { return nullptr; }

    const FString* SlotName = SlotNamesByClass.Find(SaveClass);
    if (!SlotName)
    {
        UE_LOG(LogSaveSubSystem, Error, TEXT("LoadSaveSync: no slot registered for class %s"), *SaveClass->GetName());
        
        return nullptr;
    }

    UE_LOG(LogSaveSubSystem, Verbose, TEXT("Sync-loading '%s' (%s)"), **SlotName, *SaveClass->GetName());
    
    USaveGame* Loaded = UGameplayStatics::LoadGameFromSlot(*SlotName, USER_INDEX);
    if (!Loaded)
    {
        UE_LOG(LogSaveSubSystem, Log, TEXT("  Slot '%s' has no file — creating fresh instance"), **SlotName);
        
        Loaded = NewObject<USaveGame>(this, SaveClass);
    }
    else if (Loaded->GetClass() != SaveClass)
    {
        UE_LOG(LogSaveSubSystem, Warning, TEXT("  Slot '%s' has wrong class (%s, expected %s) — creating fresh instance"), **SlotName, *Loaded->GetClass()->GetName(), *SaveClass->GetName());
        
        Loaded = NewObject<USaveGame>(this, SaveClass);
    }
    else
    {
        UE_LOG(LogSaveSubSystem, Log, TEXT("  Slot '%s' loaded from disk"), **SlotName);
    }

    LoadedSaves.Add(SaveClass, Loaded);
    SlotStates.Add(SaveClass, ESlotState::Loaded);
    return Loaded;
}

void USaveSubSystem::EnsureLoadedSync(UClass* SaveClass)
{
    if (!SaveClass) { return; }
    
    const ESlotState CurrentState = SlotStates.FindRef(SaveClass);
    if (CurrentState == ESlotState::Loaded) { return; }

    if (CurrentState == ESlotState::Loading)
    {
        UE_LOG(LogSaveSubSystem, Warning, TEXT("EnsureLoadedSync: '%s' forced while async load in flight — async result will be discarded"), *SlotNamesByClass.FindRef(SaveClass));
    }
    
    LoadSaveSync(SaveClass);
    
    NotifyIfAllLoaded();
}

void USaveSubSystem::ForceLoadAllSync()
{
    UE_LOG(LogSaveSubSystem, Log, TEXT("ForceLoadAllSync"));
    
    for (const auto& Pair : SlotNamesByClass)
    {
        if (SlotStates.FindRef(Pair.Key) != ESlotState::Loaded)
        {
            LoadSaveSync(Pair.Key);
        }
    }
    NotifyIfAllLoaded();
}

void USaveSubSystem::LoadAll(bool bAsync)
{
    UE_LOG(LogSaveSubSystem, Log, TEXT("LoadAll (%s)"), bAsync ? TEXT("async") : TEXT("sync"));
    
    bAllLoadedNotified = false;

    if (!bAsync)
    {
        ForceLoadAllSync();
        return;
    }

    FAsyncLoadGameFromSlotDelegate Delegate;
    Delegate.BindUObject(this, &USaveSubSystem::HandleAsyncLoadCompleted);

    for (const auto& Pair : SlotNamesByClass)
    {
        UClass* SaveClass = Pair.Key;
        const FString& SlotName = Pair.Value;

        ESlotState& State = SlotStates.FindOrAdd(SaveClass);
        if (State == ESlotState::Loaded)
        {
            UE_LOG(LogSaveSubSystem, Verbose, TEXT("  '%s' already loaded, skipping"), *SlotName);
            
            continue;
        }

        UE_LOG(LogSaveSubSystem, Verbose, TEXT("  Queuing async load of '%s' (%s)"), *SlotName, *SaveClass->GetName());
        
        State = ESlotState::Loading;
        UGameplayStatics::AsyncLoadGameFromSlot(SlotName, USER_INDEX, Delegate);
    }
    
    NotifyIfAllLoaded();
}

void USaveSubSystem::HandleAsyncLoadCompleted(const FString& SlotName, int32 UserIndex, USaveGame* Loaded)
{
    UClass* SaveClass = nullptr;
    for (const auto& Pair : SlotNamesByClass)
    {
        if (Pair.Value == SlotName) { SaveClass = Pair.Key; break; }
    }
    
    if (!SaveClass)
    {
        UE_LOG(LogSaveSubSystem, Warning, TEXT("HandleAsyncLoadCompleted: unknown slot '%s'"), *SlotName);
        
        return;
    }
    
    ESlotState* State = SlotStates.Find(SaveClass);
    if (!State)
    {
        UE_LOG(LogSaveSubSystem, Warning, TEXT("HandleAsyncLoadCompleted: no state for '%s'"), *SlotName);
        
        return;
    }
    
    if (*State == ESlotState::Loaded)
    {
        UE_LOG(LogSaveSubSystem, Log, TEXT("Async load of '%s' discarded — already loaded synchronously"), *SlotName);
        
        return;
    }
    
    if (!Loaded || Loaded->GetClass() != SaveClass)
    {
        UE_LOG(LogSaveSubSystem, Warning, TEXT("Async load of '%s' returned wrong class (%s) — creating fresh instance"), *SlotName, Loaded ? *Loaded->GetClass()->GetName() : TEXT("null"));
        
        Loaded = NewObject<USaveGame>(this, SaveClass);
    }
    else
    {
        UE_LOG(LogSaveSubSystem, Log, TEXT("Async load of '%s' completed"), *SlotName);
    }

    LoadedSaves.Add(SaveClass, Loaded);
    *State = ESlotState::Loaded;

    NotifyIfAllLoaded();
}

void USaveSubSystem::NotifyIfAllLoaded()
{
    if (bAllLoadedNotified) { return; }
    if (SlotStates.Num() < SlotNamesByClass.Num()) { return; }

    for (const auto& Pair : SlotStates)
    {
        if (Pair.Value != ESlotState::Loaded) { return; }
    }

    UE_LOG(LogSaveSubSystem, Log, TEXT("All %d save slot(s) loaded"), SlotStates.Num());
    
    bAllLoadedNotified = true;
    OnSavesLoaded.Broadcast();
}

void USaveSubSystem::SaveAll(bool bAsync)
{
    UE_LOG(LogSaveSubSystem, Log, TEXT("SaveAll: broadcasting OnNeedSaveBeforeStart (%d listener(s))"),OnNeedSave.IsBound() ? 1 : 0);
    
    OnNeedSave.Broadcast();
    
    TArray<TPair<FString, USaveGame*>> ToSave;
    ToSave.Reserve(LoadedSaves.Num());

    for (const auto& Pair : LoadedSaves)
    {
        const FString* SlotName = SlotNamesByClass.Find(Pair.Key);
        if (SlotName && Pair.Value)
        {
            ToSave.Emplace(*SlotName, Pair.Value);
        }
    }
    
    UE_LOG(LogSaveSubSystem, Log, TEXT("SaveAll: %d slot(s), %s"), ToSave.Num(), bAsync ? TEXT("async") : TEXT("sync"));
    
    if (ToSave.Num() == 0)
    {
        OnSavesSaved.Broadcast();
        return;
    }

    if (!bAsync)
    {
        for (const auto& Entry : ToSave)
        {
            const bool bOk = UGameplayStatics::SaveGameToSlot(Entry.Value, Entry.Key, USER_INDEX);
            UE_LOG(LogSaveSubSystem, Log, TEXT("  Sync save '%s': %s"), *Entry.Key, bOk ? TEXT("OK") : TEXT("FAILED"));
        }
        
        OnSavesSaved.Broadcast();
        return;
    }
    
    PendingSaves = ToSave.Num();

    FAsyncSaveGameToSlotDelegate Delegate;
    Delegate.BindUObject(this, &ThisClass::HandleAsyncSaveCompleted);

    for (const auto& Entry : ToSave)
    {
        UE_LOG(LogSaveSubSystem, Verbose, TEXT("  Queuing async save '%s'"), *Entry.Key);
        
        UGameplayStatics::AsyncSaveGameToSlot(Entry.Value, Entry.Key, USER_INDEX, Delegate);
    }
}

void USaveSubSystem::HandleAsyncSaveCompleted(const FString& SlotName, int32 UserIndex, bool bSuccess)
{
    if (bSuccess)
    {
        UE_LOG(LogSaveSubSystem, Log, TEXT("Async save '%s': OK (remaining: %d)"), *SlotName, PendingSaves - 1);
    }
    else
    {
        UE_LOG(LogSaveSubSystem, Warning, TEXT("Async save '%s': FAILED"), *SlotName);
    }

    if (--PendingSaves <= 0)
    {
        UE_LOG(LogSaveSubSystem, Log, TEXT("All async saves completed"));
        
        PendingSaves = 0;
        OnSavesSaved.Broadcast();
    }
}

void USaveSubSystem::ResetAll(bool bAsync)
{
    if (PendingSaves > 0)
    {
        UE_LOG(LogSaveSubSystem, Warning, TEXT("ResetAll called while %d async save(s) still pending — race possible"), PendingSaves);
    }

    UE_LOG(LogSaveSubSystem, Log, TEXT("ResetAll (%s)"), bAsync ? TEXT("async") : TEXT("sync"));

    for (const auto& Pair : SlotNamesByClass)
    {
        UE_LOG(LogSaveSubSystem, Verbose, TEXT("  Deleting slot '%s'"), *Pair.Value);
        
        UGameplayStatics::DeleteGameInSlot(Pair.Value, USER_INDEX);
    }

    LoadedSaves.Empty();
    for (auto& Pair : SlotStates)
    {
        Pair.Value = ESlotState::Unloaded;
    }

    PendingSaves = 0;
    bAllLoadedNotified = false;

    LoadAll(bAsync);
}
