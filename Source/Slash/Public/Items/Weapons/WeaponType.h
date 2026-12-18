#pragma once

#include "CoreMinimal.h"

UENUM(BlueprintType)
enum class EWeaponType : uint8
{
	OneHanded UMETA(DisplayName = "One Handed"),
	TwoHanded UMETA(DisplayName = "Two Handed"),
};
