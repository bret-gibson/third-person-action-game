#pragma once

#include "CoreMinimal.h"
#include "Items/Item.h"
#include "Treasure.generated.h"

/** Gold pickup that's collected on overlap. Breakables can spawn these. */
UCLASS()
class SLASH_API ATreasure : public AItem
{
	GENERATED_BODY()

protected:
	//~ AItem overrides
	virtual void HandleSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                                      UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	                                      const FHitResult& SweepResult) override;

private:
	UPROPERTY(EditAnywhere, Category = "Treasure", meta = (ClampMin = "0"))
	int32 Gold = 5;

public:
	FORCEINLINE int32 GetGold() const { return Gold; }
};
