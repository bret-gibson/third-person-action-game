#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "TargetableInterface.generated.h"

UINTERFACE(MinimalAPI)
class UTargetableInterface : public UInterface
{
	GENERATED_BODY()
};

/** Actors the player can lock on to through UTargetingComponent */
class SLASH_API ITargetableInterface
{
	GENERATED_BODY()

public:
	/** Called when the lock on picks this actor */
	UFUNCTION(BlueprintNativeEvent, Category = "Targeting")
	void OnTargeted();

	/** Called when the lock on moves to another actor or drops this one */
	UFUNCTION(BlueprintNativeEvent, Category = "Targeting")
	void OnUntargeted();

	/** Checked on every target refresh. Returning false drops the lock. */
	UFUNCTION(BlueprintNativeEvent, Category = "Targeting")
	bool CanBeTargeted() const;
};
