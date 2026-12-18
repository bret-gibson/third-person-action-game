#pragma once

#include "CoreMinimal.h"
#include "Items/Item.h"
#include "HealthPotion.generated.h"

/** Health pickup that's used on overlap. Stays in the world if the player is already at full health. */
UCLASS()
class SLASH_API AHealthPotion : public AItem
{
	GENERATED_BODY()

protected:
	//~ AItem overrides
	virtual void HandleSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                                      UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	                                      const FHitResult& SweepResult) override;

private:
	UPROPERTY(EditAnywhere, Category = "Potion", meta = (ClampMin = "1"))
	float HealAmount = 25.f;
};
