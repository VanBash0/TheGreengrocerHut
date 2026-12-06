#include "Ingredient/Converter/Data/ConverterBaseData.h"

bool UConverterBaseData::ContainsRecipe(FName IngredientRowName)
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

const FConverterRecipe& UConverterBaseData::GetRecipe(FName IngredientRowName)
{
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
    return { NAME_None, NAME_None, 0 };
}