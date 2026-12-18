#pragma once

#include "CoreMinimal.h"

/**
 * Events for the enemy StateTree. The perception evaluator only sends TargetAcquired / TargetLost (as StateTree.Event
 * gameplay tags). The others match StateTree.Event tags that Send Event tasks can send.
 */
UENUM(BlueprintType, meta = (DisplayName = "State Tree Event"))
enum class ESlashStateTreeEvent : uint8
{
	Unknown UMETA(DisplayName = "Unknown"),
	Idle UMETA(DisplayName = "Idle"),
	Patrol UMETA(DisplayName = "Patrol"),
	Attack UMETA(DisplayName = "Attack"),
	TargetAcquired UMETA(DisplayName = "TargetAcquired"),
	TargetLost UMETA(DisplayName = "TargetLost"),
};
