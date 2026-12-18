#pragma once

#include "CoreMinimal.h"

/** Whether a character has a weapon drawn, and what kind. */
UENUM(BlueprintType)
enum class ECharacterState : uint8
{
	Unarmed UMETA(DisplayName = "Unarmed"),
	ArmedOneHandedWeapon UMETA(DisplayName = "Armed One Handed Weapon"),
	ArmedTwoHandedWeapon UMETA(DisplayName = "Armed Two Handed Weapon"),
};

/** What a character is doing right now. Most actions can only start from Unoccupied. */
UENUM(BlueprintType)
enum class EActionState : uint8
{
	Unoccupied UMETA(DisplayName = "Unoccupied"),
	HitReaction UMETA(DisplayName = "Hit Reaction"),
	Attacking UMETA(DisplayName = "Attacking"),
	EquippingWeapon UMETA(DisplayName = "Equipping Weapon"),
	Dodge UMETA(DisplayName = "Dodge"),
	Dead UMETA(DisplayName = "Dead"),
};
