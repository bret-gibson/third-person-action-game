#include "Items/Pickups/HealthPotion.h"

#include "Interfaces/PickupInterface.h"

void AHealthPotion::HandleSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                             UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                             const FHitResult& SweepResult)
{
	IPickupInterface* PickupInterface = Cast<IPickupInterface>(OtherActor);
	if (PickupInterface && PickupInterface->TryAddHealth(HealAmount))
	{
		SpawnPickupSystem();
		SpawnPickupSound();
		Destroy();
	}
}
