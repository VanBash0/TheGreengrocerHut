#if WITH_EDITOR
#include "HAL/IConsoleManager.h"
#include "Animation/AnimMontage.h"
#include "EditorUtilityLibrary.h"

// Ingredient.CutSections K FramesPerCut [HoldFrames] [FPS]
// морковка: Ingredient.CutSections 5 5 1 30
static void GenerateCutSections(const TArray<FString>& Args)
{
    if (Args.Num() < 2)
    {
        UE_LOG(LogTemp, Warning, TEXT("Usage: Ingredient.CutSections K FramesPerCut [HoldFrames] [FPS]"));
        return;
    }

    const int32 K   = FCString::Atoi(*Args[0]);
    const int32 F   = FCString::Atoi(*Args[1]);
    const int32 H   = Args.Num() > 2 ? FCString::Atoi(*Args[2]) : 1;
    const float Fps = Args.Num() > 3 ? FCString::Atof(*Args[3]) : 30.f;

    if (K < 1 || F < 1 || H < 1 || Fps <= 0.f)
    {
        UE_LOG(LogTemp, Warning, TEXT("K, FramesPerCut, HoldFrames must be >= 1, FPS > 0"));
        return;
    }

    const int32 Period = F + H;
    const int32 Lead   = 1; // кадр 0 = Idle, первый рез начинается с кадра 1

    TArray<UObject*> Selected = UEditorUtilityLibrary::GetSelectedAssets();
    UAnimMontage* Montage = Selected.Num() == 1 ? Cast<UAnimMontage>(Selected[0]) : nullptr;
    if (!Montage)
    {
        UE_LOG(LogTemp, Warning, TEXT("Select one AnimMontage"));
        return;
    }

    const float FrameTime = 1.f / Fps;
    const float MaxTime = Montage->GetPlayLength() - FrameTime;

    Montage->Modify();
    Montage->CompositeSections.Empty();

    auto AddSec = [&](const FName Name, int32 Frame)
    {
        Montage->AddAnimCompositeSection(Name, FMath::Min(Frame * FrameTime, MaxTime));
    };

    auto SetNext = [&](const FName From, const FName To)
    {
        const int32 Idx = Montage->GetSectionIndex(From);
        if (Idx != INDEX_NONE)
        {
            Montage->CompositeSections[Idx].NextSectionName = To;
        }
    };

    AddSec("Idle", 0);
    for (int32 i = 1; i <= K; ++i)
    {
        const int32 Start = Lead + (i - 1) * Period;
        AddSec(*FString::Printf(TEXT("Cut_%02d"),  i), Start);
        AddSec(*FString::Printf(TEXT("Hold_%02d"), i), Start + F);
    }

    SetNext("Idle", "Idle");
    for (int32 i = 1; i <= K; ++i)
    {
        const FName Cut  = *FString::Printf(TEXT("Cut_%02d"),  i);
        const FName Hold = *FString::Printf(TEXT("Hold_%02d"), i);
        SetNext(Cut, Hold);
        SetNext(Hold, Hold);
    }

    Montage->MarkPackageDirty();
    UE_LOG(LogTemp, Log, TEXT("Created %d sections"), 1 + K * 2);
}

static FAutoConsoleCommand CutSectionsCommand(
    TEXT("Ingredient.CutSections"),
    TEXT("Generate Idle/Cut/Hold sections. Usage: Ingredient.CutSections K FramesPerCut [HoldFrames] [FPS]"),
    FConsoleCommandWithArgsDelegate::CreateStatic(&GenerateCutSections));
#endif