#pragma once

#include "CoreMinimal.h"
#include "Items/Item.h"
#include "Soul.generated.h"

/** Dropped by enemies when they die. Falls to the ground, hovers, and adds its souls when the player overlaps it. */
UCLASS()
class SLASH_API ASoul : public AItem
{
	GENERATED_BODY()

public:
	//~ AActor overrides
	virtual void Tick(float DeltaTime) override;

protected:
	//~ AActor overrides
	virtual void BeginPlay() override;

	//~ AItem overrides
	virtual void HandleSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                                      UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	                                      const FHitResult& SweepResult) override;

private:
	UPROPERTY(EditAnywhere, Category = "Soul", meta = (ClampMin = "0"))
	int32 Souls = 5;

	/** The height the soul falls to - the ground plus GroundClearance */
	UPROPERTY(VisibleInstanceOnly, Category = "Soul")
	double DesiredZ;

	/** Fall speed, in cm/s */
	UPROPERTY(EditAnywhere, Category = "Soul", meta = (ClampMin = "0"))
	float DriftSpeed = 40.f;

	/** How far below the soul the ground trace reaches, in cm */
	UPROPERTY(EditDefaultsOnly, Category = "Soul", meta = (ClampMin = "1"))
	float GroundTraceDistance = 2000.f;

	/** How far to fall if the ground trace misses and there's no enemy owner, in cm */
	UPROPERTY(EditDefaultsOnly, Category = "Soul", meta = (ClampMin = "0"))
	float MissedTraceDropDistance = 50.f;

	UPROPERTY(EditAnywhere, Category = "Soul|Debug")
	bool bShowGroundTraceDebug = false;

	float SavedAmplitude = 0.f;

	bool bHasLanded = false;

public:
	FORCEINLINE int32 GetSouls() const { return Souls; }
	FORCEINLINE void SetSouls(const int32 NumberOfSouls) { Souls = NumberOfSouls; }
};
