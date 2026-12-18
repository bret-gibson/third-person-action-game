#pragma once

#include "CoreMinimal.h"

/** How a montage task picks which section of its montage to play */
UENUM(BlueprintType, meta = (DisplayName = "Montage Section Selection Mode"))
enum class ESlashMontageSectionSelectMode : uint8
{
	/** Plays the sections in order, looping back to the first */
	Sequential UMETA(DisplayName = "Sequential"),
	/** Picks a random section, each with equal chance */
	Random UMETA(DisplayName = "Random")
};
