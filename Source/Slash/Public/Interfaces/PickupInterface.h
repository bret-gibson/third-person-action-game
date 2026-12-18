#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PickupInterface.generated.h"

class AItem;

UINTERFACE(MinimalAPI)
class UPickupInterface : public UInterface
{
	GENERATED_BODY()
};

/** Lets items hand themselves to whoever touched them without knowing the character class. The defaults do nothing. */
class SLASH_API IPickupInterface
{
	GENERATED_BODY()

public:
	virtual void SetOverlappingItem(AItem* Item);
	/** Only clears it if Item is the current overlapping item. Leaving one item doesn't forget another. */
	virtual void ClearOverlappingItem(const AItem* Item);
	virtual void AddSouls(const int32 Amount);
	virtual void AddGold(const int32 Amount);
	/** Returns true if health was added (the item should be used up) */
	virtual bool TryAddHealth(const float Amount);
};
