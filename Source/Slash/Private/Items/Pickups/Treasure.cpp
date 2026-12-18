#include "Items/Pickups/Treasure.h"

#include "Interfaces/PickupInterface.h"

void ATreasure::HandleSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                         UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                         const FHitResult& SweepResult)
{
	if (IPickupInterface* PickupInterface = Cast<IPickupInterface>(OtherActor))
	{
		PickupInterface->AddGold(Gold);
		SpawnPickupSound();
		Destroy();
	}
}
