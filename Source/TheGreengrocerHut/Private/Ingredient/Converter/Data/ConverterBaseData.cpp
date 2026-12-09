#include "Ingredient/Converter/Data/ConverterBaseData.h"

bool UConverterBaseData::ContainsRecipe(FName IngredientRowName) const
{
    for (const auto& recipe : RecipeArray)
    {
        if (recipe.From.RowName == IngredientRowName) 
        {
            return true;
        }
    }
    return false;
}

const FConverterRecipe& UConverterBaseData::GetRecipe(FName IngredientRowName) const
{
    static const FConverterRecipe FaildResult = { NAME_None, NAME_None, 0 };
    
    if (ContainsRecipe(IngredientRowName))
    {
        for (const auto& recipe : RecipeArray)
        {
            if (recipe.From.RowName == IngredientRowName)
            {
                return recipe;
            }
        }
    }
    return FaildResult;
}