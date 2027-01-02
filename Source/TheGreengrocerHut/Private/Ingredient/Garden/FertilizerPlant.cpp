#include "Ingredient/Garden/FertilizerPlant.h"

#include "Interaction/GrabbableComponent.h"

AFertilizerPlant::AFertilizerPlant()
{
	PrimaryActorTick.bCanEverTick = false;
	
	UStaticMeshComponent* Mesh = GetStaticMeshComponent();
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetSimulatePhysics(true);
	
	Grabbable = CreateDefaultSubobject<UGrabbableComponent>(TEXT("Grabbable"));
}
