#include "Ingredient/Converter/Actor/CuttingBoardConverter.h"

#include "Components/StaticMeshComponent.h"

ACuttingBoardConverter::ACuttingBoardConverter()
{
	BoardMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Board"));
	BoardMesh->SetupAttachment(Root);
}

void ACuttingBoardConverter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
	if (!IsValid(BoardData)) { return; }
	
	if (IsValid(BoardMesh) && BoardData->BoardMesh)
	{
		BoardMesh->SetStaticMesh(BoardData->BoardMesh);
	}
}
