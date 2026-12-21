#include "Ingredient/Converter/Data/ConverterBaseData.h"
#include "Ingredient/Converter/Data/ConverterCuttingBoardData.h"
#include "Misc/DataValidation.h"

const FConverterRecipe& UConverterBaseData::GetRecipe(FName FromRow) const
{
	static const FConverterRecipe Empty;
	const FConverterRecipe* R = FindRecipe(FromRow);
	return R ? *R : Empty;
}

void UConverterBaseData::ForEachRecipe(TFunctionRef<void(const FConverterRecipe&)> Fn) const
{
	TArray<const FConverterRecipe*> All;
	GetAllRecipes(All);
	for (const FConverterRecipe* R : All)
	{
		if (R) { Fn(*R); }
	}
}

const FCutRecipe* UConverterCuttingBoardData::FindCutRecipe(FName FromRow) const
{
	return Recipes.FindByPredicate([FromRow](const FCutRecipe& R) { return R.From.RowName == FromRow; });
}

#if WITH_EDITOR
EDataValidationResult UConverterCuttingBoardData::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	for (int32 i = 0; i < Recipes.Num(); ++i)
	{
		const FCutRecipe& R = Recipes[i];
		auto Fail = [&](const FText& Msg) { Context.AddError(Msg); Result = EDataValidationResult::Invalid; };

		if (!R.Mesh || !R.Montage)
		{
			Fail(FText::Format(INVTEXT("Recipe {0}: Mesh or Montage is empty"), i));
			continue;
		}

		if (R.UseAmount <= 0) { Fail(FText::Format(INVTEXT("Recipe {0}: UseAmount must be > 0"), i)); continue; }

		if (R.Montage->GetSectionIndex("Idle") == INDEX_NONE)
		{
			Fail(FText::Format(INVTEXT("Recipe {0}: montage has no section Idle"), i));
		}

		for (int32 n = 1; n <= R.UseAmount; ++n)
		{
			const FName Cut = MakeCutName(n);
			const FName Hold = FName(*FString::Printf(TEXT("Hold_%02d"), n));

			if (R.Montage->GetSectionIndex(Cut) == INDEX_NONE)
				Fail(FText::Format(INVTEXT("Recipe {0}: montage has no section {1}"), i, FText::FromName(Cut)));
			if (R.Montage->GetSectionIndex(Hold) == INDEX_NONE)
				Fail(FText::Format(INVTEXT("Recipe {0}: montage has no section {1}"), i, FText::FromName(Hold)));
			if (!R.Mesh->FindSocket(Cut))
				Fail(FText::Format(INVTEXT("Recipe {0}: mesh has no socket {1}"), i, FText::FromName(Cut)));
		}
	}
	
	return Result;
}
#endif
