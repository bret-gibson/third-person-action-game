#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "HitInterface.generated.h"

UINTERFACE(MinimalAPI)
class UHitInterface : public UInterface
{
	GENERATED_BODY()
};

/** Implemented by anything a weapon can hit, such as characters and breakables */
class SLASH_API IHitInterface
{
	GENERATED_BODY()

public:
	/**
	 * Reacts to a weapon hit. Damage is applied separately, before this is called.
	 * @param HitCauser The attacking character (the weapon's owner), not the weapon
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Combat")
	void GetHit(const FVector& ImpactPoint, AActor* HitCauser);
};
