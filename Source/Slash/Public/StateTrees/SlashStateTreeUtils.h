#pragma once

#include "CoreMinimal.h"

struct IStateTreeBindingLookup;

// Shared helpers for the project's StateTree nodes
namespace SlashStateTree
{
#if WITH_EDITOR
	/**
	 * Returns the path a node property is bound to, e.g. "Actor.PatrolRadius" - or an empty string if it isn't bound.
	 * Editor only - for GetDescription text.
	 * @param BindingLookup The binding lookup GetDescription receives
	 * @param NodeID The ID GetDescription receives
	 * @param PropertyName The property on the node or its instance data. From GET_MEMBER_NAME_CHECKED.
	 */
	FString GetBindingSourceName(const IStateTreeBindingLookup& BindingLookup, const FGuid& NodeID,
	                             const FName PropertyName);
#endif
}
