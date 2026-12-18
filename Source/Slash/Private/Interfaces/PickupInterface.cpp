#include "Interfaces/PickupInterface.h"

void IPickupInterface::SetOverlappingItem(AItem* Item)
{
}

void IPickupInterface::ClearOverlappingItem(const AItem* Item)
{
}

void IPickupInterface::AddSouls(const int32 Amount)
{
}

void IPickupInterface::AddGold(const int32 Amount)
{
}

bool IPickupInterface::TryAddHealth(const float Amount)
{
	return false;
}
