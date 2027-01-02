#include "Ingredient/Garden/Tools/BaseGardenTool.h"

#include "Ingredient/Garden/GardenBed.h"
#include "Interaction/GrabbableComponent.h"
#include "Kismet/GameplayStatics.h"

ABaseGardenTool::ABaseGardenTool()
{
	PrimaryActorTick.bCanEverTick = false;
	
	Mesh = GetStaticMeshComponent();
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetSimulatePhysics(true);
	
	Grabbable = CreateDefaultSubobject<UGrabbableComponent>(TEXT("Grabbable"));
}

void ABaseGardenTool::UseTool(AGardenBed* Bed)
{
	UGameplayStatics::SpawnSoundAtLocation(GetWorld(), UseSound, Bed->GetActorLocation());
}
