#pragma once

#include "CoreMinimal.h"

/** Whether an item is out in the world (hovering and able to be picked up) or equipped by a character */
UENUM(BlueprintType)
enum class EItemState : uint8
{
	Hovering UMETA(DisplayName = "Hovering"),
	Equipped UMETA(DisplayName = "Equipped"),
};
