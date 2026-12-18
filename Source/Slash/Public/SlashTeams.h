#pragma once

#include "CoreMinimal.h"

/** Team IDs for FGenericTeamId (AI perception uses them to pick hostiles). Don't change the numbers. */
UENUM(BlueprintType)
enum class ESlashTeam : uint8
{
	Neutral = 0 UMETA(DisplayName = "Neutral"),
	Player = 1 UMETA(DisplayName = "Player"),
	Enemy = 2 UMETA(DisplayName = "Enemy"),
};
