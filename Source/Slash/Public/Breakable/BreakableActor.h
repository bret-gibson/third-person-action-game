#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/HitInterface.h"
#include "BreakableActor.generated.h"

class ATreasure;
class UGeometryCollectionComponent;
class USoundBase;

/** A destructible prop. Weapon hits break it apart (through Chaos fields) and spawn a random treasure once. */
UCLASS()
class SLASH_API ABreakableActor : public AActor, public IHitInterface
{
	GENERATED_BODY()

public:
	ABreakableActor();

protected:
	//~ IHitInterface overrides
	virtual void GetHit_Implementation(const FVector& ImpactPoint, AActor* HitCauser) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UGeometryCollectionComponent> GeometryCollection;

private:
	/** One of these is picked at random to spawn when it breaks */
	UPROPERTY(EditAnywhere, Category = "Breakable|Loot")
	TArray<TSubclassOf<ATreasure>> TreasureClasses;

	UPROPERTY(EditAnywhere, Category = "Breakable|Audio")
	TObjectPtr<USoundBase> BreakSound;

	bool bIsBroken = false;
};
