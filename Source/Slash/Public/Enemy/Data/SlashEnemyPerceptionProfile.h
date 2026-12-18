#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Perception/AIPerceptionTypes.h"
#include "SlashEnemyPerceptionProfile.generated.h"

/** An enemy's sight and memory settings as a data asset, so each enemy type can tune its perception without code */
UCLASS()
class SLASH_API USlashEnemyPerceptionProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	USlashEnemyPerceptionProfile()
	{
		DetectionByAffiliation.bDetectEnemies = true;
		DetectionByAffiliation.bDetectFriendlies = false;
		DetectionByAffiliation.bDetectNeutrals = false;
	}

	/** How far away the enemy can first see a target, in cm */
	UPROPERTY(EditDefaultsOnly, Category = "Sight", meta = (ClampMin = "0"))
	float SightRadius = 800.f;

	/** How far away a seen target can get before it's lost, in cm. Must be bigger than SightRadius. */
	UPROPERTY(EditDefaultsOnly, Category = "Sight", meta = (ClampMin = "0"))
	float LoseSightRadius = 900.f;

	/** How far to each side of forward the enemy can see, in degrees */
	UPROPERTY(EditDefaultsOnly, Category = "Sight", meta = (ClampMin = "0", ClampMax = "180"))
	float PeripheralVisionAngleDegrees = 90.f;

	/** Moves the vision cone's start point back by this much, in cm, so the cone is wider close to the enemy */
	UPROPERTY(EditDefaultsOnly, Category = "Sight", meta = (ClampMin = "0"))
	float PointOfViewBackwardOffset = 0.f;

	/**
	 * Used with PointOfViewBackwardOffset: anything closer than this to the cone's start point isn't seen, in cm.
	 * Can't be bigger than PointOfViewBackwardOffset.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Sight", meta = (ClampMin = "0"))
	float NearClippingRadius = 0.f;

	/** A seen target that stays this close to where it was last seen is always seen, in cm. -1 turns this off. */
	UPROPERTY(EditDefaultsOnly, Category = "Sight", meta = (ClampMin = "-1"))
	float AutoSuccessRangeFromLastSeenLocation = -1.f;

	/** Seconds before a target that's out of sight is forgotten and given up on */
	UPROPERTY(EditDefaultsOnly, Category = "Memory", meta = (ClampMin = "0.1"))
	float SightMaxAge = 2.f;

	/** Seconds before an attacker the enemy can't see is forgotten and given up on */
	UPROPERTY(EditDefaultsOnly, Category = "Memory", meta = (ClampMin = "0.1"))
	float DamageMaxAge = 8.f;

	/** Which attitudes sight detects, as decided by the AI controller's GetTeamAttitudeTowards */
	UPROPERTY(EditDefaultsOnly, Category = "Sight")
	FAISenseAffiliationFilter DetectionByAffiliation;
};
