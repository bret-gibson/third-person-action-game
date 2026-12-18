#pragma once

#include "CoreMinimal.h"

/** Collision profile names from Project Settings > Collision. They must match the names there exactly. */
namespace SlashCollisionProfile
{
	inline const FName PawnCapsuleDefault = FName(TEXT("PawnCapsuleDefault"));
	inline const FName WeaponBoxTrace = FName(TEXT("WeaponBoxTrace"));
	inline const FName DestructibleBase = FName(TEXT("DestructibleBase"));
	/** Applied in the breakable Blueprint through the Geometry Collection's Collision Profile Per Level */
	inline const FName DestructibleDebris = FName(TEXT("DestructibleDebris"));
	inline const FName PawnSkeletonDefault = FName(TEXT("PawnSkeletonDefault"));
}
